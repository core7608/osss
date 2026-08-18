/* Aura OS — aura-ui: shared visual toolkit implementation. GPL-3.0-or-later. */
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tokens.h"

bool ui_dark = false;

static AuraColor T_surface(void)
{
    return ui_dark ? (AuraColor)AURA_COLOR_DARK_SURFACE
                   : (AuraColor)AURA_COLOR_LIGHT_SURFACE;
}
static AuraColor T_translucent(void)
{
    return ui_dark ? (AuraColor)AURA_COLOR_DARK_SIDEBAR_TRANSLUCENT
                   : (AuraColor)AURA_COLOR_LIGHT_SIDEBAR_TRANSLUCENT;
}
static AuraColor T_text(void)
{
    return ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                   : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY;
}
static AuraColor T_text2(void)
{
    return ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_SECONDARY
                   : (AuraColor)AURA_COLOR_LIGHT_TEXT_SECONDARY;
}
static AuraColor T_control(void)
{
    return ui_dark ? (AuraColor)AURA_COLOR_DARK_CONTROL
                   : (AuraColor)AURA_COLOR_LIGHT_CONTROL;
}
static AuraColor T_control_active(void)
{
    return ui_dark ? (AuraColor)AURA_COLOR_DARK_CONTROL_ACTIVE
                   : (AuraColor)AURA_COLOR_LIGHT_CONTROL_ACTIVE;
}
static AuraColor T_accent(void)
{
    return ui_dark ? (AuraColor)AURA_COLOR_DARK_ACCENT
                   : (AuraColor)AURA_COLOR_LIGHT_ACCENT;
}
static AuraColor T_red(void)
{
    return ui_dark ? (AuraColor)AURA_COLOR_DARK_RED
                   : (AuraColor)AURA_COLOR_LIGHT_RED;
}
static AuraColor T_yellow(void)
{
    return ui_dark ? (AuraColor)AURA_COLOR_DARK_YELLOW
                   : (AuraColor)AURA_COLOR_LIGHT_YELLOW;
}
static AuraColor T_green(void)
{
    return ui_dark ? (AuraColor)AURA_COLOR_DARK_GREEN
                   : (AuraColor)AURA_COLOR_LIGHT_GREEN;
}
static AuraColor T_sep(void)
{
    return ui_dark ? (AuraColor)AURA_COLOR_DARK_SEPARATOR
                   : (AuraColor)AURA_COLOR_LIGHT_SEPARATOR;
}
static AuraColor T_on_accent(void)
{
    return ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_ON_ACCENT
                   : (AuraColor)AURA_COLOR_LIGHT_TEXT_ON_ACCENT;
}

static AuraColor lerp(AuraColor a, AuraColor b, float t)
{
    AuraColor c;
    c.r = (uint8_t)(a.r + (b.r - a.r) * t);
    c.g = (uint8_t)(a.g + (b.g - a.g) * t);
    c.b = (uint8_t)(a.b + (b.b - a.b) * t);
    c.a = 255;
    return c;
}

void ui_wallpaper(AuraCanvas *c)
{
    AuraColor top = ui_dark ? (AuraColor)AURA_COLOR_DARK_BACKGROUND
                            : (AuraColor)AURA_COLOR_LIGHT_BACKGROUND;
    AuraColor bottom = ui_dark ? (AuraColor){ 0x28, 0x28, 0x2E, 255 }
                               : (AuraColor){ 0xD8, 0xD8, 0xE0, 255 };
    int y;
    for (y = 0; y < c->h; y++) {
        AuraColor col = lerp(top, bottom, (float)y / (float)c->h);
        int x;
        for (x = 0; x < c->w; x++)
            c->pix[y * c->w + x] = col;
    }
}

void ui_menu(AuraCanvas *c, int x, int y, const char **items, int n,
             int selected)
{
    int i, w = 220;
    for (i = 0; i < n; i++) {
        int tw = text_width(items[i], 1);
        if (tw + 40 > w)
            w = tw + 40;
    }
    draw_rounded_rect(c->pix, c->w, c->h, x, y, w, n * 26 + 12, 10,
                      T_translucent());
    for (i = 0; i < n; i++) {
        int iy = y + 6 + i * 26;
        if (i == selected)
            draw_rounded_rect(c->pix, c->w, c->h, x + 6, iy, w - 12, 24, 7,
                              T_accent());
        draw_text(c->pix, c->w, c->h, x + 16, iy + 8, items[i], 1,
                  i == selected ? T_on_accent() : T_text());
    }
}

AuraCanvas *ui_canvas(int w, int h, AuraColor bg)
{
    AuraCanvas *c = calloc(1, sizeof(*c));
    if (!c)
        return NULL;
    c->w = w;
    c->h = h;
    c->pix = malloc((size_t)w * h * sizeof(AuraColor));
    if (!c->pix) {
        free(c);
        return NULL;
    }
    draw_clear(c->pix, w, h, bg);
    return c;
}

void ui_canvas_free(AuraCanvas *c)
{
    if (!c)
        return;
    free(c->pix);
    free(c);
}

bool ui_save_ppm(const AuraCanvas *c, const char *path)
{
    FILE *f = fopen(path, "wb");
    int i;
    if (!f)
        return false;
    fprintf(f, "P6\n%d %d\n255\n", c->w, c->h);
    for (i = 0; i < c->w * c->h; i++) {
        fputc(c->pix[i].r, f);
        fputc(c->pix[i].g, f);
        fputc(c->pix[i].b, f);
    }
    fclose(f);
    return true;
}

/* ------------------------------------------------------------------ */

void ui_window(AuraCanvas *c, int x, int y, int w, int h,
               const char *title, bool active)
{
    int i;
    draw_rounded_rect(c->pix, c->w, c->h, x, y, w, h, 12,
                      active ? T_surface() : T_control());
    draw_rounded_rect(c->pix, c->w, c->h, x, y, w,
                      AURA_WINDOW_TITLEBAR_HEIGHT, 12,
                      active ? T_surface() : T_control());
    /* traffic lights */
    for (i = 0; i < 3; i++) {
        int cx = x + AURA_WINDOW_TRAFFIC_MARGIN_LEFT +
                 AURA_WINDOW_TRAFFIC_DIAMETER / 2 +
                 i * (AURA_WINDOW_TRAFFIC_DIAMETER + AURA_WINDOW_TRAFFIC_GAP);
        int cy = y + AURA_WINDOW_TITLEBAR_HEIGHT / 2;
        AuraColor col = i == 0 ? T_red() : i == 1 ? T_yellow() : T_green();
        draw_circle(c->pix, c->w, c->h, cx, cy,
                    AURA_WINDOW_TRAFFIC_DIAMETER / 2, col);
    }
    if (title && *title) {
        int tx = x + AURA_WINDOW_TRAFFIC_MARGIN_LEFT +
                 3 * (AURA_WINDOW_TRAFFIC_DIAMETER + AURA_WINDOW_TRAFFIC_GAP);
        draw_text(c->pix, c->w, c->h, tx,
                  y + (AURA_WINDOW_TITLEBAR_HEIGHT - 7) / 2, title, 1,
                  active ? T_text() : T_text2());
    }
}

void ui_sidebar(AuraCanvas *c, int x, int y, int w, int h,
                const char **items, int n, int selected)
{
    int i;
    draw_rounded_rect(c->pix, c->w, c->h, x, y, w, h, 12, T_translucent());
    for (i = 0; i < n; i++) {
        int iy = y + 10 + i * 28;
        if (i == selected) {
            draw_rounded_rect(c->pix, c->w, c->h, x + 8, iy, w - 16, 24, 7,
                              T_accent());
            draw_text(c->pix, c->w, c->h, x + 18, iy + 8, items[i], 1,
                      T_on_accent());
        } else {
            draw_text(c->pix, c->w, c->h, x + 18, iy + 8, items[i], 1,
                      T_text());
        }
    }
    draw_rounded_rect(c->pix, c->w, c->h, x + w - 1, y + 8, 1, h - 16, 0,
                      T_sep());
}

void ui_row(AuraCanvas *c, int x, int y, int w, const char *text,
            const char *detail, bool selected)
{
    if (selected)
        draw_rounded_rect(c->pix, c->w, c->h, x, y, w, 24, 6, T_accent());
    draw_text(c->pix, c->w, c->h, x + 10, y + 8, text, 1,
              selected ? T_on_accent() : T_text());
    if (detail && *detail) {
        int dw = text_width(detail, 1);
        draw_text(c->pix, c->w, c->h, x + w - dw - 10, y + 8, detail, 1,
                  selected ? T_on_accent() : T_text2());
    }
    draw_rounded_rect(c->pix, c->w, c->h, x, y + 25, w, 1, 0, T_sep());
}

void ui_dialog(AuraCanvas *c, const char *title, const char *body,
               const char *left, const char *right)
{
    int dw = 420, dh = 170;
    int dx = (c->w - dw) / 2, dy = (c->h - dh) / 2;
    /* dim the window behind the dialog */
    {
        AuraColor dim = AURA_RGBA(30, 30, 34, 120);
        int i;
        for (i = 0; i < c->w * c->h; i++)
            aura_blend(&c->pix[i], dim);
    }
    draw_rounded_rect(c->pix, c->w, c->h, dx, dy, dw, dh, 14, T_surface());
    draw_text(c->pix, c->w, c->h, dx + 24, dy + 22, title, 2, T_text());
    draw_text(c->pix, c->w, c->h, dx + 24, dy + 62, body, 1, T_text2());
    ui_button(c, dx + 24, dy + dh - 48, 110, 30, left ? left : "Cancel",
              false);
    ui_button(c, dx + dw - 134, dy + dh - 48, 110, 30, right ? right : "OK",
              true);
}

void ui_toggle(AuraCanvas *c, int x, int y, bool on)
{
    int w = 40, h = 24;
    draw_rounded_rect(c->pix, c->w, c->h, x, y, w, h, h / 2,
                      on ? T_accent() : T_control_active());
    draw_circle(c->pix, c->w, c->h, on ? x + w - h / 2 : x + h / 2, y + h / 2,
                h / 2 - 3, AURA_RGBA(255, 255, 255, 255));
}

void ui_button(AuraCanvas *c, int x, int y, int w, int h,
               const char *label, bool primary)
{
    int tw = text_width(label, 1);
    draw_rounded_rect(c->pix, c->w, c->h, x, y, w, h, h / 2,
                      primary ? T_accent() : T_control());
    draw_text(c->pix, c->w, c->h, x + (w - tw) / 2, y + (h - 7) / 2, label, 1,
              primary ? T_on_accent() : T_text());
}

void ui_progress(AuraCanvas *c, int x, int y, int w, int frac)
{
    int fill;
    if (frac < 0)
        frac = 0;
    if (frac > 100)
        frac = 100;
    draw_rounded_rect(c->pix, c->w, c->h, x, y, w, 8, 4, T_control_active());
    fill = w * frac / 100;
    if (fill > 0)
        draw_rounded_rect(c->pix, c->w, c->h, x, y, fill, 8, 4, T_accent());
}

void ui_card(AuraCanvas *c, int x, int y, int w, int h,
             const char *title, const char *sub, const char *badge)
{
    draw_rounded_rect(c->pix, c->w, c->h, x, y, w, h, 12, T_surface());
    draw_text(c->pix, c->w, c->h, x + 14, y + 14, title, 1, T_text());
    if (sub && *sub)
        draw_text(c->pix, c->w, c->h, x + 14, y + 32, sub, 1, T_text2());
    if (badge && *badge) {
        int bw = text_width(badge, 1) + 16;
        draw_rounded_rect(c->pix, c->w, c->h, x + w - bw - 10, y + h - 28,
                          bw, 20, 10, T_accent());
        draw_text(c->pix, c->w, c->h, x + w - bw - 2, y + h - 22, badge, 1,
                  T_on_accent());
    }
}

void ui_text_block(AuraCanvas *c, int x, int y, const char *heading,
                   const char *body)
{
    if (heading && *heading)
        draw_text(c->pix, c->w, c->h, x, y, heading, 2, T_text());
    if (body && *body)
        draw_text(c->pix, c->w, c->h, x, y + 24, body, 1, T_text2());
}

int ui_text_width_at(const char *s, int scale)
{
    return text_width(s, scale);
}

void ui_clip_text(char *out, size_t outsz, const char *s, int max_w,
                  int scale)
{
    size_t n = 0;
    while (*s && text_width(out, scale) < max_w && n + 1 < outsz) {
        /* cheap approximation: grow until too wide, then backtrack 3 */
        out[n++] = *s++;
        out[n] = '\0';
        if (text_width(out, scale) > max_w) {
            if (n >= 3) {
                n -= 3;
                out[n] = '.';
                out[n + 1] = '.';
                out[n + 2] = '.';
                out[n + 3] = '\0';
            }
            break;
        }
    }
}
