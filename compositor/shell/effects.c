/* Aura OS — aura-shell: visual effects math. GPL-3.0-or-later. */
#include "effects.h"

#include <math.h>

float aura_ease_out_cubic(float t)
{
    float u = 1.0f - t;
    return 1.0f - u * u * u;
}

float aura_ease_out_back(float t)
{
    const float c1 = 1.70158f, c3 = c1 + 1.0f;
    float u = t - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

float aura_dock_layout(float cursor_x, float base_size, float magnification,
                       float range, float neighbor_boost, float gap,
                       size_t n, float *centers, float *scales)
{
    size_t i, hot = 0;
    float best = 1e9f;
    float x = 0.0f;

    /* the hot tile is the one whose center is nearest the cursor */
    for (i = 0; i < n; i++) {
        float c = base_size / 2.0f + i * (base_size + gap);
        float d = fabsf(c - cursor_x);
        if (d < best) {
            best = d;
            hot = i;
        }
    }

    for (i = 0; i < n; i++) {
        float c = base_size / 2.0f + i * (base_size + gap);
        float d = fabsf(c - cursor_x);
        float falloff = 1.0f - d / range;
        float scale;
        if (falloff < 0.0f)
            falloff = 0.0f;
        scale = 1.0f + (magnification - 1.0f) * falloff * falloff;
        if (i != hot && (i + 1 == hot || i == hot + 1))
            scale *= 1.0f + (neighbor_boost - 1.0f) * falloff;
        scales[i] = scale;
    }

    for (i = 0; i < n; i++) {
        centers[i] = x + base_size * scales[i] / 2.0f;
        x += base_size * scales[i] + gap;
    }
    return x - gap;
}

void aura_shadow_geometry(int wx, int wy, int ww, int wh, int radius,
                          int offset_y, int *sx, int *sy, int *sw, int *sh)
{
    int m = radius / 2;
    *sx = wx - m;
    *sy = wy - m + offset_y;
    *sw = ww + 2 * m;
    *sh = wh + 2 * m;
}
