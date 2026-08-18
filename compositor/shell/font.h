/* Aura OS — aura-shell: TTF font rendering with FreeType.
 * GPL-3.0-or-later.
 *
 * Replaces the 5x7 bitmap text with proper vector font rendering.
 * Uses the Inter typeface (SIL OFL 1.1) — same role as SF Pro but
 * open source and legally independent.
 */
#ifndef AURA_FONT_H
#define AURA_FONT_H

#include <stdint.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include "draw.h"

/* ------------------------------------------------------------------ */
/* Font face                                                           */
/* ------------------------------------------------------------------ */

typedef struct AuraFont {
    FT_Face face;
    int size_pt;
    int dpi;
    int line_height;   /* pixels */
    int ascender;      /* pixels above baseline */
} AuraFont;

/* ------------------------------------------------------------------ */
/* Lifetime                                                            */
/* ------------------------------------------------------------------ */

/* Initialise FreeType globally (call once at compositor start). */
int aura_font_init(void);

/* Load a TTF/OTF font file by path, or NULL for default search paths. */
AuraFont *aura_font_load(const char *path, int size_pt, int dpi);

void aura_font_destroy(AuraFont *font);

/* ------------------------------------------------------------------ */
/* Rendering                                                           */
/* ------------------------------------------------------------------ */

int aura_font_render_glyph(AuraFont *font, uint32_t codepoint,
                           AuraColor *buf, int buf_w, int buf_h,
                           int x, int y, AuraColor color);

int aura_font_render_text(AuraFont *font, const char *text,
                          AuraColor *buf, int buf_w, int buf_h,
                          int x, int y, AuraColor color);

int aura_font_text_width(AuraFont *font, const char *text);

/* ------------------------------------------------------------------ */
/* Default cached fonts                                                */
/* ------------------------------------------------------------------ */

AuraFont *aura_font_default(void);
AuraFont *aura_font_caption(void);
AuraFont *aura_font_title(void);
AuraFont *aura_font_display(void);
void aura_font_cleanup(void);

#endif /* AURA_FONT_H */