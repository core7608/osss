/* Aura OS — aura-settings: unified settings app. GPL-3.0-or-later.
 *
 * One schema-driven surface for every system preference, in Aura's own
 * terminology — the raw NetworkManager/CUPS/etc. UIs are never shown.
 * Values persist to ~/.config/aura/settings.conf (hidden).
 */
#define _GNU_SOURCE
#include "settings.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tokens.h"

/* ------------------------------------------------------------------ */
/* registry                                                            */
/* ------------------------------------------------------------------ */

static SItem *item(const char *id, const char *label, SKind kind,
                   const char *value)
{
    SItem *it = calloc(1, sizeof(*it));
    it->id = strdup(id);
    it->label = strdup(label);
    it->kind = kind;
    it->value = strdup(value);
    return it;
}

static SSection *section(const char *id, const char *label, int n, ...)
{
    SSection *s = calloc(1, sizeof(*s));
    va_list ap;
    int i;
    s->id = strdup(id);
    s->label = strdup(label);
    s->n = n;
    s->items = calloc((size_t)n + 1, sizeof(*s->items));
    va_start(ap, n);
    for (i = 0; i < n; i++)
        s->items[i] = va_arg(ap, SItem *);
    va_end(ap);
    return s;
}

static const char *appearance_choices[] = { "Light", "Dark", "Auto", NULL };
static const char *power_choices[] = { "Performance", "Balanced",
                                       "Battery Saver", NULL };
static const char *wallpaper_choices[] = { "Horizon", "Dunes", "Bloom",
                                           "Slate", NULL };

SSection **settings_registry(int *count)
{
    SSection **secs = calloc(16, sizeof(*secs));
    int n = 0;
    SItem *it;

    it = item("appearance.mode", "Appearance", S_CHOICE, "Auto");
    it->choices = appearance_choices;
    secs[n++] = section("appearance", "Appearance", 2, it,
                        item("appearance.accent", "Accent color", S_CHOICE,
                             "Aura Blue"));

    it = item("wallpaper.name", "Wallpaper", S_CHOICE, "Horizon");
    it->choices = wallpaper_choices;
    secs[n++] = section("wallpaper", "Wallpaper", 1, it);

    secs[n++] = section("dock", "Dock", 2,
                        item("dock.magnify", "Magnification", S_TOGGLE, "1"),
                        item("dock.size", "Size", S_SLIDER, "48"));

    secs[n++] = section("network", "Network", 2,
                        item("network.wifi", "Wi-Fi", S_TOGGLE, "1"),
                        item("network.profile", "Location", S_CHOICE,
                             "Automatic"));

    secs[n++] = section("bluetooth", "Bluetooth", 1,
                        item("bluetooth.on", "Bluetooth", S_TOGGLE, "0"));

    secs[n++] = section("printers", "Printers", 1,
                        item("printers.default", "Default printer",
                             S_CHOICE, "None"));

    secs[n++] = section("sound", "Sound", 2,
                        item("sound.volume", "Output volume", S_SLIDER, "70"),
                        item("sound.alert", "Alert sound", S_TOGGLE, "1"));

    secs[n++] = section("notifications", "Notifications", 2,
                        item("notify.on", "Notifications", S_TOGGLE, "1"),
                        item("notify.preview", "Show previews", S_TOGGLE,
                             "1"));

    it = item("power.profile", "Power mode", S_CHOICE, "Balanced");
    it->choices = power_choices;
    secs[n++] = section("power", "Battery", 2, it,
                        item("power.percent", "Show percentage", S_TOGGLE,
                             "1"));

    secs[n++] = section("users", "Users & Groups", 1,
                        item("users.auto", "Automatic login", S_TOGGLE, "0"));

    secs[n++] = section("privacy", "Privacy & Security", 3,
                        item("privacy.guard", "App Guard", S_TOGGLE, "1"),
                        item("privacy.shield", "Core Shield", S_TOGGLE, "1"),
                        item("privacy.firewall", "Firewall", S_TOGGLE, "1"));

    secs[n++] = section("vault", "Aura Vault", 2,
                        item("vault.hourly", "Hourly snapshots", S_TOGGLE,
                             "1"),
                        item("vault.daily", "Daily snapshots", S_TOGGLE, "1"));

    secs[n++] = section("updates", "Software Update", 2,
                        item("updates.auto", "Automatic checks", S_TOGGLE,
                             "1"),
                        item("updates.beta", "Preview channel", S_TOGGLE,
                             "0"));

    secs[n++] = section("developer", "Developer Mode", 1,
                        item("developer.mode", "Developer Mode", S_TOGGLE,
                             "0"));

    secs[n++] = section("about", "About This Aura", 1,
                        item("about.entry", "About This Aura", S_TOGGLE, "0"));

    *count = n;
    return secs;
}

/* ------------------------------------------------------------------ */
/* lookup / set                                                        */
/* ------------------------------------------------------------------ */

const char *settings_get(SSection **secs, const char *id)
{
    int i, j;
    for (i = 0; secs[i]; i++)
        for (j = 0; j < secs[i]->n; j++)
            if (!strcmp(secs[i]->items[j]->id, id))
                return secs[i]->items[j]->value;
    return NULL;
}

int settings_set(SSection **secs, const char *id, const char *value)
{
    int i, j;
    for (i = 0; secs[i]; i++)
        for (j = 0; j < secs[i]->n; j++)
            if (!strcmp(secs[i]->items[j]->id, id)) {
                free(secs[i]->items[j]->value);
                secs[i]->items[j]->value = strdup(value);
                return 0;
            }
    return -1;
}

/* ------------------------------------------------------------------ */
/* persistence                                                         */
/* ------------------------------------------------------------------ */

const char *settings_config_path(void)
{
    static char buf[512];
    const char *h = getenv("HOME");
    if (!h || !*h)
        h = "/home/user";
    snprintf(buf, sizeof(buf), "%s/.config/aura/settings.conf", h);
    return buf;
}

int settings_save(SSection **secs, const char *path)
{
    FILE *f = fopen(path, "w");
    int i, j;
    if (!f)
        return -1;
    for (i = 0; secs[i]; i++)
        for (j = 0; j < secs[i]->n; j++)
            fprintf(f, "%s = %s\n", secs[i]->items[j]->id,
                    secs[i]->items[j]->value);
    fclose(f);
    return 0;
}

int settings_load(SSection **secs, const char *path)
{
    FILE *f = fopen(path, "r");
    char line[256];
    if (!f)
        return -1;
    while (fgets(line, sizeof(line), f)) {
        char key[64], val[128];
        if (sscanf(line, " %63[^=]= %127[^\n]", key, val) == 2) {
            char *k = key + strlen(key);
            while (k > key && (k[-1] == ' ' || k[-1] == '\t'))
                k--;
            *k = '\0';
            settings_set(secs, key, val);
        }
    }
    fclose(f);
    return 0;
}

/* ------------------------------------------------------------------ */
/* developer mode                                                      */
/* ------------------------------------------------------------------ */

int settings_developer_mode(SSection **secs)
{
    const char *v = settings_get(secs, "developer.mode");
    return v && (!strcmp(v, "1") || !strcmp(v, "yes") || !strcmp(v, "true"));
}

int settings_developer_unlock(SSection **secs)
{
    return settings_set(secs, "developer.mode", "1");
}

/* ------------------------------------------------------------------ */
/* render                                                              */
/* ------------------------------------------------------------------ */

static const char *section_titles(SSection **secs, int n, const char ***out)
{
    static const char *titles[32];
    int i;
    for (i = 0; i < n && i < 31; i++)
        titles[i] = secs[i]->label;
    titles[i] = NULL;
    *out = titles;
    return NULL;
}

void settings_render(AuraCanvas *c, int x, int y, int w, int h,
                     SSection **secs, int section_sel)
{
    const char **titles = NULL;
    SSection *sec;
    int i, nsecs = 0, row = 0;

    while (secs[nsecs])
        nsecs++;
    section_titles(secs, nsecs, &titles);

    ui_window(c, x, y, w, h, "Settings", true);
    ui_sidebar(c, x + 10, y + AURA_WINDOW_TITLEBAR_HEIGHT + 6, 150,
               h - AURA_WINDOW_TITLEBAR_HEIGHT - 16, titles, nsecs,
               section_sel);
    if (section_sel >= nsecs)
        section_sel = 0;
    sec = secs[section_sel];

    for (i = 0; i < sec->n; i++) {
        SItem *it = sec->items[i];
        int iy = y + AURA_WINDOW_TITLEBAR_HEIGHT + 12 + i * 36;
        int px = x + 176;

        draw_text(c->pix, c->w, c->h, px, iy + 4, it->label, 1,
                  ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                          : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY);
        switch (it->kind) {
        case S_TOGGLE:
            ui_toggle(c, x + w - 70, iy, !strcmp(it->value, "1"));
            break;
        case S_CHOICE: {
            int cw = 0, ci;
            for (ci = 0; it->choices && it->choices[ci]; ci++)
                cw += text_width(it->choices[ci], 1) + 24;
            draw_rounded_rect(c->pix, c->w, c->h, x + w - 16 - cw, iy, cw,
                              24, 12,
                              ui_dark ? (AuraColor)AURA_COLOR_DARK_CONTROL
                                      : (AuraColor)AURA_COLOR_LIGHT_CONTROL);
            {
                int cx = x + w - 16 - cw + 12;
                for (ci = 0; it->choices && it->choices[ci]; ci++) {
                    int tw = text_width(it->choices[ci], 1);
                    if (!strcmp(it->choices[ci], it->value))
                        draw_rounded_rect(c->pix, c->w, c->h, cx - 6, iy + 2,
                                          tw + 12, 20, 10,
                                          ui_dark
                                              ? (AuraColor)AURA_COLOR_DARK_ACCENT
                                              : (AuraColor)AURA_COLOR_LIGHT_ACCENT);
                    draw_text(c->pix, c->w, c->h, cx, iy + 8,
                              it->choices[ci], 1,
                              !strcmp(it->choices[ci], it->value)
                                  ? (AuraColor)AURA_COLOR_LIGHT_TEXT_ON_ACCENT
                                  : (ui_dark
                                         ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                                         : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY));
                    cx += tw + 24;
                }
            }
            break;
        }
        case S_SLIDER: {
            int v = atoi(it->value);
            ui_progress(c, x + w - 190, iy + 10, 120,
                        (v - it->min) * 100 / (it->max - it->min));
            break;
        }
        }
        (void)row;
    }
}
