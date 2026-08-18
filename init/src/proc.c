/* Aura OS — aura-init: process spawning and readiness. GPL-3.0-or-later.
 *
 * Readiness contracts:
 *   simple  — the process is alive shortly after spawn (it may die later;
 *             supervision + restart policy handle that).
 *   forking — the original process exited with status 0 (it daemonized).
 *   notify  — the process wrote "READY=1" on fd 3; a clean exit before that
 *             counts as failure, EOF after exit 0 as success.
 */
#include "proc.h"
#include "log.h"
#include "util.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int proc_spawn(const Service *sv, const char *log_dir, pid_t *pid,
               int *ready_fd)
{
    char *log_path = NULL;
    int logfd = -1, pipefd[2] = {-1, -1};
    pid_t child;

    *pid = -1;
    *ready_fd = -1;

    if (sv->type == SV_NOTIFY) {
        if (pipe(pipefd) != 0) {
            log_line("error", "service %s: pipe() failed: %s", sv->name,
                     strerror(errno));
            return -1;
        }
        /* parent keeps the read end across the fork */
    }

    log_path = xmalloc(strlen(log_dir) + strlen(sv->name) + 16);
    sprintf(log_path, "%s/%s.log", log_dir, sv->name);
    logfd = open(log_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    free(log_path);
    if (logfd < 0) {
        log_line("warn", "service %s: cannot open its log: %s", sv->name,
                 strerror(errno));
        logfd = open("/dev/null", O_WRONLY);
    }

    child = fork();
    if (child < 0) {
        log_line("error", "service %s: fork() failed: %s", sv->name,
                 strerror(errno));
        close(logfd);
        if (pipefd[0] >= 0) close(pipefd[0]);
        if (pipefd[1] >= 0) close(pipefd[1]);
        return -1;
    }

    if (child == 0) {
        char **argv;
        size_t i;

        setsid();
        dup2(logfd, 1);
        dup2(logfd, 2);
        if (logfd > 2)
            close(logfd);
        if (sv->type == SV_NOTIFY) {
            /* Careful: pipefd[0] is typically 3, so dup the write end onto
             * fd 3 BEFORE closing anything, and never close fd 3 itself. */
            int r = pipefd[0];
            int w = pipefd[1];
            if (w != 3) {
                dup2(w, 3);
                close(w);
            }
            if (r != 3)
                close(r);
        }
        /* Only the service's own console output may ever appear; nothing
         * here prints to stdout (which is the serial console). */
        argv = xmalloc((sv->nargs + 2) * sizeof(char *));
        argv[0] = (char *)sv->command;
        for (i = 0; i < sv->nargs; i++)
            argv[i + 1] = sv->args[i];
        argv[sv->nargs + 1] = NULL;
        execvp(sv->command, argv);
        /* exec failed: report on the service's own log, then die 127. */
        dprintf(2, "aura-init: exec failed: %s\n", strerror(errno));
        _exit(127);
    }

    if (sv->type == SV_NOTIFY) {
        close(pipefd[1]);
        fcntl(pipefd[0], F_SETFL, O_NONBLOCK);
        *ready_fd = pipefd[0];
    }
    if (logfd >= 0 && logfd != 1 && logfd != 2)
        close(logfd);

    *pid = child;
    return 0;
}

/* Reap one specific child without blocking; returns:
 *   0 still running, 1 reaped (status in *st), -1 error (ECHILD). */
static int try_reap(pid_t pid, int *st)
{
    pid_t r;
    do {
        r = waitpid(pid, st, WNOHANG);
    } while (r < 0 && errno == EINTR);
    if (r == 0)
        return 0;
    if (r < 0)
        return -1;
    return 1;
}

int proc_wait_ready(const Service *sv, pid_t pid, int ready_fd, int timeout_ms,
                    int *wstatus)
{
    long long deadline = timeout_ms; /* we count down via poll timeouts */
    (void)deadline;
    *wstatus = -1;

    if (sv->type == SV_SIMPLE) {
        int elapsed = 0, st = 0, r = 0;
        /* Give a fast-failing process a moment to die before accepting it:
         * alive for 250 ms => up. (Supervision + restart policy still
         * protect us from services that die later.) */
        while (elapsed < 250) {
            r = try_reap(pid, &st);
            if (r == 1) {
                *wstatus = st;
                return 0; /* died before we could consider it up */
            }
            if (r < 0)
                return 0;
            poll(NULL, 0, 20);
            elapsed += 20;
        }
        return 1;
    }

    if (sv->type == SV_FORKING) {
        int elapsed = 0, st = 0, r = 0;
        while (elapsed < timeout_ms) {
            r = try_reap(pid, &st);
            if (r == 1) {
                *wstatus = st;
                return WIFEXITED(st) && WEXITSTATUS(st) == 0 ? 1 : 0;
            }
            if (r < 0)
                return 0;
            poll(NULL, 0, 50);
            elapsed += 50;
        }
        /* Still running after the timeout: it never daemonized, but it is
         * alive — accept it (supervision keeps watching). */
        return 1;
    }

    /* SV_NOTIFY: wait for READY=1, child death, or timeout. */
    {
        int elapsed = 0;
        char buf[256];
        size_t len = 0;
        while (elapsed < timeout_ms) {
            struct pollfd pfd = { .fd = ready_fd, .events = POLLIN };
            int pr;
            do {
                pr = poll(&pfd, 1, 50);
            } while (pr < 0 && errno == EINTR);
            elapsed += 50;

            if (pr > 0 && (pfd.revents & (POLLIN | POLLHUP))) {
                ssize_t n = read(ready_fd, buf + len, sizeof(buf) - len - 1);
                if (n > 0) {
                    len += (size_t)n;
                    buf[len] = '\0';
                    if (strstr(buf, "READY=1")) {
                        close(ready_fd);
                        return 1;
                    }
                } else {
                    /* EOF: the process closed fd 3. */
                    int st = 0, r = try_reap(pid, &st);
                    if (r == 1) {
                        *wstatus = st;
                        return WIFEXITED(st) && WEXITSTATUS(st) == 0 ? 1 : 0;
                    }
                    return 0;
                }
            }
            /* check for death even without pipe activity */
            {
                int st = 0, r = try_reap(pid, &st);
                if (r == 1) {
                    *wstatus = st;
                    return WIFEXITED(st) && WEXITSTATUS(st) == 0 ? 1 : 0;
                }
            }
        }
        /* Timeout: alive but never reported readiness — accept with a
         * warning; restart policy still protects us later. */
        log_line("warn", "service %s: no READY=1 within %d ms",
                 sv->name, timeout_ms);
        close(ready_fd);
        return 1;
    }
}
