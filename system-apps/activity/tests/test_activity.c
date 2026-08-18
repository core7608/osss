/* Aura OS — aura-activity unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../activity.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

static void put_stat(const char *dir, const char *pid, const char *comm,
                     long long utime, long long stime)
{
    char path[512];
    FILE *f;
    snprintf(path, sizeof(path), "%s/%s/stat", dir, pid);
    f = fopen(path, "w");
    if (!f)
        return;
    /* pid (comm) state ppid pgrp session tty tpgid flags minflt cminflt
     * majflt cmajflt utime stime ... -> utime = token 11, stime = 12 */
    fprintf(f, "%s (%s) S 1 1 1 0 -1 4194304 0 0 0 0 %lld %lld\n", pid, comm,
            utime, stime);
    fclose(f);
}

static void put_statm(const char *dir, const char *pid, long long rss_pages)
{
    char path[512];
    FILE *f;
    snprintf(path, sizeof(path), "%s/%s/statm", dir, pid);
    f = fopen(path, "w");
    if (f)
        fprintf(f, "%lld %lld 0 0 0 0 0\n", rss_pages * 4, rss_pages);
    if (f)
        fclose(f);
}

int main(void)
{
    char dir[256];
    ActGroup **g = NULL;
    int n, i, shell_found = 0, bridge_found = 0, bg_found = 0;
    char friendly[64];

    printf("aura-activity tests\n");

    /* registry */
    act_friendly_name("aura-shell", friendly, sizeof(friendly));
    CHECK(!strcmp(friendly, "Aura Shell"));
    act_friendly_name("wine64", friendly, sizeof(friendly));
    CHECK(!strcmp(friendly, "App Bridge"));
    act_friendly_name("wineserver64", friendly, sizeof(friendly));
    CHECK(!strcmp(friendly, "App Bridge"));
    act_friendly_name("something-weird", friendly, sizeof(friendly));
    CHECK(!strcmp(friendly, "Background process"));

    /* fixture /proc */
    snprintf(dir, sizeof(dir), "/tmp/aura-proc-test-%d", (int)getpid());
    {
        char cmd[600];
        snprintf(cmd, sizeof(cmd), "rm -rf %s && mkdir -p %s", dir, dir);
        system(cmd);
        snprintf(cmd, sizeof(cmd), "mkdir -p %s/1 %s/2 %s/3 %s/4", dir, dir,
                 dir, dir);
        system(cmd);
    }
    put_stat(dir, "1", "aura-shell", 100, 50);
    put_statm(dir, "1", 1000);
    put_stat(dir, "2", "wine64", 200, 100);
    put_statm(dir, "2", 500);
    put_stat(dir, "3", "wineserver", 10, 5);
    put_statm(dir, "3", 200);
    put_stat(dir, "4", "odd-daemon", 5, 5);
    put_statm(dir, "4", 50);

    n = act_scan(dir, &g);
    CHECK(n == 3); /* aura-shell, App Bridge (wine64+wineserver), bg */
    for (i = 0; g && g[i]; i++) {
        if (!strcmp(g[i]->friendly, "Aura Shell"))
            shell_found = 1;
        if (!strcmp(g[i]->friendly, "App Bridge")) {
            bridge_found = 1;
            CHECK(g[i]->rss_kb == (500 + 200) * 4);
            CHECK(g[i]->cpu_ticks == 200 + 100 + 10 + 5);
        }
        if (!strcmp(g[i]->friendly, "Background process"))
            bg_found = 1;
    }
    CHECK(shell_found && bridge_found && bg_found);
    /* sorted by memory desc: Aura Shell (4000) first */
    CHECK(g && g[0] && !strcmp(g[0]->friendly, "Aura Shell"));
    act_groups_free(g);

    {
        char cmd[600];
        snprintf(cmd, sizeof(cmd), "rm -rf %s", dir);
        system(cmd);
    }
    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
