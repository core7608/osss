/* Aura OS -- aura-shell: TTF font rendering with FreeType.
 * GPL-3.0-or-later.
 *
 * Replaces the 5x7 bitmap text with proper vector font rendering.
 * Loads the Inter typeface -- the same role as SF Pro but open source
 * and legally independent (SIL OFL 1.1).
 */
#include "font.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* ------------------------------------------------------------------ */
/* global FreeType library                                             */
/* ------------------------------------------------------------------ */

static FT_Library g_ft_lib = NULL;
static AuraFont *g_default = NULL;
static AuraFont *g_caption = NULL;
static AuraFont *g_title = NULL;
static AuraFont *g_display = NULL;

/* ------------------------------------------------------------------ */
/* font search paths                                                   */
/* ------------------------------------------------------------------ */

static const char *regular_paths[] = {
    "/usr/share/fonts/truetype/Inter/Inter-Regular.ttf",
    "/usr/share/fonts/opentype/Inter/Inter-Regular.otf",
    "/usr/share/fonts/inter/Inter-Regular.ttf",
    "/usr/local/share/fonts/Inter-Regular.ttf",
    "./Inter-Regular.ttf",
    NULL
};

static const char *bold_paths[] = {
    "/usr/share/fonts/truetype/Inter/Inter-Bold.ttf",
    "/usr/share/fonts/opentype/Inter/Inter-Bold.otf",
    "/usr/share/fonts/inter/Inter-Bold.ttf",
    "/usr/local/share/fonts/Inter-Bold.ttf",
    "./Inter-Bold.ttf",
    NULL
};

/* ------------------------------------------------------------------ */

int aura_font_init(void)
{
    if (g_ft_lib)
        return 0;
    FT_Error err = FT_Init_FreeType(&g_ft_lib);
    if (err) {
        fprintf(stderr, "aura-font: FreeType init failed (%d)
", err);
        return -1;
    }
    return 0;
}

static AuraFont *font_load_from(const char *const *paths, int size_pt,
                                int dpi)
{
    if (!g_ft_lib && aura_font_init() != 0)
        return NULL;

    for (int i = 0; paths && paths[i]; i++) {
        if (access(paths[i], R_OK) != 0)
            continue;
        FT_Face face;
        FT_Error err = FT_New_Face(g_ft_lib, paths[i], 0, &face);
        if (err)
            continue;
        err = FT_Set_Char_Size(face, 0, size_pt * 64, dpi, dpi);
        if (err) {
            FT_Done_Face(face);
            continue;
        }
        AuraFont *font = calloc(1, sizeof(AuraFont));
        font->face = face;
        font->size_pt = size_pt;
        font->dpi = dpi;
        font->ascender = (int)((float)face->size->metrics.ascender / 64.0f);
        font->line_height = (int)((float)face->size->metrics.height / 64.0f);
        return font;
    }
    return NULL;
}

AuraFont *aura_font_load(const char *path, int size_pt, int dpi)
{
    if (!g_ft_lib && aura_font_init() != 0)
        return NULL;

    if (path) {
        FT_Face face;
        FT_Error err = FT_New_Face(g_ft_lib, path, 0, &face);
        if (err)
            return NULL;
        err = FT_Set_Char_Size(face, 0, size_pt * 64, dpi, dpi);
        if (err) {
            FT_Done_Face(face);
            return NULL;
        }
        AuraFont *font = calloc(1, sizeof(AuraFont));
        font->face = face;
        font->size_pt = size_pt;
        font->dpi = dpi;
        font->ascender = (int)((float)face->size->metrics.ascender / 64.0f);
        font->line_height = (int)((float)face->size->metrics.height / 64.0f);
        return font;
    }

    return font_load_from(regular_paths, size_pt, dpi);
}

void aura_font_destroy(AuraFont *font)
{
    if (!font)
        return;
    FT_Done_Face(font->face);
    free(font);
}

/* ------------------------------------------------------------------ */
/* Glyph rendering                                                     */
/* ------------------------------------------------------------------ */

int aura_font_render_glyph(AuraFont *font, uint32_t codepoint,
                           AuraColor *buf, int buf_w, int buf_h,
                           int x, int y, AuraColor clr)
{
    FT_UInt glyph_idx = FT_Get_Char_Index(font->face, codepoint);
    if (!glyph_idx)
        return 0;

    FT_Error err = FT_Load_Glyph(font->face, glyph_idx,
                                 FT_LOAD_RENDER | FT_LOAD_TARGET_NORMAL);
    if (err)
        return 0;

    FT_Bitmap *bmp  = &font->face->glyph->bitmap;
    int left        = font->face->glyph->bitmap_left;
    int top         = font->face->glyph->bitmap_top;
    int pen_x       = x + left;
    int pen_y       = y - top;

    for (int row = 0; row < (int)bmp->rows; row++) {
        int py = pen_y + row;
        if (py < 0 || py >= buf_h)
            continue;
        unsigned char *src = bmp->buffer + row * bmp->pitch;
        for (int col = 0; col < (int)bmp->width; col++) {
            int px = pen_x + col;
            if (px < 0 || px >= buf_w)
                continue;
            unsigned char cov = src[col];
            if (cov) {
                AuraColor src_c = clr;
                src_c.a = (uint8_t)((uint32_t)clr.a * cov / 255);
                aura_blend(&buf[py * buf_w + px], src_c);
            }
        }
    }

    return (int)(font->face->glyph->advance.x >> 6);
}

int aura_font_render_text(AuraFont *font, const char *text,
                          AuraColor *buf, int buf_w, int buf_h,
                          int x, int y, AuraColor color)
{
    int pen_x = x;

    while (*text) {
        uint32_t cp;
        int seq = 1;

        if ((text[0] & 0x80) == 0) {
            cp = text[0];
        } else if ((text[0] & 0xE0) == 0xC0) {
            cp = (text[0] & 0x1F) << 6;            if (text[1]) cp |= (text[1] &0x3F);
            seq = 2;
        } else if ((text[0] & 0xF0) == 0xE0) {            cp = (text[0] & 0x0F) << 12;
            if (text[1]) cp |= (text[1] & 0x3F) << 6;
            if (text[2]) cp |= (text[2] & 0x3F);
            seq = 3;
        } else if ((text[0] & 0xF8) == 0xF0) {
            cp = (text[0] & 0x07) << 18;
            if (text[1] cp |= text[1] & 0x3F) << 12;            if (text[2]) cp |= (text[2] & 0x3F) << 6;
            if (text[3]) cp |= (text[3] & 0x3F);            seq = 4;
        } else {
            cp = 0xFFFD;
            seq = 1;
        }

        if (cp != 0 && cp != '\n') {
            int advance = aura_font_render_glyph(font, cp,
                                                  buf, buf_w, buf_h,
                                                  pen_x, y, color);
            pen_x += advance;
        }

        text += seq;
    }

    return pen_x - x;
}

int aura_font_text_width(AuraFont *font, const char *text)
{
    if (!font || !text)
        return 0;

    int total = 0;
    for (const char *p = text; *p; p++) {
        FT_UInt glyph_idx = FTGet_Char_Index(font->face,
                                              (unsigned char)*p);
        if (glyph_idx) {
            FT_Fixed adv;            FT_Get_Advance(font->face, glyph_idx,
                           FT_LOAD_DEFAULT, &adv;
            total += (int)(adv >> 6);
        }
    }
    return total;}

/* ------------------------------------------------------------------ */
/* Default font helpers                                                */
/* ------------------------------------------------------------------ */

AuraFont *aura_font_default(void)
{
    if (!g_default)
        g_default = font_load_from(regular_paths, 13, 96);
    return g_default;
}

AuraFont *aura_font_caption(void)
{
    if (!g_caption)
        g_caption = font_load_from(regular_paths, 11, 96);
    return g_caption;
}

AuraFont *aura_font_title(void)
{
    if (!g_title)
        g_title = font_load_from(bold_paths, 22, 96);
    return g_title;
}

AuraFont *aura_font_display(void)
{
    if (!g_display)
        g_display = font_load_from(bold_paths, 34, 96);
    return g_display;
}

void aura_font_cleanup(void)
{
    aura_font_destroy(g_default); g_default = NULL;
    aura_font_destroy(g_caption); g_caption = NULL;
    aura_font_destroy(g_title);   g_title = NULL;
    aura_font_destroy(g_display); g_display = NULL;
    if (g_ft_lib) {
        FT_Done_FreeType(g_ft_lib);
        g_ft_lib = NULL;
    }
}
