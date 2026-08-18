/* Aura OS — aura-update: Software Update. GPL-3.0-or-later.
 *
 * The real package manager is never visible: this panel wraps the update
 * pipeline (check → download → A/B slot switch → "Restart to finish
 * updating"). The word "opkg" never appears in the product.
 */
#define _GNU_SOURCE
#include "update.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tokens.h"

static int kv(const char *text, const char *key, char *out, size_t outsz)
{
    char needle[64];
    const char *p;
    snprintf(needle, sizeof(needle), "%s = \"", key);
    p = strstr(text, needle);
    if (!p)
        return -1;
    p += strlen(needle);
    {
        const char *end = strchr(p, '"');
        size_t n;
        if (!end)
            return -1;
        n = (size_t)(end - p);
        if (n >= outsz)
            n = outsz - 1;
        memcpy(out, p, n);
        out[n] = '\0';
    }
    return 0;
}

int upd_manifest_load(const char *path, UpdManifest *m)
{
    FILE *f = fopen(path, "r");
    char buf[512] = "", line[256];
    if (!f)
        return -1;
    while (fgets(line, sizeof(line), f)) {
        if (strlen(buf) + strlen(line) < sizeof(buf) - 1)
            strcat(buf, line);
    }
    fclose(f);
    kv(buf, "version", m->version, sizeof(m->version));
    kv(buf, "url", m->url, sizeof(m->url));
    kv(buf, "sha256", m->sha256, sizeof(m->sha256));
    if (!*m->version)
        return -1;
    return 0;
}

char upd_slot_read(const char *path)
{
    FILE *f = fopen(path, "r");
    int c;
    if (!f)
        return 'A';
    c = fgetc(f);
    fclose(f);
    return (c == 'B') ? 'B' : 'A';
}

char upd_slot_next(char current)
{
    return current == 'A' ? 'B' : 'A';
}

int upd_slot_write(const char *path, char slot)
{
    FILE *f = fopen(path, "w");
    if (!f)
        return -1;
    fputc(slot, f);
    fclose(f);
    return 0;
}

void update_render(AuraCanvas *c, int x, int y, int w, int h,
                   UpdStage stage, const char *version, int pct)
{
    static const char *titles[] = {
        "Software Update",
        "Checking for updates",
        "An update is available",
        "Downloading",
        "Ready to install",
    };
    const char *title = titles[stage];
    char line1[128] = "";
    char line2[128] = "";

    ui_window(c, x, y, w, h, "Software Update", true);
    switch (stage) {
    case U_IDLE:
        snprintf(line1, sizeof(line1), "Aura OS 1.0 (Horizon) is up to date");
        snprintf(line2, sizeof(line2), "Updates are checked automatically");
        break;
    case U_AVAILABLE:
        snprintf(line1, sizeof(line1), "Aura OS %s is available", version);
        snprintf(line2, sizeof(line2), "It keeps your files and settings");
        ui_button(c, x + w - 140, y + h - 60, 110, 30, "Update Now", true);
        break;
    case U_DOWNLOADING:
        snprintf(line1, sizeof(line1), "Downloading Aura OS %s", version);
        ui_progress(c, x + 30, y + 130, w - 60, pct);
        break;
    case U_READY:
        snprintf(line1, sizeof(line1), "Aura OS %s is ready", version);
        snprintf(line2, sizeof(line2), "Restart to finish updating");
        ui_button(c, x + w - 190, y + h - 60, 160, 30, "Restart Now", true);
        break;
    default:
        break;
    }
    if (*line1)
        draw_text(c->pix, c->w, c->h, x + 30, y + 80, line1, 2,
                  ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                          : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY);
    if (*line2)
        draw_text(c->pix, c->w, c->h, x + 30, y + 112, line2, 1,
                  ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_SECONDARY
                          : (AuraColor)AURA_COLOR_LIGHT_TEXT_SECONDARY);
    if (stage == U_CHECKING)
        draw_text(c->pix, c->w, c->h, x + 30, y + 80,
                  "Checking for updates", 2,
                  ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                          : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY);
    (void)title;
}
