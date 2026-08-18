/* Aura OS — aura-crash CLI. GPL-3.0-or-later. */
#include <stdio.h>
#include <string.h>

#include "crash.h"
#include "ui.h"
#include "tokens.h"

int main(int argc, char **argv)
{
    const char *dir = argc >= 2 ? argv[1] : "/usr/lib/aura/crash";
    CrashRec **rs = NULL;
    int n, i;

    if (argc >= 3 && !strcmp(argv[1], "--render")) {
        AuraCanvas *c = ui_canvas(820, 480,
                                  ui_dark ? (AuraColor)AURA_COLOR_DARK_BACKGROUND
                                          : (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        n = crash_scan(dir, &rs);
        if (!c)
            return 1;
        crash_render(c, 20, 20, 780, 440, rs, n, 0);
        ui_save_ppm(c, argv[2]);
        ui_canvas_free(c);
        crash_recs_free(rs);
        return 0;
    }

    n = crash_scan(dir, &rs);
    if (n < 0) {
        fprintf(stderr, "aura-crash: no crash records at %s\n", dir);
        return 1;
    }
    if (n == 0)
        printf("No crash reports\n");
    for (i = 0; rs[i]; i++)
        printf("%-24s %s\n", rs[i]->name, rs[i]->message);
    crash_recs_free(rs);
    return 0;
}
