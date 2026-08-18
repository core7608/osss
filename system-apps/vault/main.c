/* Aura OS — aura-vault CLI. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vault.h"
#include "ui.h"
#include "tokens.h"

int main(int argc, char **argv)
{
    const char *dir = argc >= 2 ? argv[1] : "/aura/backups";
    VSnap *snaps = NULL;
    int n, i;
    int *keep;

    if (argc >= 3 && !strcmp(argv[1], "--render")) {
        AuraCanvas *c = ui_canvas(820, 480,
                                  ui_dark ? (AuraColor)AURA_COLOR_DARK_BACKGROUND
                                          : (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        n = vault_snaps(dir, &snaps);
        keep = calloc((size_t)(n > 0 ? n : 1), sizeof(int));
        if (n > 0)
            vault_prune_plan(snaps, n, keep);
        if (!c)
            return 1;
        vault_render(c, 20, 20, 780, 440, snaps, n, keep, 0);
        ui_save_ppm(c, argv[2]);
        ui_canvas_free(c);
        free(keep);
        vault_snaps_free(snaps);
        return 0;
    }

    n = vault_snaps(dir, &snaps);
    if (n < 0) {
        fprintf(stderr, "aura-vault: no snapshots at %s\n", dir);
        return 1;
    }
    keep = calloc((size_t)(n > 0 ? n : 1), sizeof(int));
    if (n > 0) {
        int kept = vault_prune_plan(snaps, n, keep);
        printf("%d snapshot(s); retention keeps %d\n", n, kept);
        for (i = 0; i < n; i++)
            printf("  %-20s %s\n", snaps[i].name,
                   keep[i] ? "kept" : "prune");
    } else {
        printf("no snapshots yet — Aura Vault takes one every hour\n");
    }
    free(keep);
    vault_snaps_free(snaps);
    return 0;
}
