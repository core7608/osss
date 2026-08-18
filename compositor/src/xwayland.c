/* Aura OS -- aura-shell: XWayland integration. GPL-3.0-or-later.
 *
 * Manages the embedded XWayland server, mapping X11 windows into the
 * wlroots scene graph with Aura-style chrome. Every X11 window gets
 * the same server-side decoration as native xdg-shell toplevels.
 */
#include "server.h"
#include "xwayland.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include <wlr/xwayland.h>
#include <xcb/xproto.h>

#include "ui.h"
#include "tokens.h"

/* ------------------------------------------------------------------ */
/* XWayland surface handling                                           */
/* ------------------------------------------------------------------ */

static void xw_map(struct wl_listener *listener, void *data)
{
    struct aura_xw_view *xwv = wl_container_of(listener, xwv, map);
    struct aura_server *server = xwv->server;
    (void)data;

    xwv->wmwin->mapped = true;
    xwv->wmwin->mapped = true;
    fprintf(stderr, "aura-shell: X11 window mapped (%s)\n",
            xwv->xw->title ? xwv->xw->title : "untitled");

    static int cascade = 0;
    int n = cascade++ % 6;
    xwv->wmwin->x = 128 + n * 36;
    xwv->wmwin->y = 128 + n * 36 + AURA_BAR_HEIGHT;
    wlr_scene_node_set_position(&xwv->tree->node, xwv->wmwin->x, xwv->wmwin->y);

    aura_window_focus(server, (struct aura_view *)xwv);
    ui_window_update((struct aura_view *)xwv);
    ui_window_sync((struct aura_view *)xwv);
    ui_render_global(server->ui);
}

static void xw_unmap(struct wl_listener *listener, void *data)
{
    struct aura_xw_view *xwv = wl_container_of(listener, xwv, unmap);
    (void)data;
    xwv->wmwin->mapped = false;
    xwv->wmwin->mapped = false;
    ui_window_sync((struct aura_view *)xwv);
    ui_render_global(xwv->server->ui);
}

static void xw_destroy(struct wl_listener *listener, void *data)
{
    struct aura_xw_view *xwv = wl_container_of(listener, xwv, destroy);
    struct aura_server *server = xwv->server;
    (void)data;

    AuraWindow *focused = wm_focused(server->wm);

    wl_list_remove(&xwv->destroy.link);
    wl_list_remove(&xwv->map.lnk);
    wl_list_remove(&xwv->unmap.link);
    wl_list_remove(&xwv->set_title.link);
    wl_list_remove(&xwv->set_class.link);

    wlr_scene_node_destroy(&xwv->tree->node);
    wm_remove(server->wm, xwv->wmwin);
    wl_list_remove(&xwv->link);
    free(xwv->wmwin->title);
    free(xwv->wmwin->app_id);
    free(xwv->wmwin);
    if (focused == xwv->wmwin)
        aura_indow_focus(server, window_from_first_stack(server));
    else
        ui_render_global(server->ui);
    free(xwv);
}

static void xw_set_title(struct wl_listener *listener, void *data)
{
    struct aura_xw_view *xwv = wl_container_of(listener, xwv, set_title);
    (void)data;
    free(xwv->wmwin->title);
    xwv->wmwin->title = strdup(xwv->xw->title ? xwv->xw->title : "");
    if (wm_focused(xwv->server->wm) == xwv->wmwin)
        ui_focus_changed(xwv->server);
    else
        ui_window_update((struct aura_view *)xwv);
}

static void xw_set_class(struct wl_listener *listener, void *data)
{
    struct aura_xw_view *xwv = wl_container_of(listener, xwv, set_class);
    (void)data;
    free(xwv->wmwin->app_id);
    xwv->wmwin->app_id = strdup(xwv->xw->class ? xwv->xw->class : "");
    if (wm_focused(xwv->server->wm) == xwv->wmwin)
        ui_focus_changed(xwv->server);    else
        ui_window_update((struct aura_view *)xwv);}

/* ------------------------------------------------------------------ */
/* XWayland init                                                       */
/* ------------------------------------------------------------------ */

static struct aura_xw_view *xw_view_create(struct aura_server *server,
                                             struct wlr_xwayland_surface *xw_surface)
{
    struct aura_xw_view *xwv = calloc(1, sizeof(*xwv));

    xwv->server = server;
    xwv->xw = xw_surface;
    xwv->wmwin = wm_add(server->wm);
    xwv->wmwin->handle = (void *)xw_surface;
    xwv->wmwin->title = strdup(xw_surface->title ? xw_surface->title : "");
    xwv->wmwin->app_id = strdup(xw_surface->class ? xw_surface->class : "");

    xwv->tree = wlr_scene_tree_create(server->windows_tree);
    xwv->shadow = wlr_scene_buffer_create(xwv->tree, NULL);
    xwv->deco_tree = wlr_scene_tree_create(xwv->tree);
    xwv->deco_bufr = wlr_scene_buffer_create(xwv->deco_tree, NULL);

    /* Attach the X11 surface to the scene tree */
    struct wlr_scene_node *xw_node =
        wlr_scene_xwayland_surface_create(xwv->tree, xw_surface);
    wlr_scene_node_set_position(xw_node, 0, AURA_WINDOW_TITLEBAR_HEIGHT);

    xwv->map.notify = xw_map;
    wl_signal_add(&xw_surface->events.map, &xwv->map);
    xwv->unmap.notify = xw_unmap;
    wl_signal_add(&xw_surface->events.unmap, &xwv->unmap);
    xwv->destroy.notify = xw_destroy;
    wl_signal_add(&xw_surface->events.destroy, &xwv->destroy);
    xwv->set_title.notify = xw_set_title;
    wl_signal_add(&xw_surface->events.set_title, &xwv->set_title);
    xwv->set_class.notify = xw_set_class;
    wl_signal_add(&xw_surface->events.set_class, &xwv->set_class);

    wl_list_insert(&server->windows, &xwv->link);
    return xwv;
}

static void xw_new_surface(struct wl_listener *listener, void *data)
{
    struct aura_server *server =
        wl_container_of(listener, server, xw_new_surface);
    struct wlr_xwayland_surface *xw_surface = data;

    if (xw_surface->override_redirect)
        return;

    xw_view_create(server, xw_surface);
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

bool xwayland_init(struct aura_server *server)
{
    server->xwayland = wlr_xwayland_create(server->display,
                                            server->compositor,
                                            false);
    if (!server->xwayland) {
        fprintf(stderr, "aura-shell: XWayland init failed\n");
        return false;
    }

    wlr_xwayland_set_display_number(server->xwayland, 0);

    server->xw_new_surface.notify = xw_new_surface;
    w_signal_add(&server->xwayland->events.new_surface,
                  &server->xw_new_surface);

    wlr_log(WLR_INFO, "aura-shell: XWayland ready (:0)");
    return true;
}

void xwayland_fini(struct aura_server *server)
{
    if (!server->xwayland)
        return;
    wl_list_remove(&server->xw_new_surface.link);
    wlr_xwayland_destroy(server->xwayland);
    server->xwayland = NULL;
}
