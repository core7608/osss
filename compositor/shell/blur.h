/* Aura OS -- aura-shell: Kawase dual-filter gaussian blur.
 * GPL-3.0-or-later.
 */
#ifndef AURA_BLUR_H
#define AURA_BLUR_H

#include "draw.h"

/* Apply Kawase blur to a pixel buffer in-place.
 * iterations: number of passes (3 is good for a smooth frosted look)
 * offset: base sample offset in pixels (2-4)
 */
void aura_blur_kawase(AuraColor *buf, int w, int h,
                      int iterations, int offset);

/* Convenience: blur the top bar_height rows of an image.
 * Used for the menu bar frosted glass effect. */
void aura_blur_backdrop(AuraColor *backdrop, int w, int h,
                         int bar_height);

#endif /* AURA_BLUR_H */