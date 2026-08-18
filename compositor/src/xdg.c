/* Aura OS — aura-shell: xdg-shell + server-side decorations.
 * GPL-3.0-or-later.
 *
 * Floating window model: every toplevel gets an Aura title bar drawn by
 * the compositor (traffic lights on the left — server-side decoration
 * negotiated through xdg-decoration), a soft shadow, and its geometry is
 * managed by the wm core. Client content is composited below the title bar
 * inside the same window subtree.
 */
#include "server.h"
#include "xdg.h"

#include <stdlib.h>
#include <string.h>

#include "buffer.h"
#include "ui.h"
#include "tokens.h"

static void xdg_map(struct wl_listener *listener, void *data)
{
    struct aura_view *win = wl_container_of(listener, win, map);
    struct aura_server *server = win->server;
    static int cascade = 0;
    int n = cascade++ % 6;

    win->wmwin->mapped = true;
    fprintf(stderr, "aura-shell: window mapped\n");
    win->wmwin->x = 64 + n * 36;
    win->wmwin->y = 64 + n * 36 + AURA_BAR_HEIGHT;
    wlr_scene_node_set_position(&win->tree->node, win->wmwin->x,
                                win->wmwin->y);
    aura_window_focus(server, win);
    ui_window_update(win);
    ui_window_sync(win);
    ui_render_global(server->ui);
}

static void xdg_unmap(struct wl_listener *listener, void *data)
{
    struct aura_view *win = wl_container_of(listener, win, unmap);
    win->wmwin->mapped = false;
    ui_window_sync(win);
    ui_render_global(win->server->ui);
}

/* wlroots tears the toplevel down first and asserts that every toplevel
 * listener has been removed by the time toplevel->events.destroy was
 * emitted — so the window must be destroyed from THAT hook, not from the
 * xdg-surface destroy hook.
 */
static void xdg_toplevel_destroy(struct wl_listener *listener, void *data)
{
    struct aura_view *win = wl_container_of(listener, win, tl_destroy);
    struct aura_server *server = win->server;
    AuraWindow *focused;

    focused = wm_focused(server->wm);

    wl_list_remove(&win->tl_destroy.link);
    wl_list_remove(&win->map.link);
    wl_list_remove(&win->unmap.link);
    wl_list_remove(&win->destroy.link);
    wl_list_remove(&win->commit.link);
    wl_list_remove(&win->request_move.link);
    wl_list_remove(&win->request_resize.link);
    wl_list_remove(&win->set_title.link);
    wl_list_remove(&win->set_app_id.link);

    win->toplevel = NULL;
    if (server->grabbed == win)
        server->grabbed = NULL;
    wlr_scene_node_destroy(&win->tree->node);
    wm_remove(server->wm, win->wmwin);
    wl_list_remove(&win->link);
    if (focused == win->wmwin)
        aura_window_focus(server, window_from_first_stack(server));
    else
        ui_render_global(server->ui);
    free(win);
}

static void xdg_commit(struct wl_listener *listener, void *data)
{
    struct aura_view *win = wl_container_of(listener, win, commit);
    struct wlr_xdg_surface *xdg = win->toplevel->base;
    struct wlr_box geo = xdg->geometry;

    if (!win->wmwin->mapped)
        return;
    wm_resize(win->server->wm, win->wmwin, geo.width,
              geo.height + AURA_WINDOW_TITLEBAR_HEIGHT);

    if (!ui_overview_active(win->server->ui))
        wlr_scene_node_set_position(&win->tree->node, win->wmwin->x,
                                    win->wmwin->y);
    ui_window_update(win);
}

static void xdg_request_move(struct wl_listener *listener, void *data)
{
    struct aura_view *win = wl_container_of(listener, win, request_move);
    struct aura_server *server = win->server;
    if (win->wmwin->zoomed)
        return;
    server->grabbed = win;
    server->grab_x = server->cursor->x;
    server->grab_y = server->cursor->y;
    server->grab_ox = server->cursor->x - win->wmwin->x;
    server->grab_oy = server->cursor->y - win->wmwin->y;
}

static void xdg_request_resize(struct wl_listener *listener, void *data)
{
    struct aura_view *win = wl_container_of(listener, win, request_resize);
    struct aura_server *server = win->server;
    server->grabbed = win;
    server->grab_x = server->cursor->x;
    server->grab_y = server->cursor->y;
    server->grab_w = win->wmwin->width;
    server->grab_h = win->wmwin->height;
}

static void xdg_set_title(struct wl_listener *listener, void *data)
{
    struct aura_view *win = wl_container_of(listener, win, set_title);
    AuraWindow *w = win->wmwin;
    free(w->title);
    w->title = strdup(win->toplevel->title ? win->toplevel->title : "");
    if (wm_focused(win->server->wm) == w)
        ui_focus_changed(win->server);
    else
        ui_window_update(win);
}

static void xdg_set_app_id(struct wl_listener *listener, void *data)
{
    struct aura_view *win = wl_container_of(listener, win, set_app_id);
    AuraWindow *w = win->wmwin;
    free(w->app_id);
    w->app_id = strdup(win->toplevel->app_id ? win->toplevel->app_id : "");
    if (wm_focused(win->server->wm) == w)
        ui_focus_changed(win->server);
    else
        ui_window_update(win);
}

static struct aura_view *aura_window_create(
    struct aura_server *server, struct wlr_xdg_toplevel *toplevel)
{
    struct aura_view *win = calloc(1, sizeof(*win));

    win->server = server;
    win->toplevel = toplevel;
    win->wmwin = wm_add(server->wm);
    win->wmwin->handle = toplevel->base;

    win->tree = wlr_scene_tree_create(server->windows_tree);
    win->shadow = wlr_scene_buffer_create(win->tree, NULL);
    win->deco_tree = wlr_scene_tree_create(win->tree);
    win->deco_buf = wlr_scene_buffer_create(win->deco_tree, NULL);
    {
        struct wlr_scene_tree *surface_tree =
            wlr_scene_xdg_surface_create(win->tree, toplevel->base);
        wlr_scene_node_set_position(&surface_tree->node, 0,
                                    AURA_WINDOW_TITLEBAR_HEIGHT);
    }

    /* the initial configure: clients must receive one before mapping */
    wlr_xdg_surface_schedule_configure(toplevel->base);

    win->map.notify = xdg_map;
    wl_signal_add(&toplevel->base->surface->events.map, &win->map);
    win->unmap.notify = xdg_unmap;
    wl_signal_add(&toplevel->base->surface->events.unmap, &win->unmap);
    win->destroy.notify = xdg_toplevel_destroy; /* unused safety net */
    wl_signal_add(&toplevel->base->events.destroy, &win->destroy);
    win->tl_destroy.notify = xdg_toplevel_destroy;
    wl_signal_add(&toplevel->events.destroy, &win->tl_destroy);
    win->commit.notify = xdg_commit;
    wl_signal_add(&toplevel->base->surface->events.commit, &win->commit);
    win->request_move.notify = xdg_request_move;
    wl_signal_add(&toplevel->events.request_move, &win->request_move);
    win->request_resize.notify = xdg_request_resize;
    wl_signal_add(&toplevel->events.request_resize, &win->request_resize);
    win->set_title.notify = xdg_set_title;
    wl_signal_add(&toplevel->events.set_title, &win->set_title);
    win->set_app_id.notify = xdg_set_app_id;
    wl_signal_add(&toplevel->events.set_app_id, &win->set_app_id);

    wl_list_insert(&server->windows, &win->link);
    return win;
}

/* At xdg_wm_base.get_xdg_surface time the role is always NONE (the client
 * assigns it with get_toplevel/get_popup afterwards). We wait for the first
 * commit of the wl_surface — by then wlroots has set the role AND marked the
 * surface initialized, so we can create the window and send the initial
 * configure (which the client must receive before mapping).
 */
struct pending_surface {
    struct aura_server *server;
    struct wlr_xdg_surface *xdg;
    struct wl_listener commit;
    struct wl_listener destroy;
};

static void pending_commit(struct wl_listener *listener, void *data)
{
    struct pending_surface *pending =
        wl_container_of(listener, pending, commit);
    struct aura_server *server = pending->server;
    struct wlr_xdg_surface *xdg = pending->xdg;

    wl_list_remove(&pending->commit.link);
    wl_list_remove(&pending->destroy.link);
    free(pending);

    if (xdg->role == WLR_XDG_SURFACE_ROLE_TOPLEVEL)
        aura_window_create(server, xdg->toplevel);
}

static void pending_destroy(struct wl_listener *listener, void *data)
{
    struct pending_surface *pending =
        wl_container_of(listener, pending, destroy);
    wl_list_remove(&pending->commit.link);
    wl_list_remove(&pending->destroy.link);
    free(pending);
}

static void xdg_new_surface(struct wl_listener *listener, void *data)
{
    struct aura_server *server =
        wl_container_of(listener, server, new_xdg_surface);
    struct wlr_xdg_surface *xdg = data;
    struct pending_surface *pending;

    if (xdg->role == WLR_XDG_SURFACE_ROLE_TOPLEVEL) {
        aura_window_create(server, xdg->toplevel);
        return;
    }
    if (xdg->role != WLR_XDG_SURFACE_ROLE_NONE)
        return; /* popups: not tracked in v1 */

    pending = calloc(1, sizeof(*pending));
    pending->server = server;
    pending->xdg = xdg;
    pending->commit.notify = pending_commit;
    wl_signal_add(&xdg->surface->events.commit, &pending->commit);
    pending->destroy.notify = pending_destroy;
    wl_signal_add(&xdg->events.destroy, &pending->destroy);
}

static void deco_new(struct wl_listener *listener, void *data)
{
    struct wlr_xdg_toplevel_decoration_v1 *deco = data;
    (void)listener;
    /* Aura draws every title bar itself — force server-side decorations. */
    wlr_xdg_toplevel_decoration_v1_set_mode(
        deco, WLR_XDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
}

void xdg_init(struct aura_server *server)
{
    server->new_xdg_surface.notify = xdg_new_surface;
    wl_signal_add(&server->xdg_shell->events.new_surface,
                  &server->new_xdg_surface);
    server->new_deco.notify = deco_new;
    wl_signal_add(&server->deco_manager->events.new_toplevel_decoration,
                  &server->new_deco);
}

/* ------------------------------------------------------------------ */

struct aura_view *window_from_first_stack(struct aura_server *server)
{
    struct aura_view *win;
    wl_list_for_each(win, &server->windows, link)
        if (win->toplevel && win->wmwin->mapped)
            return win;
    return NULL;
}

void aura_window_focus(struct aura_server *server, struct aura_view *win)
{
    struct aura_view *prev = NULL;
    struct aura_view *it;

    wl_list_for_each(it, &server->windows, link)
        if (wm_focused(server->wm) == it->wmwin)
            prev = it;

    wm_focus(server->wm, win ? win->wmwin : NULL);
    if (prev && prev != win && prev->toplevel)
        wlr_xdg_toplevel_set_activated(prev->toplevel, false);
    if (win && win->toplevel)
        wlr_xdg_toplevel_set_activated(win->toplevel, true);
    ui_focus_changed(server);
}

void aura_window_close(struct aura_view *win)
{
    if (win && win->toplevel)
        wlr_xdg_toplevel_send_close(win->toplevel);
}
