/* Aura OS — aura-firewall: nftables policy generation + simple GUI.
 * GPL-3.0-or-later. No raw iptables anywhere in the product.
 */
#define _GNU_SOURCE
#include "firewall.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tokens.h"

char *fw_generate_nft(FwRule *rules, int n,
                      int default_in_allow, int default_out_allow)
{
    char *out = malloc(4096);
    size_t used = 0;
    int i;

    if (!out)
        return NULL;
#define APP(...) do { \
    int w = snprintf(out + used, 4096 - used, __VA_ARGS__); \
    if (w > 0) used += (size_t)w; } while (0)

    APP("table inet aura {\n");
    APP("  chain input {\n");
    APP("    type filter hook input priority 0; policy %s;\n",
        default_in_allow ? "accept" : "drop");
    APP("    ct state established,related accept\n");
    APP("    iif lo accept\n");
    for (i = 0; i < n; i++)
        if (rules[i].inbound)
            APP("    meta mark %s accept\n",
                rules[i].allow ? "1" : "0");
    APP("  }\n");
    APP("  chain output {\n");
    APP("    type filter hook output priority 0; policy %s;\n",
        default_out_allow ? "accept" : "drop");
    for (i = 0; i < n; i++)
        if (!rules[i].inbound)
            APP("    meta mark %s accept\n",
                rules[i].allow ? "1" : "0");
    APP("  }\n");
    APP("}\n");
#undef APP
    return out;
}

void fw_summary(FwRule *rules, int n, char *out, size_t outsz)
{
    size_t used = 0;
    int i;
    used += (size_t)snprintf(out + used, outsz - used,
                             "Firewall: %d rule(s)\n", n);
    for (i = 0; i < n && used < outsz - 64; i++)
        used += (size_t)snprintf(out + used, outsz - used, "  %s %s %s\n",
                                 rules[i].app,
                                 rules[i].allow ? "allow" : "deny",
                                 rules[i].inbound ? "in" : "out");
}

void firewall_render(AuraCanvas *c, int x, int y, int w, int h,
                     FwRule *rules, int n, int selected)
{
    int i;
    ui_window(c, x, y, w, h, "Firewall", true);
    for (i = 0; i < n && i < 10; i++) {
        char row[128];
        snprintf(row, sizeof(row), "%s (%s)", rules[i].app[0] ? rules[i].app
                                                               : "System",
                 rules[i].inbound ? "incoming" : "outgoing");
        ui_row(c, x + 20, y + AURA_WINDOW_TITLEBAR_HEIGHT + 12 + i * 30,
               w - 90, row, rules[i].allow ? "Allow" : "Deny",
               i == selected);
    }
    draw_text(c->pix, c->w, c->h, x + 20, y + h - 34,
              "Default: incoming connections are blocked", 1,
              ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_SECONDARY
                      : (AuraColor)AURA_COLOR_LIGHT_TEXT_SECONDARY);
}
