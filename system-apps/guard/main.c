/* Aura OS — aura-guard CLI. GPL-3.0-or-later. */
#include <stdio.h>
#include <string.h>

#include "guard.h"
#include "ui.h"
#include "tokens.h"

int main(int argc, char **argv)
{
    const char *name = argc >= 2 ? argv[1] : "app.exe";
    const char *origin = argc >= 3 ? argv[2] : "the internet";

    if (argc >= 3 && !strcmp(argv[1], "--render")) {
        AuraCanvas *c = ui_canvas(760, 480,
                                  ui_dark ? (AuraColor)AURA_COLOR_DARK_BACKGROUND
                                          : (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        if (!c)
            return 1;
        guard_render(c, 10, 10, 740, 460, name, origin);
        ui_save_ppm(c, argv[2]);
        ui_canvas_free(c);
        return 0;
    }
    if (argc >= 2 && !strcmp(argv[1], "--decide") && argc >= 3) {
        int d = guard_decision(argv[2]);
        printf("%d\n", d);
        return d < 0 ? 1 : 0;
    }
    fprintf(stderr,
            "aura-guard — the App Guard dialog\n"
            "usage: aura-guard <file> [origin]\n"
            "       aura-guard --render <out.ppm>\n"
            "       aura-guard --decide <yes|no>\n");
    return 2;
}
