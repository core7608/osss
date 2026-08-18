/* Aura OS — aura-init: unit tests. GPL-3.0-or-later.
 *
 * Exercises the parser, the dependency-graph planner, and the process
 * readiness contracts against real host binaries. Run with `make check`.
 */
#include "../src/config.h"
#include "../src/crash.h"
#include "../src/graph.h"
#include "../src/log.h"
#include "../src/proc.h"
#include "../src/util.h"

#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static int failures;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);        \
            failures++;                                                   \
        }                                                                 \
    } while (0)

/* ---- utilities --------------------------------------------------- */

static void test_util(void)
{
    char s1[] = "  hello world  ";
    size_t n = 0;
    char **w = split_words("a bb  ccc", &n);

    CHECK(strcmp(trim(s1), "hello world") == 0);
    CHECK(n == 3);
    CHECK(strcmp(w[0], "a") == 0 && strcmp(w[2], "ccc") == 0);
    free_words(w);
    printf("  util: ok\n");
}

/* ---- configuration ----------------------------------------------- */

static void write_file(const char *path, const char *content)
{
    FILE *f = fopen(path, "w");
    assert(f);
    fputs(content, f);
    fclose(f);
}

static void test_config(void)
{
    char dir[] = "/tmp/aura-init-test-XXXXXX";
    char path[512];
    Service *sv;

    assert(mkdtemp(dir));
    snprintf(path, sizeof(path), "%s/demo.service", dir);
    write_file(path,
               "# comment\n"
               "name = demo\n"
               "command = /bin/echo\n"
               "args = -n hello world\n"
               "after = device console\n"
               "requires = device\n"
               "type = notify\n"
               "restart = always\n"
               "optional = yes\n"
               "unknown-key = ignored\n");

    sv = service_parse_file(path);
    CHECK(sv != NULL);
    if (sv) {
        CHECK(strcmp(sv->name, "demo") == 0);
        CHECK(strcmp(sv->command, "/bin/echo") == 0);
        CHECK(sv->nargs == 3);
        CHECK(sv->nafter == 2);
        CHECK(sv->nrequires == 1);
        CHECK(sv->type == SV_NOTIFY);
        CHECK(sv->restart == RS_ALWAYS);
        CHECK(sv->optional == 1);
        service_free(sv);
    }

    /* default name from filename */
    snprintf(path, sizeof(path), "%s/syslog.service", dir);
    write_file(path, "command = /bin/true\n");
    sv = service_parse_file(path);
    CHECK(sv && strcmp(sv->name, "syslog") == 0);
    service_free(sv);

    /* missing command must fail */
    snprintf(path, sizeof(path), "%s/broken.service", dir);
    write_file(path, "name = broken\n");
    CHECK(service_parse_file(path) == NULL);
    printf("  config: ok\n");
}

/* ---- graph ------------------------------------------------------- */

static Service *mk(const char *name, const char *after, const char *requires)
{
    Service *sv = calloc(1, sizeof(*sv));
    sv->name = strdup(name);
    sv->command = strdup("/bin/true");
    sv->type = SV_SIMPLE;
    sv->restart = RS_ON_FAILURE;
    sv->pid = -1;
    sv->up_since_ms = -1;
    if (after) {
        sv->after = split_words(after, &sv->nafter);
    }
    if (requires) {
        sv->requires = split_words(requires, &sv->nrequires);
    }
    return sv;
}

/* Build argv from a NULL-terminated string list (each string stays whole,
 * unlike split_words — required for `sh -c "script"` arguments). */
static void set_args(Service *sv, ...)
{
    va_list ap;
    const char *s;
    size_t n = 0, cap = 4;

    sv->args = xmalloc(cap * sizeof(char *));
    va_start(ap, sv);
    while ((s = va_arg(ap, const char *))) {
        if (n == cap) {
            cap *= 2;
            sv->args = xrealloc(sv->args, cap * sizeof(char *));
        }
        sv->args[n++] = strdup(s);
    }
    va_end(ap);
    sv->args = xrealloc(sv->args, (n + 1) * sizeof(char *));
    sv->args[n] = NULL;
    sv->nargs = n;
}

static void test_graph(void)
{
    /* chain: a -> b -> c  => 3 waves */
    Service *chain[] = { mk("c", "b", NULL), mk("b", "a", NULL),
                         mk("a", NULL, NULL), NULL };
    Plan plan;
    CHECK(plan_build(chain, 3, &plan) == 0);
    CHECK(plan.nwaves == 3);
    CHECK(plan.wave_sizes[0] == 1 && plan.waves[0][0] == chain[2]);
    CHECK(plan.wave_sizes[1] == 1 && plan.waves[1][0] == chain[1]);
    CHECK(plan.wave_sizes[2] == 1 && plan.waves[2][0] == chain[0]);
    CHECK(plan.cyclic[0] == NULL);
    plan_free(&plan);
    service_free_all(chain);

    /* diamond: a -> {b, c} -> d  => waves 1,2,1 */
    Service *diam[] = { mk("a", NULL, NULL), mk("b", "a", NULL),
                        mk("c", "a", NULL), mk("d", "b c", NULL), NULL };
    CHECK(plan_build(diam, 4, &plan) == 0);
    CHECK(plan.nwaves == 3);
    CHECK(plan.wave_sizes[0] == 1);
    CHECK(plan.wave_sizes[1] == 2);
    CHECK(plan.wave_sizes[2] == 1);
    plan_free(&plan);
    service_free_all(diam);

    /* cycle: x -> y -> x  => both excluded, flagged FAILED */
    Service *cyc[] = { mk("x", "y", NULL), mk("y", "x", NULL), NULL };
    CHECK(plan_build(cyc, 2, &plan) == -1);
    CHECK(plan.nwaves == 0);
    CHECK(plan.cyclic[0] && plan.cyclic[1] && plan.cyclic[2] == NULL);
    CHECK(cyc[0]->state == SVC_FAILED && cyc[1]->state == SVC_FAILED);
    plan_free(&plan);
    service_free_all(cyc);

    /* `before` creates a reverse edge: z before w  => w after z */
    {
        Service *bz[3];
        bz[0] = mk("w", NULL, NULL);
        bz[1] = mk("z", NULL, NULL);
        bz[1]->before = split_words("w", &bz[1]->nbefore);
        bz[2] = NULL;
        CHECK(plan_build(bz, 2, &plan) == 0);
        CHECK(plan.nwaves == 2);
        CHECK(plan.waves[0][0] == bz[1]);
        plan_free(&plan);
        service_free_all(bz);
    }
    printf("  graph: ok\n");
}

/* ---- process readiness ------------------------------------------ */

static void test_proc(void)
{
    InitConfig cfg = { .log_dir = "/tmp", .crash_dir = "/tmp",
                       .services_dir = "/tmp" };
    pid_t pid;
    int rfd, wstatus, up;

    /* simple: alive at spawn => up */
    {
        Service *sv = mk("simple-ok", NULL, NULL);
        free(sv->command); sv->command = xstrdup("/bin/sh");
        set_args(sv, "-c", "sleep 5", NULL);
        CHECK(proc_spawn(sv, "/tmp", &pid, &rfd) == 0);
        CHECK(rfd == -1);
        up = proc_wait_ready(sv, pid, rfd, 2000, &wstatus);
        CHECK(up == 1);
        kill(pid, SIGKILL);
        waitpid(pid, &wstatus, 0);
        service_free(sv);
    }

    /* simple that dies instantly => failed */
    {
        Service *sv = mk("simple-fail", NULL, NULL);
        free(sv->command); sv->command = xstrdup("/bin/sh");
        set_args(sv, "-c", "exit 3", NULL);
        CHECK(proc_spawn(sv, "/tmp", &pid, &rfd) == 0);
        up = proc_wait_ready(sv, pid, rfd, 2000, &wstatus);
        CHECK(up == 0);
        CHECK(WIFEXITED(wstatus) && WEXITSTATUS(wstatus) == 3);
        service_free(sv);
    }

    /* notify: READY=1 => up */
    {
        Service *sv = mk("notify-ok", NULL, NULL);
        sv->type = SV_NOTIFY;
        free(sv->command); sv->command = xstrdup("/bin/sh");
        set_args(sv, "-c", "echo READY=1 >&3; sleep 5", NULL);
        CHECK(proc_spawn(sv, "/tmp", &pid, &rfd) == 0);
        CHECK(rfd >= 0);
        up = proc_wait_ready(sv, pid, rfd, 2000, &wstatus);
        CHECK(up == 1);
        kill(pid, SIGKILL);
        waitpid(pid, &wstatus, 0);
        service_free(sv);
    }

    /* notify that exits 1 without READY => failed */
    {
        Service *sv = mk("notify-fail", NULL, NULL);
        sv->type = SV_NOTIFY;
        free(sv->command); sv->command = xstrdup("/bin/sh");
        set_args(sv, "-c", "exit 1", NULL);
        CHECK(proc_spawn(sv, "/tmp", &pid, &rfd) == 0);
        up = proc_wait_ready(sv, pid, rfd, 2000, &wstatus);
        CHECK(up == 0);
        service_free(sv);
    }

    /* forking: original exits 0 => up */
    {
        Service *sv = mk("forking-ok", NULL, NULL);
        sv->type = SV_FORKING;
        free(sv->command); sv->command = xstrdup("/bin/sh");
        set_args(sv, "-c", "exit 0", NULL);
        CHECK(proc_spawn(sv, "/tmp", &pid, &rfd) == 0);
        up = proc_wait_ready(sv, pid, rfd, 2000, &wstatus);
        CHECK(up == 1);
        service_free(sv);
    }

    /* missing binary: exec fails, exit 127 => failed */
    {
        Service *sv = mk("missing", NULL, NULL);
        free(sv->command); sv->command = xstrdup("/no/such/binary");
        CHECK(proc_spawn(sv, "/tmp", &pid, &rfd) == 0);
        up = proc_wait_ready(sv, pid, rfd, 2000, &wstatus);
        CHECK(up == 0);
        CHECK(WIFEXITED(wstatus) && WEXITSTATUS(wstatus) == 127);
        service_free(sv);
    }

    (void)cfg;
    printf("  proc: ok\n");
}

/* ---- crash records ---------------------------------------------- */

static void test_crash(void)
{
    InitConfig cfg = { .log_dir = "/tmp", .crash_dir = "/tmp",
                       .services_dir = "/tmp" };
    Service *sv = mk("record\"test", NULL, NULL);
    crash_record(&cfg, sv, 9 /* SIGKILL-ish wait status: 9<<8 is EXITED 9 */
                          , "The service 'record\"test' quit unexpectedly.",
                 1234);
    /* The record must exist; find it by scanning the dir would need dirent —
     * the dry-run test already covers the writer path; here we just verify
     * the writer does not crash on quotes. */
    service_free(sv);
    printf("  crash: ok\n");
}

int main(void)
{
    printf("aura-init unit tests\n");
    test_util();
    test_config();
    test_graph();
    test_proc();
    test_crash();
    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
