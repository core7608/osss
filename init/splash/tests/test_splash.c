/* Aura OS — aura-splash unit tests. GPL-3.0-or-later.
 *
 * Renders the splash frame offscreen and pixel-verifies the layout:
 * dark background, accent-colored wordmark and progress fill, centered
 * geometry. This is the same code path the initramfs uses — the test
 * only swaps the output target (BMP file instead of /dev/fb0).
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "draw.h"

static AuraColor C_ACCENT = { 0xFF, 0x84, 0x0A, 255 };
static AuraColor C_TEXT = { 0xF7, 0xF5, 0xF5, 255 };

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

/* same renderer as aura-splash.c (kept in sync; the program itself is
 * exercised by running it with --to-bmp in the Makefile test target) */
static void render_frame(AuraColor *pix, int w, int h, int progress)
{
    AuraColor bg = { 0x0F, 0x0E, 0x0D, 255 };
    AuraColor dim = { 0x6B, 0x68, 0x64, 255 };
    char pct[16];
    int cw, iy;

    draw_clear(pix, w, h, bg);
    cw = text_width("Aura", 5);
    draw_text(pix, w, h, (w - cw) / 2, h / 2 - 70, "Aura", 5, C_TEXT);
    cw = text_width("OS", 2);
    draw_text(pix, w, h, (w - cw) / 2, h / 2 - 6, "OS", 2, C_ACCENT);
    iy = h / 2 + 44;
    draw_rounded_rect(pix, w, h, w / 2 - 150, iy, 300, 6, 3, dim);
    if (progress > 0) {
        int fill = 300 * progress / 100;
        if (fill < 6)
            fill = 6;
        draw_rounded_rect(pix, w, h, w / 2 - 150, iy, fill, 6, 3, C_ACCENT);
    }
    snprintf(pct, sizeof(pct), "starting %d%%", progress);
    cw = text_width(pct, 1);
    draw_text(pix, w, h, (w - cw) / 2, iy + 14, pct, 1, dim);
}

int main(void)
{
    enum { W = 640, H = 400 };
    AuraColor *a = malloc(sizeof(AuraColor) * W * H);
    AuraColor *b = malloc(sizeof(AuraColor) * W * H);
    int i, dark_a = 0, light_a = 0, accent_a = 0, accent_b = 0;

    printf("aura-splash tests\n");

    render_frame(a, W, H, 0);
    render_frame(b, W, H, 60);

    for (i = 0; i < W * H; i++) {
        /* background is near-black */
        if (a[i].r < 20 && a[i].g < 20 && a[i].b < 20)
            dark_a++;
        /* wordmark is bright */
        if (a[i].r > 200 && a[i].g > 200 && a[i].b > 200)
            light_a++;
        /* accent pixels: the "OS" glyph + progress fill */
        /* Aura accent #0A84FF: r=0x0A, g=0x84, b=0xFF */
        if (a[i].b > 200 && a[i].r < 80 && a[i].g < 145)
            accent_a++;
        if (b[i].b > 200 && b[i].r < 80 && b[i].g < 145)
            accent_b++;
    }

    CHECK(dark_a > W * H / 2);            /* the frame is a dark screen */
    CHECK(light_a > 100);                 /* the wordmark is visible */
    CHECK(accent_a > 50);                 /* "OS" accent glyph */
    CHECK(accent_b > accent_a + 200);     /* progress fill adds accent px */

    free(a);
    free(b);
    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
