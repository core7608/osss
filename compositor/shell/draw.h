/* Aura OS — aura-shell: software rasterizer for compositor-drawn UI.
 * GPL-3.0-or-later.
 *
 * Draws the menu bar, Dock, title bars, traffic lights, clock and overlay
 * text into CPU pixel buffers (BGRA bytes) which the compositor uploads as
 * wlr_buffers (see shell/buffer.c). Pure C, no wlroots — unit tested.
 */
#ifndef AURA_DRAW_H
#define AURA_DRAW_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t b, g, r, a;
} AuraColor;

#define AURA_RGBA(r, g, b, a) ((AuraColor){ (b), (g), (r), (a) })
#define AURA_TRANSPARENT ((AuraColor){ 0, 0, 0, 0 })

/* Blend src (straight alpha) over dst in place (src-over). */
void aura_blend(AuraColor *dst, AuraColor src);

void draw_clear(AuraColor *buf, int w, int h, AuraColor c);

/* Rounded rectangle with 1px anti-aliased edge via signed distance. */
void draw_rounded_rect(AuraColor *buf, int buf_w, int buf_h,
                       int x, int y, int w, int h, int radius, AuraColor c);

void draw_circle(AuraColor *buf, int buf_w, int buf_h,
                 int cx, int cy, int r, AuraColor c);

void draw_ring(AuraColor *buf, int buf_w, int buf_h,
               int cx, int cy, int r, int thickness, AuraColor c);

/* 5x7 bitmap text, integer scale (1 = 5x7, 2 = 10x14). Returns advance. */
int draw_text(AuraColor *buf, int buf_w, int buf_h,
              int x, int y, const char *text, int scale, AuraColor c);

int text_width(const char *text, int scale);

#endif
