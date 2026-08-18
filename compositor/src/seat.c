/* Aura OS — aura-shell: input handling. GPL-3.0-or-later.
 *
 * Pointer: focus + traffic lights + Dock interactions + interactive
 * move/resize. Keyboard: XKB keymap and the Aura key bindings —
 *   Super+Space      Aura Search (Spotlight equivalent)
 *   Super+Up         Overview (Mission Control equivalent)
 *   Ctrl+Left/Right  switch spaces
 *   Ctrl+Q           close the focused window
 *   Super+L          lock (login screen)
 *   Esc              dismiss overlays
 */
#include "server.h"
#include "seat.h"

#include <stdio.h>
#include <stdlib.h>

#include <wlr/types/wlr_input_device.h>
#include <wlr/types/wlr_pointer.h>
#include <wlr/types/wlr_seat.h>
#include <xkbcommon/xkbcommon.h>

#include "ui.h"
#include "wm.h"
#include "tokens.h"

struct aura_kbd {
    struct aura_server *server;
    struct wlr_keyboard *keyboard;
    struct wl_listener key, modifiers, destroy;
};

static struct aura_kbd *kbd_from_listener(struct wl_listener *l);

/* ------------------------------------------------------------------ */
/* pointer                                                             */
/* ------------------------------------------------------------------ */

static struct wlr_surface *surface_at(struct aura_server *server, double x,
                                      double y, double *sx, double *sy)
{
    struct wlr_scene_node *node =
        wlr_scene_node_at(&server->scene->tree.node, x, y, sx, sy);
    struct wlr_scene_buffer *buf;
    if (!node || node->type != WLR_SCENE_NODE_BUFFER)
        return NULL;
    buf = wlr_scene_buffer_from_node(node);
    return wlr_scene_surface_try_from_buffer(buf) ?
        wlr_scene_surface_try_from_buffer(buf)->surface : NULL;
}

static void process_move(struct aura_server *server)
{
    struct aura_view *win = server->grabbed;
    AuraWindow *w;

    if (!win || !win->toplevel)
        return;
    w = win->wmwin;
    if (server->grab_w) { /* resize */
        int nw = server->grab_w + (int)(server->cursor->x - server->grab_x);
        int nh = server->grab_h + (int)(server->cursor->y - server->grab_y);
        wm_resize(server->wm, w, nw, nh);
        if (win->toplevel)
            wlr_xdg_toplevel_set_size(win->toplevel, w->width,
                                      w->height - AURA_WINDOW_TITLEBAR_HEIGHT);
    } else { /* move */
        wm_move(server->wm, w, (int)(server->cursor->x - server->grab_ox),
                (int)(server->cursor->y - server->grab_oy));
    }
    wlr_scene_node_set_position(&win->tree->node, w->x, w->y);
    ui_window_update(win);
}

static void cursor_motion(struct wl_listener *listener, void *data)
{
    struct aura_server *server = wl_container_of(listener, server, cursor_motion);
    struct wlr_pointer_motion_event *ev = data;
    double sx, sy;
    struct wlr_surface *surface;

    wlr_cursor_move(server->cursor, &ev->pointer->base,
                    ev->delta_x, ev->delta_y);
    if (server->grabbed) {
        process_move(server);
        return;
    }
    surface = surface_at(server, server->cursor->x, server->cursor->y,
                         &sx, &sy);
    if (surface)
        wlr_seat_pointer_notify_motion(server->seat, ev->time_msec, sx, sy);
    ui_pointer_motion(server->ui, server->cursor->x, server->cursor->y);
}

static void cursor_motion_absolute(struct wl_listener *listener, void *data)
{
    struct aura_server *server =
        wl_container_of(listener, server, cursor_motion_absolute);
    struct wlr_pointer_motion_absolute_event *ev = data;
    double lx, ly, sx, sy;
    struct wlr_surface *surface;

    wlr_cursor_warp_absolute(server->cursor, &ev->pointer->base,
                             ev->x, ev->y);
    if (server->grabbed) {
        process_move(server);
        return;
    }
    wlr_cursor_absolute_to_layout_coords(server->cursor, &ev->pointer->base,
                                         ev->x, ev->y, &lx, &ly);
    surface = surface_at(server, lx, ly, &sx, &sy);
    if (surface)
        wlr_seat_pointer_notify_motion(server->seat, ev->time_msec, sx, sy);
    ui_pointer_motion(server->ui, lx, ly);
}

static void cursor_button(struct wl_listener *listener, void *data)
{
    struct aura_server *server = wl_container_of(listener, server, cursor_button);
    struct wlr_pointer_button_event *ev = data;
    AuraWindow *w;
    struct aura_view *win;
    double sx, sy;
    struct wlr_surface *surface;

    if (ev->state != WLR_BUTTON_PRESSED)
        return;

    /* login screen swallows all clicks */
    if (ui_login_active(server->ui))
        return;

    /* search overlay: click dismisses */
    if (ui_overlay_active(server->ui)) {
        ui_toggle_overlay(server->ui);
        return;
    }

    /* dock tiles: restore minimized / focus */
    w = ui_dock_hit(server->ui, server->cursor->x, server->cursor->y);
    if (w) {
        if (w->minimized) {
            wm_restore(server->wm, w);
            win = NULL;
            wl_list_for_each(win, &server->windows, link)
                if (win->wmwin == w)
                    break;
            if (win)
                ui_window_sync(win);
        }
        aura_window_focus(server, win ? win : NULL);
        ui_render_global(server->ui);
        return;
    }

    /* window chrome: traffic lights first, then focus */
    w = wm_window_at(server->wm, (int)server->cursor->x,
                     (int)server->cursor->y);
    if (w) {
        int ly = (int)server->cursor->y - w->y;
        if (ly >= 0 && ly <= AURA_WINDOW_TITLEBAR_HEIGHT) {
            AuraTrafficLight tl = wm_traffic_light_at(
                w, (int)server->cursor->x - w->x, ly,
                AURA_WINDOW_TITLEBAR_HEIGHT,
                AURA_WINDOW_TRAFFIC_DIAMETER,
                AURA_WINDOW_TRAFFIC_GAP,
                AURA_WINDOW_TRAFFIC_MARGIN_LEFT);
            win = NULL;
            wl_list_for_each(win, &server->windows, link)
                if (win->wmwin == w)
                    break;
            if (win && win->toplevel) {
                switch (tl) {
                case AURA_TL_CLOSE:
                    aura_window_close(win);
                    return;
                case AURA_TL_MINIMIZE:
                    wm_minimize(server->wm, w);
                    ui_window_sync(win);
                    ui_render_global(server->ui);
                    return;
                case AURA_TL_ZOOM: {
                    int uw, uh;
                    ui_output_size(server->ui, &uw, &uh);
                    wm_zoom_toggle(server->wm, w, uw, uh, AURA_BAR_HEIGHT);
                    wlr_scene_node_set_position(&win->tree->node, w->x, w->y);
                    ui_window_update(win);
                    return;
                }
                default:
                    break;
                }
            }
        }
        win = NULL;
        wl_list_for_each(win, &server->windows, link)
            if (win->wmwin == w)
                break;
        aura_window_focus(server, win);
        /* drag-to-move from the title bar */
        if (ly >= 0 && ly <= AURA_WINDOW_TITLEBAR_HEIGHT) {
            server->grabbed = win;
            server->grab_x = server->cursor->x;
            server->grab_y = server->cursor->y;
            server->grab_ox = server->cursor->x - w->x;
            server->grab_oy = server->cursor->y - w->y;
        }
        return;
    }

    /* plain surface click */
    surface = surface_at(server, server->cursor->x, server->cursor->y,
                         &sx, &sy);
    if (surface) {
        wlr_seat_pointer_notify_enter(server->seat, surface, sx, sy);
        wlr_seat_pointer_notify_button(server->seat, ev->time_msec,
                                       ev->button, WLR_BUTTON_PRESSED);
    }
}

static void cursor_axis(struct wl_listener *listener, void *data)
{
    struct aura_server *server = wl_container_of(listener, server, cursor_axis);
    struct wlr_pointer_axis_event *ev = data;
    double sx, sy;
    struct wlr_surface *surface;

    surface = surface_at(server, server->cursor->x, server->cursor->y,
                         &sx, &sy);
    if (surface)
        wlr_seat_pointer_notify_axis(server->seat, ev->time_msec,
                                     ev->orientation, ev->delta,
                                     ev->delta_discrete, ev->source,
                                     ev->relative_direction);
}

/* ------------------------------------------------------------------ */
/* keyboard                                                            */
/* ------------------------------------------------------------------ */

static void keyboard_key(struct wl_listener *listener, void *data)
{
    struct aura_kbd *kbd = wl_container_of(listener, kbd, key);
    struct aura_server *server = kbd->server;
    struct wlr_keyboard_key_event *ev = data;
    struct wlr_keyboard *keyboard = kbd->keyboard;
    const xkb_keysym_t *syms;
    int nsyms, i;
    bool handled = false;
    bool pressed = ev->state == WL_KEYBOARD_KEY_STATE_PRESSED;
    uint32_t mods = wlr_keyboard_get_modifiers(keyboard);

    nsyms = xkb_state_key_get_syms(keyboard->xkb_state,
                                   ev->keycode + 8, &syms);

    if (pressed && ui_login_active(server->ui)) {
        for (i = 0; i < nsyms; i++) {
            if (syms[i] == XKB_KEY_Return) {
                ui_login_enter(server->ui);
                handled = true;
            } else if (syms[i] == XKB_KEY_BackSpace) {
                ui_login_backspace(server->ui);
                handled = true;
            } else if (syms[i] >= 0x20 && syms[i] <= 0x7e) {
                ui_login_key(server->ui, (char)syms[i]);
                handled = true;
            }
        }
        if (handled)
            return;
    }

    if (pressed && ui_overlay_active(server->ui)) {
        for (i = 0; i < nsyms; i++) {
            if (syms[i] == XKB_KEY_Escape || syms[i] == XKB_KEY_Return) {
                ui_toggle_overlay(server->ui);
                handled = true;
            } else if (syms[i] == XKB_KEY_BackSpace) {
                ui_overlay_key(server->ui, '\b');
                handled = true;
            } else if (syms[i] >= 0x20 && syms[i] <= 0x7e) {
                ui_overlay_key(server->ui, (char)syms[i]);
                handled = true;
            }
        }
        if (handled)
            return;
    }

    if (pressed) {
        for (i = 0; i < nsyms; i++) {
            xkb_keysym_t sym = syms[i];
            if ((mods & WLR_MODIFIER_LOGO) && sym == XKB_KEY_space) {
                ui_toggle_overlay(server->ui);
                handled = true;
            } else if ((mods & WLR_MODIFIER_LOGO) && sym == XKB_KEY_Up) {
                ui_overview_toggle(server);
                handled = true;
            } else if ((mods & WLR_MODIFIER_CTRL) && sym == XKB_KEY_Left) {
                wm_space_switch(server->wm, -1);
                ui_spaces_changed(server);
                handled = true;
            } else if ((mods & WLR_MODIFIER_CTRL) && sym == XKB_KEY_Right) {
                wm_space_switch(server->wm, 1);
                ui_spaces_changed(server);
                handled = true;
            } else if ((mods & WLR_MODIFIER_CTRL) && sym == XKB_KEY_q) {
                AuraWindow *f = wm_focused(server->wm);
                struct aura_view *win = NULL;
                if (f)
                    wl_list_for_each(win, &server->windows, link)
                        if (win->wmwin == f)
                            break;
                if (win)
                    aura_window_close(win);
                handled = true;
            } else if ((mods & WLR_MODIFIER_LOGO) && sym == XKB_KEY_l) {
                ui_show_login(server->ui, true);
                handled = true;
            } else if (syms[i] == XKB_KEY_Escape &&
                       ui_overview_active(server->ui)) {
                ui_overview_toggle(server);
                handled = true;
            }
        }
    }

    if (!handled)
        wlr_seat_keyboard_notify_key(server->seat, ev->time_msec,
                                     ev->keycode, ev->state);
}

static void keyboard_modifiers(struct wl_listener *listener, void *data)
{
    struct aura_kbd *kbd = wl_container_of(listener, kbd, modifiers);
    wlr_seat_keyboard_notify_modifiers(kbd->server->seat,
                                       &kbd->keyboard->modifiers);
}

static void keyboard_destroy(struct wl_listener *listener, void *data)
{
    struct aura_kbd *kbd = wl_container_of(listener, kbd, destroy);
    free(kbd);
}

void seat_add_keyboard(struct aura_server *server, struct wlr_keyboard *keyboard)
{
    struct aura_kbd *kbd = calloc(1, sizeof(*kbd));
    struct xkb_context *ctx;
    struct xkb_keymap *keymap;

    kbd->server = server;
    kbd->keyboard = keyboard;

    ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (ctx) {
        struct xkb_rule_names rules = { 0 };
        rules.layout = "us";
        keymap = xkb_keymap_new_from_names(ctx, &rules,
                                           XKB_KEYMAP_COMPILE_NO_FLAGS);
        if (keymap) {
            wlr_keyboard_set_keymap(keyboard, keymap);
            xkb_keymap_unref(keymap);
        }
        xkb_context_unref(ctx);
    }
    wlr_keyboard_set_repeat_info(keyboard, 25, 600);

    kbd->key.notify = keyboard_key;
    wl_signal_add(&keyboard->events.key, &kbd->key);
    kbd->modifiers.notify = keyboard_modifiers;
    wl_signal_add(&keyboard->events.modifiers, &kbd->modifiers);
    kbd->destroy.notify = keyboard_destroy;
    wl_signal_add(&keyboard->base.events.destroy, &kbd->destroy);

    wlr_seat_set_keyboard(server->seat, keyboard);
}

void seat_init(struct aura_server *server)
{
    server->seat = wlr_seat_create(server->display, "seat0");
    server->cursor = wlr_cursor_create();
    wlr_cursor_attach_output_layout(server->cursor, server->output_layout);
    server->cursor_mgr = wlr_xcursor_manager_create(NULL, 24);
    wlr_xcursor_manager_load(server->cursor_mgr, 1);

    server->cursor_motion.notify = cursor_motion;
    wl_signal_add(&server->cursor->events.motion, &server->cursor_motion);
    server->cursor_motion_absolute.notify = cursor_motion_absolute;
    wl_signal_add(&server->cursor->events.motion_absolute,
                  &server->cursor_motion_absolute);
    server->cursor_button.notify = cursor_button;
    wl_signal_add(&server->cursor->events.button, &server->cursor_button);
    server->cursor_axis.notify = cursor_axis;
    wl_signal_add(&server->cursor->events.axis, &server->cursor_axis);
}
