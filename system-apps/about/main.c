/* Aura OS — aura-about CLI. GPL-3.0-or-later. */
#include <stdio.h>
#include <string.h>

#include "about.h"
#include "ui.h"
#include "tokens.h"

int main(int argc, char **argv)
{
    int legal = 0;
    int i;

    for (i = 1; i < argc; i++)
        if (!strcmp(argv[i], "--legal"))
            legal = 1;

    if (argc >= 2 && !strcmp(argv[1], "--legal"))
        legal = 1;
    if (argc >= 3 && !strcmp(argv[1], "--render")) {
        AuraCanvas *c = ui_canvas(720, 460,
                                  ui_dark ? (AuraColor)AURA_COLOR_DARK_BACKGROUND
                                          : (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        Fact *facts = NULL;
        about_facts(&facts);
        if (!c)
            return 1;
        about_render(c, 20, 20, 680, 420, legal, facts);
        ui_save_ppm(c, argv[2]);
        ui_canvas_free(c);
        about_facts_free(facts);
        return 0;
    }
    if (argc >= 2 && !strcmp(argv[1], "--legal")) {
        printf("%s\n", about_legal_text());
        return 0;
    }
    {
        Fact *facts = NULL;
        int n = about_facts(&facts), j;
        printf("Aura OS 1.0 (Horizon)\n");
        for (j = 0; j < n; j++)
            printf("  %s: %s\n", facts[j].key, facts[j].value);
        about_facts_free(facts);
    }
    return 0;
}
