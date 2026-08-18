/* Aura OS — aura-ui: shared visual toolkit for system apps. GPL-3.0-or-later.
 *
 * Every system app renders through this library, which builds on the
 * compositor's own software rasterizer (compositor/shell/draw.c) and the
 * design tokens (compositor/theming/tokens.h) — one visual language across
 * the entire system, enforced by construction: apps cannot draw outside
 * these primitives.
 */
#ifndef AURA_UI_H
#define AURA_UI_H

#include <stdbool.h>
#include <stddef.h>

#include "draw.h"

typedef struct {
    int w, h;
    AuraColor *pix;
} AuraCanvas;

/* global appearance (the compositor drives light/dark; apps follow) */
extern bool ui_dark;

AuraCanvas *ui_canvas(int w, int h, AuraColor bg);
void ui_canvas_free(AuraCanvas *c);
bool ui_save_ppm(const AuraCanvas *c, const char *path);

/* --- chrome -------------------------------------------------------- */
/* macOS-style app window: rounded surface, title bar, traffic lights. */
void ui_window(AuraCanvas *c, int x, int y, int w, int h,
               const char *title, bool active);

/* translucent sidebar with a selected item (Settings/Files style). */
void ui_sidebar(AuraCanvas *c, int x, int y, int w, int h,
                const char **items, int n, int selected);

/* a list row: text + right-aligned detail; selected = accent highlight. */
void ui_row(AuraCanvas *c, int x, int y, int w, const char *text,
            const char *detail, bool selected);

/* centered dialog (App Guard style). */
void ui_dialog(AuraCanvas *c, const char *title, const char *body,
               const char *left, const char *right);

/* macOS-style toggle switch. */
void ui_toggle(AuraCanvas *c, int x, int y, bool on);

/* pill button; primary = accent fill. */
void ui_button(AuraCanvas *c, int x, int y, int w, int h,
               const char *label, bool primary);

/* progress bar, frac in 0..100. */
void ui_progress(AuraCanvas *c, int x, int y, int w, int frac);

/* app card (App Center grid). */
void ui_card(AuraCanvas *c, int x, int y, int w, int h,
             const char *title, const char *sub, const char *badge);

/* heading + body text block (About/panels). */
void ui_text_block(AuraCanvas *c, int x, int y, const char *heading,
                   const char *body);

/* macOS-style wallpaper: vertical gradient (dark-aware). */
void ui_wallpaper(AuraCanvas *c);

/* The left Aura menu panel (Apple-style). */
void ui_menu(AuraCanvas *c, int x, int y, const char **items, int n,
             int selected);

/* helpers */
int ui_text_width_at(const char *s, int scale);
void ui_clip_text(char *out, size_t outsz, const char *s, int max_w,
                  int scale);

#endif
