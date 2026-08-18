/* Aura OS — aura-gallery: renders the compositor's screens to PPM.
 * GPL-3.0-or-later.
 *
 * Every frame here is drawn with the exact same render paths the
 * compositor uses (ui.c): same draw calls, same design tokens, same
 * layout math. Only the output target differs (PPM files instead of
 * scene nodes). Client content areas are placeholders — real apps draw
 * those themselves.
 *
 *   aura-gallery <outdir>
 *     compositor-1-login.ppm       login screen (the compositor IS it)
 *     compositor-2-desktop.ppm     bar + Dock + windows + traffic lights
 *     compositor-3-search.ppm      Aura Search overlay (Cmd+Space)
 *     compositor-4-overview.ppm    Mission-Control-style grid
 *     compositor-5-dark.ppm        automatic dark appearance
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "draw.h"
#include "effects.h"
#include "wm.h"
#include "tokens.h"

#define OUT_W 1280
#define OUT_H 800

static void save_ppm(const char *path, AuraColor *pix, int w, int h)
{
    FILE *f = fopen(path, "wb");
    int i;
    if (!f) {
        perror(path);
        exit(1);
    }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (i = 0; i < w * h; i++) {
        fputc(pix[i].r, f);
        fputc(pix[i].g, f);
        fputc(pix[i].b, f);
    }
    fclose(f);
}

/* --- token accessors (mirror ui.c) ------------------------------------ */

#define TOK(dark, name) ((dark) ? (AuraColor)AURA_COLOR_DARK_##name \
                                 : (AuraColor)AURA_COLOR_LIGHT_##name)

/* --- bar (ui.c: render_bar) -------------------------------------------- */

static void bar(AuraColor *pix, int w, const char *app, int dark)
{
    AuraColor bg = TOK(dark, SURFACE_TRANSLUCENT);
    AuraColor sep = TOK(dark, SEPARATOR);
    AuraColor txt = TOK(dark, TEXT_PRIMARY);
    AuraColor txt2 = TOK(dark, TEXT_SECONDARY);
    int h = AURA_BAR_HEIGHT;
    char clock[16];
    time_t now = time(NULL);
    struct tm tm;
    int sx;

    draw_rounded_rect(pix, w, OUT_H, 0, 0, w, h, 0, bg);
    draw_rounded_rect(pix, w, OUT_H, 0, h - 1, w, 1, 0, sep);

    if (app && *app)
        draw_text(pix, w, OUT_H, 12, (h - 7) / 2, app, 1, txt);

    /* status icons: battery ring + signal bars (as ui.c draws them) */
    sx = w - 12 - 58 - 8 - 34;
    draw_ring(pix, w, OUT_H, sx + 6, h / 2, 5, 2, txt2);
    draw_rounded_rect(pix, w, OUT_H, sx + 13, h / 2 - 2, 2, 4, 1, txt2);
    draw_rounded_rect(pix, w, OUT_H, sx + 17, h / 2 - 4, 2, 8, 1, txt2);
    draw_rounded_rect(pix, w, OUT_H, sx + 21, h / 2 - 6, 2, 12, 1, txt);

    localtime_r(&now, &tm);
    snprintf(clock, sizeof(clock), "%02d:%02d", tm.tm_hour, tm.tm_min);
    draw_text(pix, w, OUT_H, w - 12 - text_width(clock, 2), (h - 14) / 2,
              clock, 2, txt);
}

/* --- dock (ui.c: render_dock) ------------------------------------------ */

typedef struct { const char *name; int focused; int minimized; } DockItem;

static void dock(AuraColor *pix, int w, const DockItem *items, int n,
                 double pointer_x, int dark)
{
    AuraColor tile_c = TOK(dark, DOCK_ICON);
    AuraColor ind_on = TOK(dark, ACCENT);
    AuraColor ind_off = TOK(dark, TEXT_SECONDARY);
    AuraColor txt = TOK(dark, TEXT_ON_ACCENT);
    float centers[16], scales[16];
    float width, dock_x, dock_y;
    int H = (int)(AURA_DOCK_ICON_SIZE * AURA_DOCK_MAGNIFICATION) + 24;
    int i;

    width = aura_dock_layout((float)pointer_x, AURA_DOCK_ICON_SIZE,
                             AURA_DOCK_MAGNIFICATION,
                             AURA_DOCK_NEIGHBOR_RANGE, 1.15f, AURA_DOCK_GAP,
                             (size_t)n, centers, scales);
    dock_x = (w - width) / 2.0f;
    if (dock_x < 4)
        dock_x = 4;
    dock_y = OUT_H - H - AURA_DOCK_BOTTOM_MARGIN;

    for (i = 0; i < n; i++) {
        float size = AURA_DOCK_ICON_SIZE * scales[i];
        float cx = dock_x + centers[i], cy = dock_y + H / 2.0f;
        float x0 = cx - size / 2.0f, y0 = cy - size / 2.0f;
        AuraColor c = tile_c;
        char letter[2] = { items[i].name[0], '\0' };

        if (items[i].minimized)
            c.a = (uint8_t)(c.a * 0.55f);
        draw_rounded_rect(pix, w, OUT_H, (int)x0, (int)y0, (int)size,
                          (int)size, AURA_DOCK_TILE_RADIUS, c);
        if (size >= 24) {
            int scale = size >= 64 ? 3 : 2;
            draw_text(pix, w, OUT_H, (int)(cx - 5 * scale / 2.0f),
                      (int)(cy - 7 * scale / 2.0f), letter, scale, txt);
        }
        draw_rounded_rect(pix, w, OUT_H,
                          (int)(cx - AURA_DOCK_INDICATOR_SIZE / 2.0f),
                          (int)(dock_y + H - 12), AURA_DOCK_INDICATOR_SIZE,
                          AURA_DOCK_INDICATOR_SIZE,
                          AURA_DOCK_INDICATOR_SIZE / 2,
                          items[i].focused ? ind_on : ind_off);
    }
}

/* --- window chrome (ui.c: render_shadow + render_deco) ------------------ */

static void shadow(AuraColor *pix, int wx, int wy, int ww, int wh, int dark)
{
    AuraColor c = TOK(dark, SHADOW);
    float alpha = AURA_WINDOW_SHADOW_ALPHA;
    int m = AURA_WINDOW_SHADOW_RADIUS / 2;
    int layer;

    for (layer = 0; layer < 3; layer++) {
        int inset = m - 2 + layer * 4;
        AuraColor lc = c;
        lc.a = (uint8_t)(lc.a * alpha / (layer + 1));
        draw_rounded_rect(pix, OUT_W, OUT_H,
                          wx - m + inset + 2,
                          wy - m + inset + 2 - AURA_WINDOW_SHADOW_OFFSET_Y / 2,
                          ww + 2 * m - 2 * (inset + 2),
                          wh + 2 * m - 2 * (inset + 2),
                          AURA_WINDOW_CORNER_RADIUS + layer * 2, lc);
    }
}

static void titlebar(AuraColor *pix, int wx, int wy, int ww,
                     const char *title, int focused, int dark)
{
    AuraColor bg = focused ? TOK(dark, SURFACE) : TOK(dark, CONTROL);
    AuraColor txt = TOK(dark, TEXT_PRIMARY);
    AuraColor red = TOK(dark, RED);
    AuraColor yellow = TOK(dark, YELLOW);
    AuraColor green = TOK(dark, GREEN);
    int hh = AURA_WINDOW_TITLEBAR_HEIGHT;
    int i;

    draw_rounded_rect(pix, OUT_W, OUT_H, wx, wy, ww, hh, 0, bg);
    for (i = 0; i < 3; i++) {
        int cx = wx + AURA_WINDOW_TRAFFIC_MARGIN_LEFT +
                 AURA_WINDOW_TRAFFIC_DIAMETER / 2 +
                 i * (AURA_WINDOW_TRAFFIC_DIAMETER + AURA_WINDOW_TRAFFIC_GAP);
        int cy = wy + hh / 2;
        AuraColor c = i == 0 ? red : i == 1 ? yellow : green;
        draw_circle(pix, OUT_W, OUT_H, cx, cy,
                    AURA_WINDOW_TRAFFIC_DIAMETER / 2, c);
    }
    if (title && *title) {
        int tx = wx + AURA_WINDOW_TRAFFIC_MARGIN_LEFT +
                 3 * (AURA_WINDOW_TRAFFIC_DIAMETER + AURA_WINDOW_TRAFFIC_GAP);
        draw_text(pix, OUT_W, OUT_H, tx, wy + (hh - 7) / 2, title, 1, txt);
    }
}

static void client_placeholder(AuraColor *pix, int wx, int wy, int ww,
                               int wh, const char *lines[3], int dark)
{
    AuraColor surface = TOK(dark, SURFACE);
    AuraColor txt = TOK(dark, TEXT_PRIMARY);
    AuraColor txt2 = TOK(dark, TEXT_SECONDARY);
    int i;

    draw_rounded_rect(pix, OUT_W, OUT_H, wx, wy, ww, wh, 0, surface);
    if (lines)
        for (i = 0; i < 3; i++)
            draw_text(pix, OUT_W, OUT_H, wx + 16, wy + 10 + i * 18,
                      lines[i], 1, i == 0 ? txt : txt2);
}

static void window(AuraColor *pix, int wx, int wy, int ww, int wh,
                   const char *title, int focused, int dark,
                   const char *lines[3])
{
    shadow(pix, wx, wy, ww, wh, dark);
    client_placeholder(pix, wx, wy + AURA_WINDOW_TITLEBAR_HEIGHT, ww,
                       wh - AURA_WINDOW_TITLEBAR_HEIGHT, lines, dark);
    titlebar(pix, wx, wy, ww, title, focused, dark);
}

/* --- login screen (ui.c: render_login) ---------------------------------- */

static void login(AuraColor *pix, int w, int h, int dark)
{
    AuraColor dim = AURA_RGBA(20, 20, 24, 130);
    AuraColor bg = TOK(dark, SURFACE);
    AuraColor txt = TOK(dark, TEXT_PRIMARY);
    AuraColor txt2 = TOK(dark, TEXT_SECONDARY);
    AuraColor ctl = TOK(dark, CONTROL);
    int pw = 340, ph = 250;
    int px = (w - pw) / 2, py = (h - ph) / 2;
    int i;

    draw_clear(pix, w, h, TOK(dark, BACKGROUND));
    {
        int j;
        for (j = 0; j < w * h; j++)
            aura_blend(&pix[j], dim);
    }
    draw_rounded_rect(pix, w, h, px, py, pw, ph, 16, bg);
    draw_text(pix, w, h, px + (pw - text_width("Aura OS", 3)) / 2, py + 24,
              "Aura OS", 3, txt);
    draw_ring(pix, w, h, px + pw / 2, py + 96, 26, 3, txt);
    draw_text(pix, w, h, px + (pw - text_width("aura", 1)) / 2, py + 128,
              "aura", 1, txt2);
    draw_rounded_rect(pix, w, h, px + 56, py + 152, pw - 112, 32, 7, ctl);
    for (i = 0; i < 6; i++)
        draw_circle(pix, w, h, px + 68 + i * 14, py + 168, 3, txt);
    draw_text(pix, w, h,
              px + (pw - text_width("Enter to continue", 1)) / 2, py + 205,
              "Enter to continue", 1, txt2);
}

/* --- search overlay (ui.c: render_overlay) ------------------------------ */

static void overlay(AuraColor *pix, int w, const char *query, int dark)
{
    AuraColor bg = TOK(dark, OVERLAY);
    AuraColor txt = TOK(dark, TEXT_PRIMARY);
    AuraColor txt2 = TOK(dark, TEXT_SECONDARY);
    int pw = 560, ph = 64;
    int px = (w - pw) / 2, py = 96;

    draw_rounded_rect(pix, w, OUT_H, px, py, pw, ph, 16, bg);
    draw_ring(pix, w, OUT_H, px + 26, py + ph / 2, 9, 2, txt);
    draw_rounded_rect(pix, w, OUT_H, px + 36, py + ph / 2 + 6, 10, 2, 1, txt);
    if (query && *query)
        draw_text(pix, w, OUT_H, px + 56, py + (ph - 14) / 2, query, 2, txt);
    else
        draw_text(pix, w, OUT_H, px + 56, py + (ph - 14) / 2, "Search", 2,
                  txt2);
}

/* --- entry -------------------------------------------------------------- */

static void screen_desktop(const char *out, int dark)
{
    AuraColor *pix = malloc((size_t)OUT_W * OUT_H * sizeof(AuraColor));
    const char *lines1[3] = { "resume.txt", "Aura OS 1.0 (Horizon)",
                              "Windows application via the compat layer" };
    const char *lines2[3] = { "Documents", "presentation.pdf",
                              "budget.xlsx" };
    DockItem items[5] = {
        { "Files", 0, 0 }, { "Settings", 0, 0 }, { "App Bridge", 1, 0 },
        { "Activity", 0, 0 }, { "App Center", 0, 0 },
    };

    if (!pix)
        exit(1);
    draw_clear(pix, OUT_W, OUT_H, TOK(dark, BACKGROUND));
    bar(pix, OUT_W, "Notepad++", dark);
    window(pix, 80, 120, 520, 360, "Files — Documents", 0, dark, lines2);
    window(pix, 420, 160, 640, 420, "Notepad++ — resume.txt", 1, dark,
           lines1);
    /* pointer sits on the App Bridge tile -> dock magnification */
    {
        float c[16], s[16];
        aura_dock_layout(48.0f * 3 + 8.0f * 2.5f, AURA_DOCK_ICON_SIZE,
                         AURA_DOCK_MAGNIFICATION, AURA_DOCK_NEIGHBOR_RANGE,
                         1.15f, AURA_DOCK_GAP, 5, c, s);
        dock(pix, OUT_W, items, 5,
             c[2] - AURA_DOCK_ICON_SIZE * s[2] / 2.0f +
                 AURA_DOCK_ICON_SIZE * s[2] / 2.0f,
             dark);
    }
    save_ppm(out, pix, OUT_W, OUT_H);
    free(pix);
}

static void screen_search(const char *out, int dark)
{
    AuraColor *pix = malloc((size_t)OUT_W * OUT_H * sizeof(AuraColor));
    if (!pix)
        exit(1);
    draw_clear(pix, OUT_W, OUT_H, TOK(dark, BACKGROUND));
    bar(pix, OUT_W, "Files", dark);
    overlay(pix, OUT_W, "2+2*2", dark);
    save_ppm(out, pix, OUT_W, OUT_H);
    free(pix);
}

static void screen_overview(const char *out, int dark)
{
    AuraColor *pix = malloc((size_t)OUT_W * OUT_H * sizeof(AuraColor));
    AuraWm *wm = wm_create(1);
    int rects[8][4];
    size_t n, i;
    const char *titles[4] = { "Notepad++", "Files", "Activity",
                              "App Center" };

    if (!pix)
        exit(1);
    draw_clear(pix, OUT_W, OUT_H, TOK(dark, BACKGROUND));
    bar(pix, OUT_W, "Aura OS", dark);

    for (i = 0; i < 4; i++) {
        AuraWindow *w = wm_add(wm);
        w->mapped = true;
    }
    n = wm_overview_layout(wm, OUT_W, OUT_H - AURA_BAR_HEIGHT, rects, 8);
    for (i = 0; i < n && i < 4; i++) {
        int x = rects[i][0];
        int y = rects[i][1] + AURA_BAR_HEIGHT;
        int w = rects[i][2];
        int h = rects[i][3];
        shadow(pix, x, y, w, h, dark);
        client_placeholder(pix, x, y + AURA_WINDOW_TITLEBAR_HEIGHT, w,
                           h - AURA_WINDOW_TITLEBAR_HEIGHT, NULL, dark);
        titlebar(pix, x, y, w, titles[i], 0, dark);
    }
    wm_destroy(wm);
    save_ppm(out, pix, OUT_W, OUT_H);
    free(pix);
}

int main(int argc, char **argv)
{
    char path[512];
    const char *dir = argc >= 2 ? argv[1] : ".";

    snprintf(path, sizeof(path), "%s/compositor-1-login.ppm", dir);
    {
        AuraColor *pix = malloc((size_t)OUT_W * OUT_H * sizeof(AuraColor));
        if (!pix)
            return 1;
        login(pix, OUT_W, OUT_H, 0);
        save_ppm(path, pix, OUT_W, OUT_H);
        free(pix);
        printf("%s\n", path);
    }
    snprintf(path, sizeof(path), "%s/compositor-2-desktop.ppm", dir);
    screen_desktop(path, 0);
    printf("%s\n", path);
    snprintf(path, sizeof(path), "%s/compositor-3-search.ppm", dir);
    screen_search(path, 0);
    printf("%s\n", path);
    snprintf(path, sizeof(path), "%s/compositor-4-overview.ppm", dir);
    screen_overview(path, 0);
    printf("%s\n", path);
    snprintf(path, sizeof(path), "%s/compositor-5-dark.ppm", dir);
    screen_desktop(path, 1);
    printf("%s\n", path);
    return 0;
}
