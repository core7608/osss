/* Aura OS — aura-settings CLI. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"
#include "ui.h"
#include "tokens.h"

int main(int argc, char **argv)
{
    int n = 0, i;
    SSection **secs = settings_registry(&n);

    if (argc >= 2 && !strcmp(argv[1], "list")) {
        for (i = 0; secs[i]; i++)
            printf("%s\n", secs[i]->label);
        return 0;
    }
    if (argc == 3 && !strcmp(argv[1], "get")) {
        const char *v = settings_get(secs, argv[2]);
        if (!v) {
            fprintf(stderr, "aura-settings: no such setting '%s'\n", argv[2]);
            return 1;
        }
        printf("%s\n", v);
        return 0;
    }
    if (argc == 4 && !strcmp(argv[1], "set")) {
        if (settings_set(secs, argv[2], argv[3]) != 0) {
            fprintf(stderr, "aura-settings: no such setting '%s'\n", argv[2]);
            return 1;
        }
        if (settings_save(secs, settings_config_path()) != 0)
            return 1;
        return 0;
    }
    if (argc >= 3 && !strcmp(argv[1], "--render")) {
        int section = argc >= 4 ? atoi(argv[3]) : 0;
        AuraCanvas *c = ui_canvas(960, 600,
                                  ui_dark ? (AuraColor)AURA_COLOR_DARK_BACKGROUND
                                          : (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        if (!c)
            return 1;
        settings_render(c, 10, 10, 940, 580, secs, section);
        ui_save_ppm(c, argv[2]);
        ui_canvas_free(c);
        return 0;
    }
    fprintf(stderr,
            "aura-settings — the Aura OS settings app\n"
            "usage: aura-settings list\n"
            "       aura-settings get <id>\n"
            "       aura-settings set <id> <value>\n"
            "       aura-settings --render <out.ppm>\n");
    return 2;
}
