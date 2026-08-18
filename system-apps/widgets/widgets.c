/* Aura OS — aura-widgets: desktop widgets. GPL-3.0-or-later. */
#define _GNU_SOURCE
#include "widgets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tokens.h"

/* Zeller's congruence (Gregorian). */
int cal_weekday(int y, int m, int d)
{
    if (m < 3) {
        m += 12;
        y -= 1;
    }
    {
        int k = y % 100;
        int j = y / 100;
        int h = (d + 13 * (m + 1) / 5 + k + k / 4 + j / 4 + 5 * j) % 7;
        return (h + 6) % 7; /* 0 = Sunday */
    }
}

int cal_days_in_month(int y, int m)
{
    static const int days[12] = { 31, 28, 31, 30, 31, 30,
                                  31, 31, 30, 31, 30, 31 };
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0))
        return 29;
    return days[(m - 1 + 12) % 12];
}

/* ------------------------------------------------------------------ */

int notes_add(char ***list, int *n, const char *text)
{
    char **l = realloc(*list, ((size_t)*n + 2) * sizeof(*l));
    if (!l)
        return -1;
    l[*n] = strdup(text);
    l[*n + 1] = NULL;
    *list = l;
    (*n)++;
    return 0;
}

int notes_save(char **list, int n, const char *path)
{
    FILE *f = fopen(path, "w");
    int i;
    if (!f)
        return -1;
    for (i = 0; i < n; i++)
        fprintf(f, "%s\n", list[i]);
    fclose(f);
    return 0;
}

int notes_load(char ***list, int *n, const char *path)
{
    FILE *f = fopen(path, "r");
    char line[256];
    if (!f)
        return -1;
    *list = NULL;
    *n = 0;
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = '\0';
        if (*line)
            notes_add(list, n, line);
    }
    fclose(f);
    return 0;
}

const char *notes_path(void)
{
    static char buf[512];
    const char *h = getenv("HOME");
    if (!h || !*h)
        h = "/home/user";
    snprintf(buf, sizeof(buf), "%s/.config/aura/widgets/notes", h);
    return buf;
}

/* ------------------------------------------------------------------ */

void widgets_render(AuraCanvas *c, int x, int y, int w, int h,
                    int year, int month, int today, char **notes, int nnotes)
{
    int first = cal_weekday(year, month, 1);
    int dim = cal_days_in_month(year, month);
    int i;
    char title[64];

    ui_window(c, x, y, w, h, "Widgets", true);

    /* calendar card */
    snprintf(title, sizeof(title), "%04d-%02d", year, month);
    draw_text(c->pix, c->w, c->h, x + 20, y + AURA_WINDOW_TITLEBAR_HEIGHT + 12,
              title, 1,
              ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                      : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY);
    for (i = 1; i <= dim; i++) {
        int row = (first + i - 1) / 7;
        int col = (first + i - 1) % 7;
        int cx = x + 20 + col * 24;
        int cy = y + AURA_WINDOW_TITLEBAR_HEIGHT + 36 + row * 22;
        char day[4];
        snprintf(day, sizeof(day), "%d", i);
        if (i == today) {
            draw_circle(c->pix, c->w, c->h, cx + 6, cy + 6, 8,
                        ui_dark ? (AuraColor)AURA_COLOR_DARK_ACCENT
                                : (AuraColor)AURA_COLOR_LIGHT_ACCENT);
            draw_text(c->pix, c->w, c->h, cx + 2, cy + 2, day, 1,
                      (AuraColor)AURA_COLOR_LIGHT_TEXT_ON_ACCENT);
        } else {
            draw_text(c->pix, c->w, c->h, cx + 2, cy + 2, day, 1,
                      ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                              : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY);
        }
    }

    /* notes card */
    draw_rounded_rect(c->pix, c->w, c->h, x + 20, y + h - 170, w - 40, 140,
                      12,
                      ui_dark ? (AuraColor)AURA_COLOR_DARK_SURFACE
                              : (AuraColor)AURA_COLOR_LIGHT_SURFACE);
    draw_text(c->pix, c->w, c->h, x + 34, y + h - 152, "Notes", 1,
              ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                      : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY);
    for (i = 0; i < nnotes && i < 5; i++)
        draw_text(c->pix, c->w, c->h, x + 34, y + h - 128 + i * 16,
                  notes[i], 1,
                  ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_SECONDARY
                          : (AuraColor)AURA_COLOR_LIGHT_TEXT_SECONDARY);
}
