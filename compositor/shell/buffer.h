/* Aura OS — aura-shell: compositor-owned pixel buffer. GPL-3.0-or-later.
 *
 * A struct wlr_buffer backed by CPU memory (BGRA). The scene graph renders
 * it through the renderer's data_ptr_access fallback (wlroots'
 * gles2/pixman renderers import any buffer exposing data pointers), so the
 * compositor can draw its own UI — menu bar, Dock, title bars, traffic
 * lights, overlays, login screen — without any client.
 */
#ifndef AURA_BUFFER_H
#define AURA_BUFFER_H

#include <stdint.h>
#include <wlr/types/wlr_buffer.h>
#include <wlr/types/wlr_scene.h>

#include "draw.h"

struct aura_buffer {
    struct wlr_buffer base;
    AuraColor *data;
    size_t stride;
};

/* Creates a cleared (transparent) buffer. The caller owns a producer
 * reference; pass to wlr_scene_buffer_set_buffer() and then
 * aura_buffer_drop() (the scene holds its own reference). */
struct aura_buffer *aura_buffer_create(int width, int height);

void aura_buffer_drop(struct aura_buffer *ab);

/* Set the buffer on a scene node and release the producer reference. */
void aura_scene_set_pixels(struct wlr_scene_buffer *node,
                           struct aura_buffer *ab);

#endif
