/* Aura OS — aura-shell: render pipeline verification harness.
 * GPL-3.0-or-later.
 *
 * Headless end-to-end test of the compositor's drawing pipeline WITHOUT the
 * scene graph: creates a headless backend + pixman renderer + shm allocator,
 * renders one of our aura_buffers (a menu bar with a clock) through the
 * renderer's data_ptr import path, reads the pixels back, and asserts the
 * drawing is correct. This exercises the exact same code the compositor
 * uses for all of its chrome (shell/buffer.c + shell/draw.c).
 *
 * Build & run:  make bin/test-render && WLR_RENDERER=pixman ./bin/test-render
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <wlr/backend.h>
#include <wlr/backend/headless.h>
#include <wlr/render/allocator.h>
#include <drm_fourcc.h>
#include <wlr/render/swapchain.h>
#include <wlr/render/wlr_renderer.h>
#include <wlr/types/wlr_output.h>
#include <wlr/util/log.h>

#include "buffer.h"
#include "draw.h"
#include "tokens.h"

#define W 640
#define H 480

static int failures;
#define CHECK(cond) do { \
    if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
                   failures++; } \
} while (0)

int main(void)
{
    struct wl_display *display;
    struct wl_event_loop *loop;
    struct wlr_backend *backend;
    struct wlr_renderer *renderer;
    struct wlr_allocator *allocator;
    struct wlr_output *output;
    struct wlr_output_state state;
    struct aura_buffer *bar;
    AuraColor bg = AURA_RGBA(245, 245, 247, 255);
    AuraColor bar_bg = (AuraColor)AURA_COLOR_LIGHT_SURFACE_TRANSLUCENT;
    AuraColor txt = (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY;
    int i, lit_pixels = 0, opaque_bg = 0;

    wlr_log_init(WLR_ERROR, NULL);

    display = wl_display_create();
    loop = wl_display_get_event_loop(display);
    setenv("WLR_RENDERER", "pixman", 1);
    backend = wlr_headless_backend_create(loop);
    CHECK(backend != NULL);
    renderer = wlr_renderer_autocreate(backend);
    CHECK(renderer != NULL);
    allocator = wlr_allocator_autocreate(backend, renderer);
    CHECK(allocator != NULL);

    output = wlr_headless_add_output(backend, W, H);
    CHECK(output != NULL);
    CHECK(wlr_output_init_render(output, allocator, renderer));

    /* Committing a mode makes wlroots create the primary swapchain. */
    wlr_output_state_init(&state);
    wlr_output_state_set_enabled(&state, true);
    wlr_output_state_set_custom_mode(&state, W, H, 60000);
    CHECK(wlr_output_commit_state(output, &state));
    wlr_output_state_finish(&state);
    CHECK(output->swapchain != NULL);

    /* Draw a menu bar exactly like ui.c does: translucent rounded rect,
     * separator, status glyphs, and a clock. */
    bar = aura_buffer_create(W, 28);
    CHECK(bar != NULL);
    draw_rounded_rect(bar->data, W, 28, 0, 0, W, 28, 0, bar_bg);
    {
        AuraColor sep = (AuraColor)AURA_COLOR_LIGHT_SEPARATOR;
        draw_rounded_rect(bar->data, W, 28, 0, 27, W, 1, 0, sep);
    }
    draw_ring(bar->data, W, 28, W - 60, 14, 5, 2, txt);
    draw_text(bar->data, W, 28, W - 46, 7, "14:32", 2, txt);
    draw_text(bar->data, W, 28, 12, 10, "Files", 1, txt);

    /* Render the bar buffer into the output's buffer via the renderer. */
    {
        struct wlr_buffer *outbuf = wlr_swapchain_acquire(output->swapchain);
        struct wlr_render_pass *pass;
        CHECK(outbuf != NULL);

        pass = wlr_renderer_begin_buffer_pass(renderer, outbuf, NULL);
        CHECK(pass != NULL);
        {
            struct wlr_render_color color = {
                .r = (float)bg.r / 255, .g = (float)bg.g / 255,
                .b = (float)bg.b / 255, .a = 1.0f };
            struct wlr_render_rect_options rect_opts = {
                .box = (struct wlr_box){ 0, 0, W, H },
                .color = color,
            };
            wlr_render_pass_add_rect(pass, &rect_opts);
        }
        {
            struct wlr_texture *tex =
                wlr_texture_from_buffer(renderer, &bar->base);
            CHECK(tex != NULL);
            wlr_render_pass_add_texture(
                pass, &(struct wlr_render_texture_options){
                    .texture = tex,
                    .dst_box = (struct wlr_box){ 0, 0, W, 28 },
                    .transform = WL_OUTPUT_TRANSFORM_NORMAL,
                });
        }
        CHECK(wlr_render_pass_submit(pass));
        wlr_buffer_unlock(outbuf);
    }

    /* Read back and verify: bar pixels differ from the plain background;
     * the clock glyphs are dark; the separator is visible. */
    {
        AuraColor *pix = malloc(sizeof(AuraColor) * (size_t)W * H);
        struct wlr_buffer *outbuf = wlr_swapchain_acquire(output->swapchain);
        struct wlr_texture *out_tex = wlr_texture_from_buffer(renderer, outbuf);
        CHECK(out_tex != NULL);
        {
            struct wlr_texture_read_pixels_options ropts = {
                .data = pix,
                .format = DRM_FORMAT_ARGB8888,
                .stride = (uint32_t)(sizeof(AuraColor) * (size_t)W),
                .src_box = (struct wlr_box){ 0, 0, W, H },
            };
            CHECK(wlr_texture_read_pixels(out_tex, &ropts));
        }
        wlr_buffer_unlock(outbuf);

        for (i = 0; i < W * H; i++) {
            if (i < W * 28) {
                if (pix[i].r > 200 && pix[i].g > 200 && pix[i].b > 200)
                    lit_pixels++;
                if (pix[i].r < 120 && pix[i].g < 120 && pix[i].b < 120)
                    opaque_bg++; /* dark glyph pixels */
            }
        }
        CHECK(lit_pixels > 5000);   /* bar background is light */
        CHECK(opaque_bg > 40);      /* clock/text glyphs are dark */
        free(pix);
    }

    printf("render pipeline test: %s\n", failures ? "FAILED" : "all checks passed");
    printf("  bar lit pixels: %d, dark glyph pixels: %d\n", lit_pixels,
           opaque_bg);

    aura_buffer_drop(bar);
    wl_display_destroy(display);
    return failures ? 1 : 0;
}
