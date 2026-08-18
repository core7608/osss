/* Aura OS — aura-activity CLI. GPL-3.0-or-later. */
#include <stdio.h>
#include <string.h>

#include "activity.h"
#include "ui.h"
#include "tokens.h"

int main(int argc, char **argv)
{
    ActGroup **g = NULL;
    int n, i;

    if (argc >= 3 && !strcmp(argv[1], "--render")) {
        AuraCanvas *c = ui_canvas(900, 560,
                                  ui_dark ? (AuraColor)AURA_COLOR_DARK_BACKGROUND
                                          : (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        n = act_scan("/proc", &g);
        if (!c)
            return 1;
        activity_render(c, 20, 20, 860, 520, g, n, 0);
        ui_save_ppm(c, argv[2]);
        ui_canvas_free(c);
        act_groups_free(g);
        return 0;
    }

    n = act_scan("/proc", &g);
    if (n < 0) {
        fprintf(stderr, "aura-activity: cannot read process information\n");
        return 1;
    }
    printf("%-24s %10s %12s\n", "Process", "Memory", "CPU (ticks)");
    for (i = 0; g[i]; i++)
        printf("%-24s %8lld KB %12lld\n", g[i]->friendly, g[i]->rss_kb,
               g[i]->cpu_ticks);
    act_groups_free(g);
    return 0;
}
