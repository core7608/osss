/* Aura OS — aura-shell: software rasterizer. GPL-3.0-or-later. */
#include "draw.h"

#include <math.h>

#include <string.h>

void aura_blend(AuraColor *dst, AuraColor src)
{
    unsigned sa = src.a, da = dst->a;
    unsigned outa = sa + da - (sa * da) / 255;
    if (outa == 0) {
        *dst = AURA_TRANSPARENT;
        return;
    }
    dst->r = (uint8_t)((src.r * sa * 255 + dst->r * da * (255 - sa)) /
                       (outa * 255));
    dst->g = (uint8_t)((src.g * sa * 255 + dst->g * da * (255 - sa)) /
                       (outa * 255));
    dst->b = (uint8_t)((src.b * sa * 255 + dst->b * da * (255 - sa)) /
                       (outa * 255));
    dst->a = (uint8_t)outa;
}

void draw_clear(AuraColor *buf, int w, int h, AuraColor c)
{
    int i;
    for (i = 0; i < w * h; i++)
        buf[i] = c;
}

/* Signed distance to a rounded rectangle; negative inside. */
static float rrect_sdf(float px, float py, float x, float y, float w, float h,
                       float r)
{
    float qx = px - (x + w / 2.0f);
    float qy = py - (y + h / 2.0f);
    float hw = w / 2.0f - r, hh = h / 2.0f - r;
    float dx = fabsf(qx) - hw, dy = fabsf(qy) - hh;
    float ox = fmaxf(dx, 0.0f), oy = fmaxf(dy, 0.0f);
    float inner = fminf(fmaxf(dx, dy), 0.0f);
    return sqrtf(ox * ox + oy * oy) + inner - r;
}

static float coverage(float dist)
{
    /* 1px anti-aliasing band */
    float t = 0.5f - dist;
    if (t <= 0.0f)
        return 0.0f;
    if (t >= 1.0f)
        return 1.0f;
    return t;
}

void draw_rounded_rect(AuraColor *buf, int buf_w, int buf_h,
                       int x, int y, int w, int h, int radius, AuraColor c)
{
    int px, py;
    int x0 = x - 1, y0 = y - 1, x1 = x + w + 1, y1 = y + h + 1;
    for (py = y0; py <= y1; py++) {
        if (py < 0 || py >= buf_h)
            continue;
        for (px = x0; px <= x1; px++) {
            AuraColor src;
            if (px < 0 || px >= buf_w)
                continue;
            src = c;
            src.a = (uint8_t)(c.a *
                coverage(rrect_sdf(px + 0.5f, py + 0.5f, x, y, w, h,
                                   radius)));
            if (src.a)
                aura_blend(&buf[py * buf_w + px], src);
        }
    }
}

void draw_circle(AuraColor *buf, int buf_w, int buf_h,
                 int cx, int cy, int r, AuraColor c)
{
    int px, py;
    for (py = cy - r - 1; py <= cy + r + 1; py++) {
        float dy;
        if (py < 0 || py >= buf_h)
            continue;
        dy = py + 0.5f - cy;
        for (px = cx - r - 1; px <= cx + r + 1; px++) {
            AuraColor src;
            float dx, dist;
            if (px < 0 || px >= buf_w)
                continue;
            dx = px + 0.5f - cx;
            dist = sqrtf(dx * dx + dy * dy) - r;
            src = c;
            src.a = (uint8_t)(c.a * coverage(dist));
            if (src.a)
                aura_blend(&buf[py * buf_w + px], src);
        }
    }
}

void draw_ring(AuraColor *buf, int buf_w, int buf_h,
               int cx, int cy, int r, int thickness, AuraColor c)
{
    int px, py;
    for (py = cy - r - thickness; py <= cy + r + thickness; py++) {
        float dy;
        if (py < 0 || py >= buf_h)
            continue;
        dy = py + 0.5f - cy;
        for (px = cx - r - thickness; px <= cx + r + thickness; px++) {
            AuraColor src;
            float dx, dist;
            if (px < 0 || px >= buf_w)
                continue;
            dx = px + 0.5f - cx;
            dist = fabsf(sqrtf(dx * dx + dy * dy) - r) - thickness / 2.0f;
            src = c;
            src.a = (uint8_t)(c.a * coverage(dist));
            if (src.a)
                aura_blend(&buf[py * buf_w + px], src);
        }
    }
}

/* ------------------------------------------------------------------ */
/* 5x7 bitmap font (columns of 7 bits, MSB = top). Our own drawing.   */
/* ------------------------------------------------------------------ */

static const uint8_t GLYPH[][5] = {
    /* ' ' 0x20 */ {0x00, 0x00, 0x00, 0x00, 0x00},
    /* '.' */     {0x00, 0x00, 0x60, 0x60, 0x00},
    /* '-' */     {0x00, 0x00, 0x7F, 0x00, 0x00},
    /* '+' */     {0x08, 0x08, 0x3E, 0x08, 0x08},
    /* '/' */     {0x01, 0x02, 0x04, 0x08, 0x10},
    /* '0' */     {0x3E, 0x51, 0x49, 0x45, 0x3E},
    /* '1' */     {0x00, 0x42, 0x7F, 0x40, 0x00},
    /* '2' */     {0x42, 0x61, 0x51, 0x49, 0x46},
    /* '3' */     {0x21, 0x41, 0x45, 0x4B, 0x31},
    /* '4' */     {0x18, 0x14, 0x12, 0x7F, 0x10},
    /* '5' */     {0x27, 0x45, 0x45, 0x45, 0x39},
    /* '6' */     {0x3C, 0x4A, 0x49, 0x49, 0x30},
    /* '7' */     {0x01, 0x71, 0x09, 0x05, 0x03},
    /* '8' */     {0x36, 0x49, 0x49, 0x49, 0x36},
    /* '9' */     {0x06, 0x49, 0x49, 0x29, 0x1E},
    /* ':' */     {0x00, 0x36, 0x36, 0x00, 0x00},
    /* 'A' */     {0x7C, 0x12, 0x11, 0x12, 0x7C},
    /* 'B' */     {0x7F, 0x49, 0x49, 0x49, 0x36},
    /* 'C' */     {0x3E, 0x41, 0x41, 0x41, 0x22},
    /* 'D' */     {0x7F, 0x41, 0x41, 0x22, 0x1C},
    /* 'E' */     {0x7F, 0x49, 0x49, 0x49, 0x41},
    /* 'F' */     {0x7F, 0x09, 0x09, 0x01, 0x01},
    /* 'G' */     {0x3E, 0x41, 0x49, 0x49, 0x7A},
    /* 'H' */     {0x7F, 0x08, 0x08, 0x08, 0x7F},
    /* 'I' */     {0x00, 0x41, 0x7F, 0x41, 0x00},
    /* 'J' */     {0x20, 0x40, 0x41, 0x3F, 0x01},
    /* 'K' */     {0x7F, 0x08, 0x14, 0x22, 0x41},
    /* 'L' */     {0x7F, 0x40, 0x40, 0x40, 0x40},
    /* 'M' */     {0x7F, 0x02, 0x0C, 0x02, 0x7F},
    /* 'N' */     {0x7F, 0x04, 0x08, 0x10, 0x7F},
    /* 'O' */     {0x3E, 0x41, 0x41, 0x41, 0x3E},
    /* 'P' */     {0x7F, 0x09, 0x09, 0x09, 0x06},
    /* 'Q' */     {0x3E, 0x41, 0x51, 0x21, 0x5E},
    /* 'R' */     {0x7F, 0x09, 0x19, 0x29, 0x46},
    /* 'S' */     {0x46, 0x49, 0x49, 0x49, 0x31},
    /* 'T' */     {0x01, 0x01, 0x7F, 0x01, 0x01},
    /* 'U' */     {0x3F, 0x40, 0x40, 0x40, 0x3F},
    /* 'V' */     {0x1F, 0x20, 0x40, 0x20, 0x1F},
    /* 'W' */     {0x3F, 0x40, 0x38, 0x40, 0x3F},
    /* 'X' */     {0x63, 0x14, 0x08, 0x14, 0x63},
    /* 'Y' */     {0x07, 0x08, 0x70, 0x08, 0x07},
    /* 'Z' */     {0x61, 0x51, 0x49, 0x45, 0x43},
    /* 'a' */     {0x20, 0x54, 0x54, 0x54, 0x78},
    /* 'b' */     {0x7F, 0x48, 0x44, 0x44, 0x38},
    /* 'c' */     {0x38, 0x44, 0x44, 0x44, 0x20},
    /* 'd' */     {0x38, 0x44, 0x44, 0x48, 0x7F},
    /* 'e' */     {0x38, 0x54, 0x54, 0x54, 0x18},
    /* 'f' */     {0x08, 0x7E, 0x09, 0x01, 0x02},
    /* 'g' */     {0x0C, 0x52, 0x52, 0x52, 0x3E},
    /* 'h' */     {0x7F, 0x08, 0x04, 0x04, 0x78},
    /* 'i' */     {0x00, 0x44, 0x7D, 0x40, 0x00},
    /* 'j' */     {0x20, 0x40, 0x44, 0x3D, 0x00},
    /* 'k' */     {0x7F, 0x10, 0x28, 0x44, 0x00},
    /* 'l' */     {0x00, 0x41, 0x7F, 0x40, 0x00},
    /* 'm' */     {0x7C, 0x04, 0x18, 0x04, 0x78},
    /* 'n' */     {0x7C, 0x08, 0x04, 0x04, 0x78},
    /* 'o' */     {0x38, 0x44, 0x44, 0x44, 0x38},
    /* 'p' */     {0x7C, 0x14, 0x14, 0x14, 0x08},
    /* 'q' */     {0x08, 0x14, 0x14, 0x18, 0x7C},
    /* 'r' */     {0x7C, 0x08, 0x04, 0x04, 0x08},
    /* 's' */     {0x48, 0x54, 0x54, 0x54, 0x20},
    /* 't' */     {0x04, 0x3F, 0x44, 0x40, 0x20},
    /* 'u' */     {0x3C, 0x40, 0x40, 0x20, 0x7C},
    /* 'v' */     {0x1C, 0x20, 0x40, 0x20, 0x1C},
    /* 'w' */     {0x3C, 0x40, 0x30, 0x40, 0x3C},
    /* 'x' */     {0x44, 0x28, 0x10, 0x28, 0x44},
    /* 'y' */     {0x0C, 0x50, 0x50, 0x50, 0x3C},
    /* 'z' */     {0x44, 0x64, 0x54, 0x4C, 0x44},
};

static const int GLYPH_COUNT =
    (int)(sizeof(GLYPH) / sizeof(GLYPH[0]));

static const uint8_t *glyph_for(char c)
{
    int idx;
    if (c == ' ')
        return GLYPH[0];
    if (c == '.')
        return GLYPH[1];
    if (c == '-')
        return GLYPH[2];
    if (c == '+')
        return GLYPH[3];
    if (c == '/')
        return GLYPH[4];
    if (c >= '0' && c <= '9')
        return GLYPH[5 + (c - '0')];
    if (c == ':')
        return GLYPH[15];
    if (c >= 'A' && c <= 'Z')
        return GLYPH[16 + (c - 'A')];
    if (c >= 'a' && c <= 'z')
        return GLYPH[42 + (c - 'a')];
    idx = GLYPH_COUNT - 1;
    return GLYPH[idx]; /* unknown: fall back to 'z' */
}

int text_width(const char *text, int scale)
{
    int w = 0;
    for (; *text; text++)
        w += 6 * scale; /* 5px glyph + 1px spacing */
    return w > 0 ? w - scale : 0;
}

int draw_text(AuraColor *buf, int buf_w, int buf_h,
              int x, int y, const char *text, int scale, AuraColor c)
{
    int advance = 0;
    for (; *text; text++) {
        const uint8_t *g = glyph_for(*text);
        int col, row;
        for (col = 0; col < 5; col++) {
            uint8_t bits = g[col];
            for (row = 0; row < 7; row++) {
                int sx, sy, dx, dy;
                if (!(bits & (1 << row)))
                    continue;
                for (sy = 0; sy < scale; sy++) {
                    for (sx = 0; sx < scale; sx++) {
                        dx = x + advance + col * scale + sx;
                        dy = y + row * scale + sy;
                        if (dx >= 0 && dx < buf_w && dy >= 0 && dy < buf_h)
                            aura_blend(&buf[dy * buf_w + dx], c);
                    }
                }
            }
        }
        advance += 6 * scale;
    }
    return advance;
}
