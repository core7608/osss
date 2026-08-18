/* Aura OS — aura-crash unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../crash.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

static const char *record =
    "{\n"
    "  \"format\": \"aura-crash-1\",\n"
    "  \"name\": \"The service 'demo' quit unexpectedly.\",\n"
    "  \"kind\": \"service\",\n"
    "  \"command\": \"/bin/false\",\n"
    "  \"signal\": 11,\n"
    "  \"message\": \"The service 'demo' quit unexpectedly.\",\n"
    "  \"uptime_ms\": 42,\n"
    "  \"timestamp\": 1700000000\n"
    "}\n";

int main(void)
{
    CrashRec r;
    char dir[256], cmd[600];
    CrashRec **rs = NULL;
    int n, i;

    printf("aura-crash tests\n");

    CHECK(crash_parse(record, &r) == 0);
    CHECK(strstr(r.name, "demo") != NULL);
    CHECK(r.signal == 11);
    CHECK(r.exit_status == 0);
    CHECK(r.timestamp == 1700000000LL);
    crash_rec_free(&r);

    /* rejects non-aura records */
    CHECK(crash_parse("{\"format\":\"something-else\"}", &r) != 0);

    /* scan a directory */
    snprintf(dir, sizeof(dir), "/tmp/aura-crash-test-%d", (int)getpid());
    snprintf(cmd, sizeof(cmd), "rm -rf %s && mkdir -p %s", dir, dir);
    system(cmd);
    {
        char p[600];
        FILE *f;
        snprintf(p, sizeof(p), "%s/demo-1.aura-crash", dir);
        f = fopen(p, "w");
        if (f) { fputs(record, f); fclose(f); }
        snprintf(p, sizeof(p), "%s/junk.txt", dir);
        f = fopen(p, "w");
        if (f) { fputs("not a record", f); fclose(f); }
    }
    n = crash_scan(dir, &rs);
    CHECK(n == 1);
    CHECK(rs[0]->signal == 11);
    crash_recs_free(rs);
    (void)i;
    snprintf(cmd, sizeof(cmd), "rm -rf %s", dir);
    system(cmd);

    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
