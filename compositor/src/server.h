/* Aura OS — aura-shell: server state. GPL-3.0-or-later. */
#ifndef AURA_SERVER_H
#define AURA_SERVER_H

#include <wayland-server-core.h>
#include <wlr/backend.h>
#include <wlr/render/allocator.h>
#include <wlr/render/wlr_renderer.h>
#include <wlr/types/wlr_compositor.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/types/wlr_scene.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_session_lock_v1.h>
#include <wlr/types/wlr_xcursor_manager.h>
#include <wlr/types/wlr_xdg_decoration_v1.h>
#include <wlr/types/wlr_xdg_shell.h>
#include <xkbcommon/xkbcommon.h>

#include "ui.h"
#include "wm.h"

struct aura_view;

struct aura_server {
    struct wl_display *display;
    struct wl_event_loop *event_loop;
    struct wlr_backend *backend;
    struct wlr_renderer *renderer;
    struct wlr_allocator *allocator;

    struct wlr_scene *scene;
    struct wlr_scene_output_layout *scene_output_layout;
    struct wlr_scene_tree *windows_tree;

    struct wlr_xdg_shell *xdg_shell;
    struct wlr_xdg_decoration_manager_v1 *deco_manager;
    struct wlr_session_lock_manager_v1 *session_lock_manager;

    struct wlr_seat *seat;
    struct wlr_cursor *cursor;
    struct wlr_xcursor_manager *cursor_mgr;
    struct wlr_output_layout *output_layout;

    AuraWm *wm;
    struct aura_ui *ui;

    /* interactive move/resize */
    struct aura_view *grabbed;
    double grab_x, grab_y;      /* pointer position */
    double grab_ox, grab_oy;    /* offset from window origin */
    int grab_w, grab_h;

    struct wl_list windows;     /* struct aura_view.link */

    struct wl_listener new_output;
    struct wl_listener new_input;
    struct wl_listener new_xdg_surface;
    struct wl_listener new_deco;
    struct wl_listener cursor_motion;
    struct wl_listener cursor_motion_absolute;
    struct wl_listener cursor_button;
    struct wl_listener cursor_axis;
};

struct aura_view {
    struct wl_list link;
    struct aura_server *server;
    struct wlr_xdg_toplevel *toplevel; /* NULL once destroyed */
    struct wlr_scene_tree *tree;
    struct wlr_scene_buffer *shadow;
    struct wlr_scene_tree *deco_tree;
    struct wlr_scene_buffer *deco_buf;
    AuraWindow *wmwin; /* wm state */

    struct wl_listener map, unmap, destroy, commit;
    struct wl_listener request_move, request_resize;
    struct wl_listener set_title, set_app_id;
    struct wl_listener tl_destroy;

    int deco_hover; /* 0 none, 1..3 traffic light index hovered */
};

bool server_init(struct aura_server *server, bool show_login);
void server_fini(struct aura_server *server);
void server_run(struct aura_server *server);

void aura_window_focus(struct aura_server *server, struct aura_view *win);
void aura_window_close(struct aura_view *win);
struct aura_view *window_from_first_stack(struct aura_server *server);

#endif
