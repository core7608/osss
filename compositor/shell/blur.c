/* Aura OS -- aura-shell: Kawase dual-filter gaussian blur.
 * GPL-3.0-or-later.
 *
 * Implements the Kawase blur algorithm -- a fast, separable approximation
 * of gaussian blur using a small (5-sample) kernel applied iteratively.
 * Each pass is a simple box-blur-like convolution; N iterations approach
 * a true gaussian. For the frosted-glass menu bar and Dock we use 3
 * iterations with a 3px sample offset for a Sigma ~8px effect.
 *
 * Operates on AuraColor (BGRA) buffers in place.
 */

#include "blur.h"
#include <string.h>
#include <stdlib.h>

/* Single Kawase blur pass: downsample with a rotated grid of samples.
 * This is the "dual Kawase" approach -- each iteration samples from a
 * half-size buffer conceptually, but here we implement it as a single
 * pass on the original buffer using 5 taps.
 */
static void kawase_pass(AuraColor *src, AuraColor *dst,
                        int w, int h, int offset)
{
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int r = 0, g = 0, b = 0, a = 0;

            /* Center */
            AuraColor c = src[y * w + x];
            r += c.r; g += c.g; b += c.b; a += c.a;

            /* Four diagonal taps */
            if (x >= offset && y >= offset) {
                c = src[(y - offset) * w + (x - offset)];
                r += c.r; g += c.g; b += c.b; a += c.a;
            }
            if (x + offset < w && y >= offset) {
                c = src[(y - offset) * w + (x + offset)];
                r += c.r; g += c.g; b += c.b; a += c.a;
            }
            if (x >= offset && y + offset < h) {
                c = src[(y + offset) * w + (x - offset)];
                r += c.r; g += c.g; b += c.b; a += c.a;
            }
            if (x + offset < w && y + offset < h) {
                c = src[(y + offset) * w + (x + offset)];
                r += c.r; g += c.g; b += c.b; a += c.a;
            }

            /* Average the 5 samples */
            dst[y * w + x].r = (uint8_t)(r / 5);
            dst[y * w + x].g = (uint8_t)(g / 5);
            dst[y * w + x].b = (uint8_t)(b / 5);
            dst[y * w + x].a = (uint8_t)(a / 5);
        }
    }
}

void aura_blur_kawase(AuraColor *buf, int w, int h,
                      int iterations, int offset)
{
    if (!buf || w < 3 || h < 3 || iterations < 1)
        return;

    AuraColor *tmp = malloc((size_t)w * h * sizeof(AuraColor));
    if (!tmp)
        return;

    AuraColor *src = buf;
    AuraColor *dst = tmp;

    for (int i = 0; i < iterations; i++) {
        kawase_pass(src, dst, w, h, offset * (i + 1));
        /* Swap */
        AuraColor *swap = src;
        src = dst;
        dst = swap;
    }

    /* If final result is in tmp, copy back */
    if (src != buf) {
        memcpy(buf, src, (size_t)w * h * sizeof(AuraColor));
    }

    free(tmp);
}

void aura_blur_backdrop(AuraColor *backdrop, int w, int h,
                         int bar_height)
{
    /* Blur the area behind the menu bar (top bar_height rows).
     * 3 iterations with offset 2 gives a smooth frosted look. */
    if (!backdrop || w < 1 || h < 1 || bar_height > h)
        return;
    aura_blur_kawase(backdrop, w, bar_height, 3, 2);
}