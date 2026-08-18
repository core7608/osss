/* Aura OS — aura-firewall CLI. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "firewall.h"
#include "ui.h"
#include "tokens.h"

int main(int argc, char **argv)
{
    /* the base policy + a few per-app rules (real rules come from the
     * settings app + per-app sandbox marks) */
    FwRule rules[] = {
        { "", 1, 0 },          /* system outbound: allow */
        { "App Bridge", 1, 0 },/* Windows apps may connect out */
        { "App Bridge", 0, 1 },/* but never accept inbound */
        { "Aura Connect", 1, 0 },
    };
    char summary[512];

    if (argc >= 3 && !strcmp(argv[1], "--render")) {
        AuraCanvas *c = ui_canvas(820, 480,
                                  ui_dark ? (AuraColor)AURA_COLOR_DARK_BACKGROUND
                                          : (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        if (!c)
            return 1;
        firewall_render(c, 20, 20, 780, 440, rules, 4, 0);
        ui_save_ppm(c, argv[2]);
        ui_canvas_free(c);
        return 0;
    }
    if (argc >= 2 && !strcmp(argv[1], "nft")) {
        char *script = fw_generate_nft(rules, 4, 0, 1);
        printf("%s", script);
        free(script);
        return 0;
    }
    fw_summary(rules, 4, summary, sizeof(summary));
    printf("%s", summary);
    return 0;
}
