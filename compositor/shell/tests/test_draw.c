/* Aura OS — aura-shell: rasterizer + effects unit tests. GPL-3.0-or-later. */
#include "draw.h"
#include "effects.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int failures;
#define CHECK(cond) do { \
    if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
                   failures++; } \
} while (0)

static AuraColor *mkbuf(int w, int h)
{
    AuraColor *b = calloc((size_t)w * h, sizeof(*b));
    return b;
}

static void test_rounded_rect(void)
{
    enum { W = 64, H = 64 };
    AuraColor *b = mkbuf(W, H);
    AuraColor white = AURA_RGBA(255, 255, 255, 255);
    draw_rounded_rect(b, W, H, 8, 8, 48, 48, 12, white);
    /* center opaque */
    CHECK(b[32 * W + 32].a == 255);
    /* inside near (but not on) the straight edge opaque */
    CHECK(b[16 * W + 32].a == 255);
    /* the exact corner (8,8) must be transparent for radius 12 */
    CHECK(b[8 * W + 8].a == 0);
    /* far outside transparent */
    CHECK(b[0 * W + 0].a == 0 && b[63 * W + 63].a == 0);
    /* a point midway on the corner arc must be partially covered */
    /* a pixel on the corner arc (dist to arc ~0.02px) is anti-aliased */
    {
        int alpha = b[11 * W + 11].a;
        CHECK(alpha > 0 && alpha < 255);
    }
    free(b);
}

static void test_circle_and_blend(void)
{
    enum { W = 32, H = 32 };
    AuraColor *b = mkbuf(W, H);
    AuraColor red = AURA_RGBA(255, 0, 0, 128);
    draw_circle(b, W, H, 16, 16, 8, red);
    CHECK(b[16 * W + 16].a == 128); /* 50% alpha center */
    CHECK(b[16 * W + 6].a == 0);    /* outside */
    /* blend: 50% red over opaque white -> r=255,g=127,b=127 */
    {
        AuraColor dst = AURA_RGBA(255, 255, 255, 255);
        AuraColor src = AURA_RGBA(255, 0, 0, 128);
        aura_blend(&dst, src);
        CHECK(dst.r == 255 && dst.g > 126 && dst.g < 129 &&
              dst.b > 126 && dst.b < 129 && dst.a == 255);
    }
    free(b);
}

static void test_text(void)
{
    enum { W = 128, H = 16 };
    AuraColor *b = mkbuf(W, H);
    int adv = draw_text(b, W, H, 2, 2, "14:32", 2, AURA_RGBA(255, 255, 255, 255));
    CHECK(adv == 60); /* 5 glyphs * 6px * scale2 */
    CHECK(text_width("14:32", 2) == 58);
    /* some pixel inside the glyphs must be lit */
    {
        int lit = 0, i;
        for (i = 0; i < W * H; i++)
            if (b[i].a)
                lit++;
        CHECK(lit > 20);
    }
    free(b);
}

static void test_easing(void)
{
    CHECK(aura_ease_out_cubic(0.0f) == 0.0f);
    CHECK(fabsf(aura_ease_out_cubic(1.0f) - 1.0f) < 1e-6f);
    CHECK(aura_ease_out_cubic(0.5f) > 0.5f); /* out: fast start */
    CHECK(aura_ease_out_back(0.7f) > 1.0f);  /* overshoot mid-curve */
    {
        float prev = 0.0f;
        int i;
        for (i = 1; i <= 10; i++) {
            float t = i / 10.0f;
            CHECK(aura_ease_out_cubic(t) >= prev);
            prev = aura_ease_out_cubic(t);
        }
    }
}

static void test_dock_layout(void)
{
    float centers[6], scales[6];
    float width;

    /* cursor far away: all scales 1 */
    width = aura_dock_layout(1e6f, 48, 1.6f, 96, 1.0f, 8, 4, centers, scales);
    CHECK(fabsf(scales[0] - 1.0f) < 1e-6f);
    CHECK(fabsf(width - (4 * 48 + 3 * 8)) < 1e-6f);

    /* cursor near tile 1, slightly toward tile 0 */
    width = aura_dock_layout(75, 48, 1.6f, 96, 1.0f, 8, 4,
                             centers, scales);
    CHECK(scales[1] > 1.5f);
    CHECK(scales[0] > scales[2]);
    CHECK(scales[3] < 1.1f);
    CHECK(centers[0] < centers[1] && centers[1] < centers[2]);
    CHECK(width > 4 * 48 + 3 * 8); /* magnification widens the dock */

    /* neighbor boost: tile 0 is boosted when tile 1 is hot */
    {
        float s0[4], s1[4], c0[4], c1[4];
        aura_dock_layout(48 + 8 + 24, 48, 1.6f, 96, 1.0f, 8, 4, c0, s0);
        aura_dock_layout(48 + 8 + 24, 48, 1.6f, 96, 1.15f, 8, 4, c1, s1);
        CHECK(s1[0] > s0[0]);
    }
}

static void test_shadow_geometry(void)
{
    int sx, sy, sw, sh;
    aura_shadow_geometry(100, 100, 640, 400, 40, 8, &sx, &sy, &sw, &sh);
    CHECK(sx == 100 - 20 && sy == 100 - 20 + 8);
    CHECK(sw == 640 + 40 && sh == 400 + 40);
}

int main(void)
{
    printf("aura-draw/effects unit tests\n");
    test_rounded_rect();
    test_circle_and_blend();
    test_text();
    test_easing();
    test_dock_layout();
    test_shadow_geometry();
    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
