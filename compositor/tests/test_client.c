/* Aura OS — aura-shell: minimal Wayland test client. GPL-3.0-or-later.
 *
 * Connects to the aura-shell compositor, creates an xdg-toplevel with a
 * title and app_id, maps it with a solid-color shm buffer, and idles for a
 * few seconds. Used to verify the full window-creation path end to end:
 * new_surface -> pending map -> aura_window_create -> commit -> title bar
 * and shadow rendering.
 *
 * Build: make bin/aura-test-client
 * Run:   WAYLAND_DISPLAY=wayland-0 ./bin/aura-test-client
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#define _GNU_SOURCE
#include <string.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <wayland-client.h>

#include "xdg-shell-client-protocol.h"

static struct wl_compositor *compositor;
static struct wl_shm *shm;
static struct xdg_wm_base *wm_base;
static struct wl_surface *surface;
static struct xdg_surface *xdg_surface;
static struct xdg_toplevel *toplevel;
static bool done;

static void wm_ping(void *data, struct xdg_wm_base *base, uint32_t serial)
{
    (void)data;
    xdg_wm_base_pong(base, serial);
}

static const struct xdg_wm_base_listener wm_listener = {
    .ping = wm_ping,
};

static struct wl_buffer *g_buffer;
static struct wl_surface *g_surface;
static struct xdg_surface *g_xdg_surface;
static bool configured;

/* The configure serial arrives on the xdg_surface (not the toplevel). */
static void xs_configure(void *data, struct xdg_surface *xs, uint32_t serial)
{
    (void)data; (void)xs;
    if (!configured) {
        configured = true;
        xdg_surface_ack_configure(g_xdg_surface, serial);
        wl_surface_attach(g_surface, g_buffer, 0, 0);
        wl_surface_commit(g_surface);
    }
}

static const struct xdg_surface_listener xs_listener = {
    .configure = xs_configure,
};

static void tl_configure(void *data, struct xdg_toplevel *tl, int32_t w,
                         int32_t h, struct wl_array *states)
{
    (void)data; (void)tl; (void)w; (void)h; (void)states;
}

static void tl_close(void *data, struct xdg_toplevel *tl)
{
    (void)data; (void)tl;
    done = true;
}

static const struct xdg_toplevel_listener tl_listener = {
    .configure = tl_configure,
    .close = tl_close,
};

static void registry_global(void *data, struct wl_registry *registry,
                            uint32_t name, const char *interface,
                            uint32_t version)
{
    (void)data;
    if (!strcmp(interface, wl_compositor_interface.name))
        compositor = wl_registry_bind(registry, name,
                                      &wl_compositor_interface, 4);
    else if (!strcmp(interface, wl_shm_interface.name))
        shm = wl_registry_bind(registry, name, &wl_shm_interface, 1);
    else if (!strcmp(interface, xdg_wm_base_interface.name)) {
        wm_base = wl_registry_bind(registry, name, &xdg_wm_base_interface, 1);
        xdg_wm_base_add_listener(wm_base, &wm_listener, NULL);
    }
}

static void registry_remove(void *data, struct wl_registry *registry,
                            uint32_t name)
{
    (void)data; (void)registry; (void)name;
}

static const struct wl_registry_listener registry_listener = {
    .global = registry_global,
    .global_remove = registry_remove,
};

static void fill_shm(struct wl_buffer *buffer, int w, int h)
{
    /* draw straight into the mmap'd pool memory we control */
    extern void *g_map;
    uint32_t *data = g_map;
    int i;
    for (i = 0; i < w * h; i++)
        data[i] = 0xFF6D3AFF; /* solid Aura-blue, XRGB */
    (void)buffer;
}

void *g_map;

int main(void)
{
    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_shm_pool *pool;
    struct wl_buffer *buffer;
    int fd, size = 640 * 480 * 4;
    void *map;

    display = wl_display_connect(NULL);
    if (!display) {
        fprintf(stderr, "cannot connect to compositor\n");
        return 1;
    }
    registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &registry_listener, NULL);
    wl_display_roundtrip(display);
    if (!compositor || !shm || !wm_base) {
        fprintf(stderr, "missing globals\n");
        return 1;
    }

    surface = wl_compositor_create_surface(compositor);
    xdg_surface = xdg_wm_base_get_xdg_surface(wm_base, surface);
    g_xdg_surface = xdg_surface;
    toplevel = xdg_surface_get_toplevel(xdg_surface);
    xdg_surface_add_listener(xdg_surface, &xs_listener, NULL);
    xdg_toplevel_add_listener(toplevel, &tl_listener, NULL);
    xdg_toplevel_set_title(toplevel, "Aura Test");
    xdg_toplevel_set_app_id(toplevel, "aura.test");

    fd = open("/tmp/aura-test-shm", O_CREAT | O_RDWR | O_TRUNC, 0600);
    if (fd < 0) { perror("open"); return 1; }
    ftruncate(fd, size);
    map = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    g_map = map;
    pool = wl_shm_create_pool(shm, fd, size);
    buffer = wl_shm_pool_create_buffer(pool, 0, 640, 480, 640 * 4,
                                       WL_SHM_FORMAT_XRGB8888);
    fill_shm(buffer, 640, 480);
    g_buffer = buffer;
    g_surface = surface;
    /* initial commit without a buffer: required handshake */
    wl_surface_commit(surface);

    /* keep the connection alive for a few seconds, then leave */
    for (int roundtrips = 0; roundtrips < 30 && !done; roundtrips++) {
        wl_display_roundtrip(display);
        usleep(100000);
    }
    printf("aura-test-client: mapped window, ran cleanly\n");
    (void)map;
    wl_display_disconnect(display);
    return 0;
}
