/* Aura OS — aura-update CLI. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "update.h"
#include "ui.h"
#include "tokens.h"

int main(int argc, char **argv)
{
    if (argc >= 2 && !strcmp(argv[1], "apply")) {
        const char *slotfile = argc >= 3 ? argv[2] : "/etc/aura/boot/slot";
        char cur = upd_slot_read(slotfile);
        char next = upd_slot_next(cur);
        if (upd_slot_write(slotfile, next) != 0) {
            fprintf(stderr, "aura-update: cannot switch the boot slot\n");
            return 1;
        }
        printf("updated installed; boot slot switched %c -> %c; "
               "restart to finish\n", cur, next);
        return 0;
    }
    if (argc >= 2 && !strcmp(argv[1], "check")) {
        const char *man = argc >= 3 ? argv[2] : "/etc/aura/update-manifest";
        UpdManifest m = { 0 };
        snprintf(m.version, sizeof(m.version), "1.0");
        if (upd_manifest_load(man, &m) != 0) {
            printf("Aura OS is up to date\n");
            return 0;
        }
        printf("update available: Aura OS %s\n", m.version);
        return 1; /* non-zero = update pending (script-friendly) */
    }
    if (argc >= 3 && !strcmp(argv[1], "--render")) {
        AuraCanvas *c = ui_canvas(820, 480,
                                  ui_dark ? (AuraColor)AURA_COLOR_DARK_BACKGROUND
                                          : (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        if (!c)
            return 1;
        {
            int stage = argc >= 4 ? atoi(argv[3]) : 2;
            update_render(c, 20, 20, 780, 440, (UpdStage)stage, "1.1", 63);
        }
        ui_save_ppm(c, argv[2]);
        ui_canvas_free(c);
        return 0;
    }
    fprintf(stderr,
            "aura-update — the Aura OS software updater\n"
            "usage: aura-update check [manifest]\n"
            "       aura-update apply [slotfile]\n"
            "       aura-update --render <out.ppm>\n");
    return 2;
}
