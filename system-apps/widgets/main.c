/* Aura OS — aura-widgets CLI. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "widgets.h"
#include "ui.h"
#include "tokens.h"

int main(int argc, char **argv)
{
    if (argc >= 2 && !strcmp(argv[1], "cal")) {
        int y = 2026, m = 8;
        if (argc >= 3)
            y = atoi(argv[2]);
        if (argc >= 4)
            m = atoi(argv[3]);
        printf("%04d-%02d: %d days, first weekday %d\n", y, m,
               cal_days_in_month(y, m), cal_weekday(y, m, 1));
        return 0;
    }
    if (argc >= 2 && !strcmp(argv[1], "note") && argc >= 3) {
        char **notes = NULL;
        int n = 0;
        notes_load(&notes, &n, notes_path());
        notes_add(&notes, &n, argv[2]);
        notes_save(notes, n, notes_path());
        free(notes);
        return 0;
    }
    if (argc >= 3 && !strcmp(argv[1], "--render")) {
        AuraCanvas *c = ui_canvas(420, 460,
                                  ui_dark ? (AuraColor)AURA_COLOR_DARK_BACKGROUND
                                          : (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        char **notes = NULL;
        int n = 0, i;
        notes_load(&notes, &n, notes_path());
        if (!c)
            return 1;
        widgets_render(c, 10, 10, 400, 440, 2026, 8, 19, notes, n);
        ui_save_ppm(c, argv[2]);
        ui_canvas_free(c);
        for (i = 0; i < n; i++)
            free(notes[i]);
        free(notes);
        return 0;
    }
    fprintf(stderr,
            "aura-widgets — desktop widgets\n"
            "usage: aura-widgets cal [year] [month]\n"
            "       aura-widgets note <text>\n"
            "       aura-widgets --render <out.ppm>\n");
    return 2;
}
