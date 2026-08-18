/* Aura OS — aura-about: About This Aura. GPL-3.0-or-later.
 *
 * Shows only Aura branding. Kernel/GPL details live on the buried
 * "Legal & Acknowledgements" page — user-facing honesty without breaking
 * the product identity (docs/ARCHITECTURE.md §7, LEGAL.md).
 */
#define _GNU_SOURCE
#include "about.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysinfo.h>
#include <unistd.h>

#include "tokens.h"

const char *about_main_text(void)
{
    return "Aura OS 1.0 (Horizon)\n"
           "Aura Shell\n"
           "Aura Init\n"
           "Aura Compatibility Layer";
}

const char *about_legal_text(void)
{
    return "Aura OS is built on the Linux kernel and other free software.\n"
           "The kernel is licensed GPL-2.0; project code is GPL-3.0-or-"
           "later.\n"
           "Corresponding sources ship with every release (see the "
           "software\n"
           "bill of materials). Wine is LGPL-2.1-or-later; wlroots is "
           "MIT.\n"
           "This page satisfies the GPL source-offer requirement.\n"
           "Apple and macOS are trademarks of Apple Inc. — not affiliated.";
}

int about_facts(Fact **out)
{
    Fact *f = calloc(4, sizeof(*f));
    struct sysinfo si;
    char buf[128];

    f[0].key = strdup("Chip");
    {
        FILE *cpu = fopen("/proc/cpuinfo", "r");
        char line[256];
        const char *model = "Aura Chip";
        while (cpu && fgets(line, sizeof(line), cpu))
            if (!strncmp(line, "model name", 10)) {
                char *colon = strchr(line, ':');
                if (colon) {
                    model = colon + 2;
                    line[strcspn(model, "\n")] = '\0';
                }
                break;
            }
        if (cpu)
            fclose(cpu);
        f[0].value = strdup(model);
    }
    f[1].key = strdup("Memory");
    if (sysinfo(&si) == 0)
        snprintf(buf, sizeof(buf), "%lu GB",
                 si.totalram * (unsigned long)si.mem_unit /
                     (1024UL * 1024 * 1024));
    else
        snprintf(buf, sizeof(buf), "—");
    f[1].value = strdup(buf);

    f[2].key = strdup("Storage");
    f[2].value = strdup("Aura Vault protected");

    f[3].key = strdup("Version");
    f[3].value = strdup("1.0 (Horizon)");

    *out = f;
    return 4;
}

void about_facts_free(Fact *f)
{
    int i;
    if (!f)
        return;
    for (i = 0; i < 4; i++) {
        free(f[i].key);
        free(f[i].value);
    }
    free(f);
}

void about_render(AuraCanvas *c, int x, int y, int w, int h,
                  int legal_page, Fact *facts)
{
    ui_window(c, x, y, w, h,
              legal_page ? "Legal & Acknowledgements" : "About This Aura",
              true);
    if (legal_page) {
        char line[200];
        const char *p = about_legal_text();
        int ly = y + 60;
        while (*p && ly < y + h - 30) {
            size_t n = 0;
            while (p[n] && p[n] != '\n' && n < sizeof(line) - 1)
                n++;
            memcpy(line, p, n);
            line[n] = '\0';
            draw_text(c->pix, c->w, c->h, x + 30, ly, line, 1,
                      ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                              : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY);
            ly += 16;
            p += n;
            if (*p == '\n')
                p++;
        }
        return;
    }
    draw_text(c->pix, c->w, c->h, x + 60, y + 70, "Aura OS", 3,
              ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                      : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY);
    draw_text(c->pix, c->w, c->h, x + 60, y + 110, "1.0 (Horizon)", 1,
              ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_SECONDARY
                      : (AuraColor)AURA_COLOR_LIGHT_TEXT_SECONDARY);
    if (facts) {
        int i, ly = y + 160;
        for (i = 0; i < 4; i++) {
            char row[256];
            snprintf(row, sizeof(row), "%s: %s", facts[i].key,
                     facts[i].value);
            draw_text(c->pix, c->w, c->h, x + 60, ly, row, 1,
                      ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                              : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY);
            ly += 26;
        }
    }
    draw_text(c->pix, c->w, c->h, x + 60, y + h - 60,
              "Legal & Acknowledgements", 1,
              ui_dark ? (AuraColor)AURA_COLOR_DARK_ACCENT
                      : (AuraColor)AURA_COLOR_LIGHT_ACCENT);
}
