/* Aura OS — aura-shell: visual effects math. GPL-3.0-or-later.
 * Pure C, unit tested: Dock magnification curve, easing, shadow geometry.
 */
#ifndef AURA_EFFECTS_H
#define AURA_EFFECTS_H

#include <stddef.h>

/* Easing (t in [0,1]). */
float aura_ease_out_cubic(float t);
float aura_ease_out_back(float t); /* slight overshoot (Dock pop) */

/* Dock magnification.
 *   cursor_x: pointer x in dock-local coordinates
 *   tile centers are placed at base_size intervals starting at x=0
 *   (centers[i], scales[i] filled for i < n)
 *   magnification: peak scale of the tile under the cursor
 *   range: distance (px) at which the effect fully decays
 *   neighbor_boost: extra scale factor (>= 1) applied to tiles adjacent
 *                   to the hot tile (the macOS dock pushes neighbors too)
 * Returns the total dock width in px. */
float aura_dock_layout(float cursor_x, float base_size, float magnification,
                       float range, float neighbor_boost, float gap,
                       size_t n, float *centers, float *scales);

/* Window shadow geometry: given a window rect, produce the shadow buffer
 * rect (bigger, offset down) and the node position offset. */
void aura_shadow_geometry(int wx, int wy, int ww, int wh, int radius,
                          int offset_y, int *sx, int *sy, int *sw, int *sh);

#endif
