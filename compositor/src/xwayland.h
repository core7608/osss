/* Aura OS -- aura-shell: XWayland integration header. GPL-3.0-or-later. */
#ifndef AURA_XWAYLAND_H
#define AURA_XWAYLAND_H

#include <stdbool.h>
#include <wlr/xwayland.h>

struct aura_server;
struct aura_xw_view {
    struct wl_list link;
    struct aura_server *server;
    struct wlr_xwayland_surface *xw;
    struct wlr_scene_tree *tree;
    struct wlr_scene_buffer *shadow;
    struct wlr_scene_tree *deco_tree;
    struct wlr_scene_buffer *deco_bufr;
    AuraWindow *wmwin;
    struct wl_listener map, unmap, destroy;
    struct wl_listener set_title, set_class;
};

bool xwayland_init(struct aura_server *server);
void xwayland_fini(struct aura_server *server);

#endif
