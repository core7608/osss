/* Aura OS — aura-shell: compositor-owned pixel buffer. GPL-3.0-or-later. */
#include "buffer.h"

#include <drm_fourcc.h>
#include <stdlib.h>
#include <string.h>
#include <wlr/interfaces/wlr_buffer.h>

static void aura_buffer_destroy(struct wlr_buffer *wlr_buffer)
{
    struct aura_buffer *ab = wl_container_of(wlr_buffer, ab, base);
    free(ab->data);
    wlr_buffer_finish(&ab->base);
    free(ab);
}

static bool aura_buffer_begin_access(struct wlr_buffer *wlr_buffer,
                                     uint32_t flags, void **data,
                                     uint32_t *format, size_t *stride)
{
    struct aura_buffer *ab = wl_container_of(wlr_buffer, ab, base);
    (void)flags;
    *data = ab->data;
    *format = DRM_FORMAT_ARGB8888;
    *stride = ab->stride;
    return true;
}

static void aura_buffer_end_access(struct wlr_buffer *wlr_buffer)
{
    /* nothing to do: memory is persistent */
}

static const struct wlr_buffer_impl aura_buffer_impl = {
    .destroy = aura_buffer_destroy,
    .begin_data_ptr_access = aura_buffer_begin_access,
    .end_data_ptr_access = aura_buffer_end_access,
};

struct aura_buffer *aura_buffer_create(int width, int height)
{
    struct aura_buffer *ab;

    if (width < 1 || height < 1 || width > 16384 || height > 16384)
        return NULL;
    ab = calloc(1, sizeof(*ab));
    if (!ab)
        return NULL;
    ab->data = calloc((size_t)width * height, sizeof(AuraColor));
    if (!ab->data) {
        free(ab);
        return NULL;
    }
    ab->stride = (size_t)width * sizeof(AuraColor);
    wlr_buffer_init(&ab->base, &aura_buffer_impl, width, height);
    return ab;
}

void aura_buffer_drop(struct aura_buffer *ab)
{
    if (ab)
        wlr_buffer_drop(&ab->base);
}

void aura_scene_set_pixels(struct wlr_scene_buffer *node,
                           struct aura_buffer *ab)
{
    wlr_scene_buffer_set_buffer(node, &ab->base);
    aura_buffer_drop(ab);
}
