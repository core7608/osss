/* Aura OS — aura-shell: server core. GPL-3.0-or-later.
 *
 * Backend, renderer, allocator, scene graph, outputs, input devices and the
 * shell protocols (xdg-shell, xdg-decoration [server-side], session-lock).
 * All chrome is drawn by the compositor itself (see ui.c) — no clients are
 * needed for the menu bar, Dock, login screen or window decorations.
 */
#include "server.h"

#include <stdio.h>
#include <stdlib.h>

#include <wlr/types/wlr_data_device.h>
#include <wlr/types/wlr_input_device.h>
#include <wlr/types/wlr_keyboard.h>
#include <wlr/types/wlr_pointer.h>
#include <wlr/types/wlr_screencopy_v1.h>
#include <drm_fourcc.h>
#include <wlr/render/swapchain.h>
#include <wlr/types/wlr_text_input_v3.h>
#include <wlr/types/wlr_xdg_output_v1.h>
#include <wlr/util/log.h>

#include "seat.h"
#include "xdg.h"
#include "xwayland.h"

static struct aura_server *g_server;

static void output_frame(struct wl_listener *listener, void *data)
{
    struct wlr_output *output = data;
    struct wlr_scene_output *scene_output;
    struct wlr_scene_output_state_options opts = { 0 };
    (void)listener;

    static int frames;
    if (!g_server || !output->enabled)
        return;
    scene_output = wlr_scene_get_scene_output(g_server->scene, output);
    if (!scene_output)
        return;
    wlr_scene_output_commit(scene_output, &opts);
    if ((++frames % 60) == 1)
        fprintf(stderr, "aura-shell: 60 frames committed\n");
}

struct output_handlers {
    struct wl_listener frame;
    struct wl_listener destroy;
};

static void output_destroy(struct wl_listener *listener, void *data)
{
    struct output_handlers *handlers =
        wl_container_of(listener, handlers, destroy);
    (void)data;
    wl_list_remove(&handlers->frame.link);
    wl_list_remove(&handlers->destroy.link);
    free(handlers);
}

static void new_output(struct wl_listener *listener, void *data)
{
    struct aura_server *server =
        wl_container_of(listener, server, new_output);
    struct wlr_output *output = data;
    struct wlr_output_layout_output *lo;
    struct wlr_scene_output *scene_output;
    struct output_handlers *handlers;

    /* Headless (and other modeless) outputs need a mode before they can
     * produce frames; real outputs carry theirs from the backend. */
    if (output->width == 0 || output->height == 0) {
        struct wlr_output_state state;
        wlr_output_state_init(&state);
        wlr_output_state_set_enabled(&state, true);
        wlr_output_state_set_custom_mode(&state, 1280, 800, 60000);
        wlr_output_commit_state(output, &state);
        wlr_output_state_finish(&state);
    }

    wlr_output_init_render(output, server->allocator, server->renderer);
    wlr_output_create_global(output, server->display);

    scene_output = wlr_scene_output_create(server->scene, output);
    lo = wlr_output_layout_add_auto(server->output_layout, output);
    wlr_scene_output_layout_add_output(server->scene_output_layout, lo,
                                       scene_output);

    handlers = calloc(1, sizeof(*handlers));
    handlers->frame.notify = output_frame;
    wl_signal_add(&output->events.frame, &handlers->frame);
    handlers->destroy.notify = output_destroy;
    wl_signal_add(&output->events.destroy, &handlers->destroy);

    ui_output_ready(server->ui, output);
    /* Kick the render loop: the headless backend only emits frame events
     * after a commit (there is no vblank to wait for), so perform the
     * first commit here; every later frame re-arms itself via output_frame.
     */
    {
        struct wlr_scene_output_state_options opts = { 0 };
        wlr_scene_output_commit(scene_output, &opts);
    }
}

static void new_input(struct wl_listener *listener, void *data)
{
    struct aura_server *server =
        wl_container_of(listener, server, new_input);
    struct wlr_input_device *device = data;
    uint32_t caps = 0;

    switch (device->type) {
    case WLR_INPUT_DEVICE_KEYBOARD:
        seat_add_keyboard(server, wlr_keyboard_from_input_device(device));
        caps |= WL_SEAT_CAPABILITY_KEYBOARD;
        break;
    case WLR_INPUT_DEVICE_POINTER:
        wlr_cursor_attach_input_device(server->cursor, device);
        caps |= WL_SEAT_CAPABILITY_POINTER;
        break;
    default:
        break;
    }
    if (caps)
        wlr_seat_set_capabilities(server->seat, caps);
}

bool server_init(struct aura_server *server, bool show_login)
{
    memset(server, 0, sizeof(*server));
    g_server = server;

    server->display = wl_display_create();
    if (!server->display)
        return false;
    server->event_loop = wl_display_get_event_loop(server->display);
    if (!wl_display_add_socket_auto(server->display)) {
        fprintf(stderr, "aura-shell: failed to create display socket\n");
        return false;
    }

    server->backend = wlr_backend_autocreate(server->event_loop, NULL);
    if (!server->backend) {
        fprintf(stderr, "aura-shell: failed to create backend "
                "(try WLR_BACKENDS=headless for testing)\n");
        return false;
    }

    server->renderer = wlr_renderer_autocreate(server->backend);
    if (!server->renderer) {
        fprintf(stderr, "aura-shell: failed to create renderer\n");
        return false;
    }
    wlr_renderer_init_wl_display(server->renderer, server->display);

    server->allocator = wlr_allocator_autocreate(server->backend,
                                                 server->renderer);

    server->compositor = wlr_compositor_create(server->display, 6, server->renderer);
    wlr_data_device_manager_create(server->display);
    wlr_text_input_manager_v3_create(server->display);

    server->output_layout = wlr_output_layout_create(server->display);
    wlr_xdg_output_manager_v1_create(server->display, server->output_layout);

    server->scene = wlr_scene_create();
    server->scene_output_layout = wlr_scene_attach_output_layout(
        server->scene, server->output_layout);

    server->xdg_shell = wlr_xdg_shell_create(server->display, 6);
    server->deco_manager = wlr_xdg_decoration_manager_v1_create(
        server->display);
    server->session_lock_manager = wlr_session_lock_manager_v1_create(
        server->display);
    wlr_screencopy_manager_v1_create(server->display);

    server->wm = wm_create(3);
    server->ui = ui_create(server);
    if (!server->ui)
        return false;

    server->windows_tree = wlr_scene_tree_create(&server->scene->tree);
    wl_list_init(&server->windows);

    server->new_output.notify = new_output;
    wl_signal_add(&server->backend->events.new_output,
                  &server->new_output);
    server->new_input.notify = new_input;
    wl_signal_add(&server->backend->events.new_input, &server->new_input);

    if (!wlr_backend_start(server->backend)) {
        fprintf(stderr, "aura-shell: failed to start backend\n");
        return false;
    }

    seat_init(server);
    xdg_init(server);

    /* XWayland (optional: silent failure if no XWayland binary) */
    if (!xwayland_init(server)) {
        wlr_log(WLR_INFO, "aura-shell: continuing without XWayland");
    }

    ui_show_login(server->ui, show_login);
    return true;
}

void server_fini(struct aura_server *server)
{
    if (!server->display)
        return;
    wl_list_remove(&server->new_output.link);
    wl_list_remove(&server->new_input.link);
    wl_list_remove(&server->new_xdg_surface.link);
    wl_list_remove(&server->new_deco.link);
    wl_list_remove(&server->cursor_motion.link);
    wl_list_remove(&server->cursor_motion_absolute.link);
    wl_list_remove(&server->cursor_button.link);
    wl_list_remove(&server->cursor_axis.link);
    xwayland_fini(server);
    ui_destroy(server->ui);
    wm_destroy(server->wm);
    wl_display_destroy_clients(server->display);
    wl_display_destroy(server->display);
    memset(server, 0, sizeof(*server));
}

void server_run(struct aura_server *server)
{
    wlr_log(WLR_INFO, "aura-shell: running (Aura OS compositor)");
    wl_display_run(server->display);
}
