/* Aura OS — aura-vault unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../vault.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

int main(void)
{
    char dir[256], cmd[600];
    VSnap *snaps = NULL;
    int n, i, *keep, kept;

    printf("aura-vault tests\n");

    /* fixture: 100 hourly snapshots over ~5 days */
    snprintf(dir, sizeof(dir), "/tmp/aura-vault-test-%d", (int)getpid());
    snprintf(cmd, sizeof(cmd), "rm -rf %s && mkdir -p %s", dir, dir);
    system(cmd);
    {
        long long base = 1700000000LL;
        for (i = 0; i < 100; i++) {
            char p[600];
            snprintf(p, sizeof(p), "%s/aura-%lld", dir, base + i * 3600LL);
            { FILE *f = fopen(p, "w"); if (f) fclose(f); }
        }
    }

    n = vault_snaps(dir, &snaps);
    CHECK(n == 100);
    /* newest first */
    CHECK(snaps[0].ts > snaps[1].ts);

    keep = calloc((size_t)n, sizeof(int));
    kept = vault_prune_plan(snaps, n, keep);
    CHECK(kept <= 24 + 30 + 12); /* the retention bound */
    CHECK(kept >= 24);           /* all hourly slots filled */
    CHECK(keep[0] == 1);         /* newest always kept */
    {
        int prune = 0;
        for (i = 0; i < n; i++)
            if (!keep[i])
                prune++;
        CHECK(prune > 0);        /* something gets pruned */
    }
    free(keep);

    /* 2 snapshots: both kept */
    {
        int k2[2];
        long long ts = snaps[0].ts;
        VSnap two[2] = { { ts, (char *)"a" }, { ts - 3600, (char *)"b" } };
        int kept2 = vault_prune_plan(two, 2, k2);
        CHECK(kept2 == 2);
    }

    vault_snaps_free(snaps);
    snprintf(cmd, sizeof(cmd), "rm -rf %s", dir);
    system(cmd);
    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
