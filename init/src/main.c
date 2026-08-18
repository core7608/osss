/* Aura OS — aura-init: PID 1. GPL-3.0-or-later.
 *
 * Boot discipline (see docs/ARCHITECTURE.md §3.3):
 *
 *   stage 0  mount virtual filesystems, set identity, open the boot log
 *   stage 1  load /etc/aura/init.conf + service files, build the start plan
 *   stage 2  start services in dependency waves (parallel within a wave),
 *            wait for each readiness contract, honor requires/optional
 *   stage 3  target reached -> supervision loop: SIGCHLD reaping, restart
 *            policies with exponential backoff, .aura-crash records,
 *            SIGINT/SIGTERM poweroff, SIGUSR2 reboot, SIGUSR1 emergency
 *            shell (serial), SIGUSR2 -> reboot.
 *
 * Nothing here draws to the display: kernel messages are confined to the
 * serial console by the kernel cmdline and the framebuffer console never
 * takes over. The display stays black until the compositor renders the
 * login screen (stage 3 of the roadmap).
 */
#include "config.h"
#include "crash.h"
#include "graph.h"
#include "log.h"
#include "proc.h"
#include "util.h"
#include "version.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/reboot.h>
#include <sys/signalfd.h>
#include <sys/stat.h>
#include <sys/mount.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static Service **services;
static size_t nservices;
static InitConfig cfg;
static int shutting_down;
static long long boot_start_ms;

/* ------------------------------------------------------------------ */
/* boot helpers                                                        */
/* ------------------------------------------------------------------ */

static long long now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static void mount_filesystems(void)
{
    pid_t pid;
    int st;

    pid = fork();
    if (pid == 0) {
        execl("/bin/mount", "mount", "-a", (char *)NULL);
        _exit(127);
    }
    if (pid > 0)
        waitpid(pid, &st, 0);

    /* Fallbacks in case fstab handling failed: the bare minimum. */
    if (access("/proc/self/status", F_OK) != 0) {
        mkdir("/proc", 0555);
        if (mount("proc", "/proc", "proc", MS_NOSUID | MS_NOEXEC | MS_NODEV,
                  NULL) != 0)
            log_line("warn", "mount /proc failed: %s", strerror(errno));
    }
    if (access("/sys/kernel", F_OK) != 0) {
        mkdir("/sys", 0555);
        if (mount("sysfs", "/sys", "sysfs",
                  MS_NOSUID | MS_NOEXEC | MS_NODEV, NULL) != 0)
            log_line("warn", "mount /sys failed: %s", strerror(errno));
    }
    if (access("/dev/null", F_OK) != 0) {
        mkdir("/dev", 0755);
        if (mount("devtmpfs", "/dev", "devtmpfs", MS_NOSUID, NULL) != 0)
            log_line("warn", "mount /dev failed: %s", strerror(errno));
    }
}

static void set_identity(void)
{
    char *name = read_file("/etc/hostname");
    int fd;
    if (!name || !trim(name)[0]) {
        free(name);
        name = xstrdup("auraos");
    }
    fd = open("/proc/sys/kernel/hostname", O_WRONLY);
    if (fd >= 0) {
        (void)!write(fd, name, strlen(name));
        close(fd);
    }
    log_line("info", "aura-init %s — Aura OS (%s)", AURA_INIT_VERSION, name);
    free(name);
}

/* ------------------------------------------------------------------ */
/* supervision                                                         */
/* ------------------------------------------------------------------ */

static Service *service_by_pid(pid_t pid)
{
    size_t i;
    for (i = 0; i < nservices; i++)
        if (services[i] && services[i]->pid == pid)
            return services[i];
    return NULL;
}

static long long backoff_ms(int failures)
{
    long long ms = 1000LL << (failures < 6 ? failures : 6);
    return ms > 60000 ? 60000 : ms;
}

static void handle_death(Service *sv, int status, long long now)
{
    int abnormal = !(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    char msg[256];

    if (WIFSIGNALED(status))
        snprintf(msg, sizeof(msg),
                 "The service '%s' quit unexpectedly (signal %d).", sv->name,
                 WTERMSIG(status));
    else if (WIFEXITED(status) && WEXITSTATUS(status) == 127)
        snprintf(msg, sizeof(msg),
                 "The service '%s' could not be started (exec failed).",
                 sv->name);
    else if (WIFEXITED(status) && WEXITSTATUS(status) != 0)
        snprintf(msg, sizeof(msg),
                 "The service '%s' quit unexpectedly (status %d).", sv->name,
                 WEXITSTATUS(status));
    else
        snprintf(msg, sizeof(msg), "The service '%s' stopped.", sv->name);

    if (abnormal) {
        sv->failures++;
        crash_record(&cfg, sv, status, msg, now);
    } else {
        sv->failures = 0;
        log_line("info", "%s", msg);
    }

    sv->pid = -1;
    sv->state = abnormal ? SVC_FAILED : SVC_IDLE;

    if (abnormal && sv->restart != RS_NO)
        sv->next_restart_ms = now + backoff_ms(sv->failures);
    else if (!abnormal && sv->restart == RS_ALWAYS)
        sv->next_restart_ms = now + 1000;
    else
        sv->next_restart_ms = 0;
}

static void maybe_restart(long long now)
{
    size_t i;
    for (i = 0; i < nservices; i++) {
        Service *sv = services[i];
        if (!sv || sv->state == SVC_UP || sv->state == SVC_PENDING)
            continue;
        if (sv->next_restart_ms && now >= sv->next_restart_ms) {
            int ready_fd = -1, wstatus = -1;
            pid_t pid;
            sv->next_restart_ms = 0;
            log_line("info", "restarting service %s (attempt %d)",
                     sv->name, sv->failures);
            if (proc_spawn(sv, cfg.log_dir, &pid, &ready_fd) != 0) {
                sv->state = SVC_FAILED;
                sv->next_restart_ms = now + backoff_ms(sv->failures + 1);
                continue;
            }
            sv->pid = pid;
            sv->state = SVC_PENDING;
            if (proc_wait_ready(sv, pid, ready_fd, 30000, &wstatus))
                sv->state = SVC_UP;
            else
                sv->state = SVC_FAILED;
        }
    }
}

/* ------------------------------------------------------------------ */
/* boot: service startup                                               */
/* ------------------------------------------------------------------ */

static int dependency_up(const Service *sv)
{
    size_t i;
    for (i = 0; i < sv->nrequires; i++) {
        size_t j;
        int found = 0;
        for (j = 0; j < nservices; j++) {
            if (!strcmp(services[j]->name, sv->requires[i])) {
                found = 1;
                if (services[j]->state != SVC_UP)
                    return 0;
            }
        }
        if (!found) {
            log_line("warn", "service %s: unknown requirement '%s'",
                     sv->name, sv->requires[i]);
            return 0;
        }
    }
    return 1;
}

static int start_plan(const Plan *plan, long long now)
{
    size_t w, i;
    int degraded = 0;

    for (w = 0; w < plan->nwaves; w++) {
        size_t n = plan->wave_sizes[w];
        int *ready_fds = xmalloc(n * sizeof(int));
        pid_t *pids = xmalloc(n * sizeof(pid_t));
        int *wstatus = xmalloc(n * sizeof(int));

        /* Phase 1: spawn the whole wave in parallel. */
        for (i = 0; i < n; i++) {
            Service *sv = plan->waves[w][i];
            ready_fds[i] = -1;
            wstatus[i] = -1;
            if (!dependency_up(sv)) {
                log_line("error",
                         "service %s: required dependency is not up — "
                         "not started",
                         sv->name);
                sv->state = SVC_FAILED;
                if (!sv->optional)
                    degraded = 1;
                continue;
            }
            log_line("info", "starting service %s (%s)", sv->name,
                     sv->command);
            if (proc_spawn(sv, cfg.log_dir, &pids[i], &ready_fds[i]) != 0) {
                sv->state = SVC_FAILED;
                if (!sv->optional)
                    degraded = 1;
                continue;
            }
            sv->pid = pids[i];
            sv->state = SVC_PENDING;
        }

        /* Phase 2: wait for readiness contracts. */
        for (i = 0; i < n; i++) {
            Service *sv = plan->waves[w][i];
            if (sv->state != SVC_PENDING)
                continue;
            if (proc_wait_ready(sv, pids[i], ready_fds[i], 30000,
                                &wstatus[i])) {
                sv->state = SVC_UP;
                sv->up_since_ms = now;
                sv->failures = 0;
                log_line("info", "service %s is up", sv->name);
            } else {
                char msg[256];
                if (wstatus[i] >= 0 && WIFEXITED(wstatus[i]))
                    snprintf(msg, sizeof(msg),
                             "The service '%s' failed to start (status %d).",
                             sv->name, WEXITSTATUS(wstatus[i]));
                else
                    snprintf(msg, sizeof(msg),
                             "The service '%s' failed to start.", sv->name);
                crash_record(&cfg, sv, wstatus[i], msg, now);
                sv->pid = -1;
                sv->state = SVC_FAILED;
                if (!sv->optional)
                    degraded = 1;
            }
        }
        free(ready_fds);
        free(pids);
        free(wstatus);
    }

    /* Cyclic services (excluded from the plan) degrade the boot too. */
    if (plan->cyclic && plan->cyclic[0])
        degraded = 1;

    return degraded;
}

/* ------------------------------------------------------------------ */
/* shutdown / recovery                                                 */
/* ------------------------------------------------------------------ */

static void shutdown_system(int how)
{
    size_t i;
    shutting_down = 1;

    log_line("info", "shutting down");
    for (i = 0; i < nservices; i++) {
        Service *sv = services[i];
        if (sv && sv->pid > 0)
            killpg(sv->pid, SIGTERM);
    }
    sleep(3);
    for (i = 0; i < nservices; i++) {
        Service *sv = services[i];
        if (sv && sv->pid > 0)
            killpg(sv->pid, SIGKILL);
    }
    sync();
    log_close();
    reboot(how);
    _exit(0);
}

static void emergency_shell(void)
{
    pid_t pid = fork();
    if (pid == 0) {
        int fd = open("/dev/ttyS0", O_RDWR);
        if (fd >= 0) {
            dup2(fd, 0);
            dup2(fd, 1);
            dup2(fd, 2);
        }
        execl("/bin/sh", "sh", "-l", (char *)NULL);
        _exit(127);
    }
    log_line("warn", "emergency shell on ttyS0 (pid %d)", pid);
}

/* ------------------------------------------------------------------ */
/* supervision loop                                                    */
/* ------------------------------------------------------------------ */

static void supervise(void)
{
    sigset_t mask;
    int sfd;
    struct pollfd pfd;
    long long target_ms = now_ms();

    log_line("info", "boot target reached in %lld ms", target_ms);

    sigemptyset(&mask);
    sigaddset(&mask, SIGCHLD);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGTERM);
    sigaddset(&mask, SIGUSR1);
    sigaddset(&mask, SIGUSR2);
    sfd = signalfd(-1, &mask, SFD_CLOEXEC | SFD_NONBLOCK);
    if (sfd < 0) {
        log_line("error", "signalfd failed: %s — falling back to wait()",
                 strerror(errno));
        for (;;)
            pause();
    }

    pfd.fd = sfd;
    pfd.events = POLLIN;

    for (;;) {
        struct signalfd_siginfo si;
        long long now = now_ms();
        long long earliest = -1;
        int timeout = -1;
        size_t i;
        ssize_t n;

        for (i = 0; i < nservices; i++) {
            Service *sv = services[i];
            if (sv && sv->next_restart_ms &&
                (earliest < 0 || sv->next_restart_ms < earliest))
                earliest = sv->next_restart_ms;
        }
        if (earliest >= 0) {
            long long diff = earliest - now;
            timeout = diff > 0 ? (int)(diff + 1) : 0;
        }

        do {
            n = poll(&pfd, 1, timeout);
        } while (n < 0 && errno == EINTR);

        if (n > 0) {
            while (read(sfd, &si, sizeof(si)) == (ssize_t)sizeof(si)) {
                switch (si.ssi_signo) {
                case SIGCHLD: {
                    int status;
                    pid_t pid;
                    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
                        Service *sv = service_by_pid(pid);
                        if (sv && !shutting_down)
                            handle_death(sv, status, now_ms());
                    }
                    break;
                }
                case SIGINT:
                case SIGTERM:
                    shutdown_system(RB_POWER_OFF);
                    break;
                case SIGUSR1:
                    emergency_shell();
                    break;
                case SIGUSR2:
                    shutdown_system(RB_AUTOBOOT);
                    break;
                default:
                    break;
                }
            }
        }

        maybe_restart(now_ms());
    }
}

/* ------------------------------------------------------------------ */
/* dry-run                                                             */
/* ------------------------------------------------------------------ */

static int dry_run(const char *dir)
{
    Plan plan;
    int rc;

    /* No log file in dry-run: log_line() mirrors to stdout anyway. */
    if (init_config_load("/etc/aura/init.conf", &cfg) != 0)
        log_line("warn", "no init.conf — defaults apply");
    services = service_parse_dir(dir, &nservices);
    if (!services || nservices == 0) {
        log_line("error", "no services found in %s", dir);
        return 1;
    }
    rc = plan_build(services, nservices, &plan);
    plan_print(&plan, stdout);
    log_line("info", "%zu service(s), %zu wave(s)%s", nservices,
             plan.nwaves, rc ? " (cycles!)" : "");
    plan_free(&plan);
    return rc != 0;
}

/* ------------------------------------------------------------------ */
/* entry                                                               */
/* ------------------------------------------------------------------ */

int main(int argc, char **argv)
{
    Plan plan;
    int degraded;
    sigset_t mask;
    struct timespec ts;
    long long now;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    boot_start_ms = (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
    now = 0; /* relative to boot_start_ms below */

    if (argc > 1 && !strcmp(argv[1], "--version")) {
        printf("aura-init %s (Aura OS)\n", AURA_INIT_VERSION);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "--dry-run")) {
        const char *dir = "/etc/aura/services";
        if (argc > 3 && !strcmp(argv[2], "--services"))
            dir = argv[3];
        return dry_run(dir);
    }

    /* PID 1: block everything we handle, then drive via signalfd. */
    sigemptyset(&mask);
    sigaddset(&mask, SIGCHLD);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGTERM);
    sigaddset(&mask, SIGUSR1);
    sigaddset(&mask, SIGUSR2);
    sigaddset(&mask, SIGPIPE);
    sigprocmask(SIG_BLOCK, &mask, NULL);
    signal(SIGPIPE, SIG_IGN);

    mount_filesystems();
    if (init_config_load("/etc/aura/init.conf", &cfg) != 0)
        log_line("warn", "no /etc/aura/init.conf — defaults apply");
    mkdir_p(cfg.log_dir, 0755);
    mkdir_p(cfg.crash_dir, 0755);
    {
        char path[300];
        snprintf(path, sizeof(path), "%s/init.log", cfg.log_dir);
        log_open(path);
    }
    set_identity();

    services = service_parse_dir(cfg.services_dir, &nservices);
    if (!services || nservices == 0) {
        log_line("error", "no services in %s — emergency shell only",
                 cfg.services_dir);
        supervise(); /* idle supervision; SIGUSR1 still gives a shell */
    }

    if (plan_build(services, nservices, &plan) != 0)
        log_line("error", "start plan contains dependency cycles");

    log_line("info", "starting %zu service(s) in %zu wave(s)", nservices,
             plan.nwaves);
    plan_print(&plan, stdout);

    now = now_ms() - boot_start_ms;
    degraded = start_plan(&plan, now);

    if (degraded)
        log_line("error", "boot completed with failures (see crash records)");
    else
        log_line("info", "boot completed cleanly");

    plan_free(&plan);
    supervise();
    return 0; /* unreachable */
}
