/* Aura OS — aura-shell: compositor-drawn UI. GPL-3.0-or-later.
 *
 * The menu bar (clock, status icons, active-app menu), the Dock with hover
 * magnification and running indicators, window title bars with traffic
 * lights, the Aura Search overlay, the Mission-Control-style overview, and
 * the login screen. Everything here is drawn by the compositor itself into
 * CPU pixel buffers (shell/buffer.c) and composited by the scene graph —
 * no external clients, no toolkits, no display manager.
 */
#include "server.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "buffer.h"
#include "draw.h"
#include "effects.h"
#include "tokens.h"

/* ------------------------------------------------------------------ */
/* helpers                                                             */
/* ------------------------------------------------------------------ */

#define SELF(ui, name) (ui->dark ? AURA_COLOR_DARK_##name \
                                 : AURA_COLOR_LIGHT_##name)

struct dock_tile {
    AuraWindow *wmwin;
    int x, y, size; /* screen rect of the icon tile */
    bool minimized;
};

struct aura_ui {
    struct aura_server *server;
    struct wlr_scene_tree *tree;

    struct wlr_scene_buffer *bar_node, *dock_node, *overlay_node,
        *login_node;
    struct wl_event_source *tick;

    int out_w, out_h;
    double pointer_x, pointer_y;
    unsigned hover_win_id;
    int hover_tl;

    bool overlay, login, overview;
    bool dark;
    char query[128];
    char pw[64];
    int pw_n;
    char bar_left[96];

    struct dock_tile tiles[64];
    size_t ntiles;
};

static struct aura_view *window_by_wm(struct aura_server *server,
                                        AuraWindow *wmwin)
{
    struct aura_view *win;
    wl_list_for_each(win, &server->windows, link)
        if (win->wmwin == wmwin)
            return win;
    return NULL;
}

static struct aura_view *window_by_id(struct aura_server *server,
                                        unsigned id)
{
    struct aura_view *win;
    wl_list_for_each(win, &server->windows, link)
        if (win->wmwin && win->wmwin->id == id)
            return win;
    return NULL;
}

static AuraColor tok_color(struct aura_ui *ui, const char *light,
                           const char *dark)
{
    (void)ui; (void)light; (void)dark;
    return AURA_RGBA(255, 255, 255, 255);
}

/* ------------------------------------------------------------------ */
/* menu bar                                                            */
/* ------------------------------------------------------------------ */

static void render_bar(struct aura_ui *ui)
{
    int w = ui->out_w, h = AURA_BAR_HEIGHT;
    struct aura_buffer *ab = aura_buffer_create(w > 0 ? w : 1, h);
    AuraColor bg = ui->dark ? (AuraColor)AURA_COLOR_DARK_SURFACE_TRANSLUCENT
                            : (AuraColor)AURA_COLOR_LIGHT_SURFACE_TRANSLUCENT;
    AuraColor sep = ui->dark ? (AuraColor)AURA_COLOR_DARK_SEPARATOR
                             : (AuraColor)AURA_COLOR_LIGHT_SEPARATOR;
    AuraColor txt = ui->dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                             : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY;
    AuraColor txt2 = ui->dark ? (AuraColor)AURA_COLOR_DARK_TEXT_SECONDARY
                              : (AuraColor)AURA_COLOR_LIGHT_TEXT_SECONDARY;
    char clock[16];
    time_t now = time(NULL);
    struct tm tm;

    if (!ab)
        return;
    draw_rounded_rect(ab->data, w, h, 0, 0, w, h, 0, bg);
    draw_rounded_rect(ab->data, w, h, 0, h - 1, w, 1, 0, sep);

    /* active-app menu title (left) */
    if (ui->bar_left[0])
        draw_text(ab->data, w, h, 12, (h - 7) / 2, ui->bar_left, 1, txt);

    /* status icons (placeholder shapes: battery ring + signal bars) */
    {
        int sx = w - 12 - 58 - 8 - 34;
        draw_ring(ab->data, w, h, sx + 6, h / 2, 5, 2, txt2);
        draw_rounded_rect(ab->data, w, h, sx + 13, h / 2 - 2, 2, 4, 1, txt2);
        draw_rounded_rect(ab->data, w, h, sx + 17, h / 2 - 4, 2, 8, 1, txt2);
        draw_rounded_rect(ab->data, w, h, sx + 21, h / 2 - 6, 2, 12, 1, txt);
    }

    /* clock (right) */
    localtime_r(&now, &tm);
    snprintf(clock, sizeof(clock), "%02d:%02d", tm.tm_hour, tm.tm_min);
    draw_text(ab->data, w, h, w - 12 - text_width(clock, 2),
              (h - 14) / 2, clock, 2, txt);

    aura_scene_set_pixels(ui->bar_node, ab);
}

/* ------------------------------------------------------------------ */
/* dock                                                                */
/* ------------------------------------------------------------------ */

static void render_dock(struct aura_ui *ui)
{
    AuraWm *wm = ui->server->wm;
    AuraWindow *wins[64];
    float centers[64], scales[64];
    size_t n = 0, i;
    float width, dock_x, dock_y;
    int H = (int)(AURA_DOCK_ICON_SIZE * AURA_DOCK_MAGNIFICATION) + 24;
    AuraColor tile_c = ui->dark ? (AuraColor)AURA_COLOR_DARK_DOCK_ICON
                                : (AuraColor)AURA_COLOR_LIGHT_DOCK_ICON;
    AuraColor ind_on = ui->dark ? (AuraColor)AURA_COLOR_DARK_ACCENT
                                : (AuraColor)AURA_COLOR_LIGHT_ACCENT;
    AuraColor ind_off = ui->dark ? (AuraColor)AURA_COLOR_DARK_TEXT_SECONDARY
                                 : (AuraColor)AURA_COLOR_LIGHT_TEXT_SECONDARY;
    AuraColor txt = ui->dark ? (AuraColor)AURA_COLOR_DARK_TEXT_ON_ACCENT
                             : (AuraColor)AURA_COLOR_LIGHT_TEXT_ON_ACCENT;
    struct aura_buffer *ab;

    for (i = 0; i < wm->n; i++) {
        AuraWindow *w = wm->windows[i];
        if (w->mapped && n < 64)
            wins[n++] = w;
    }

    if (n == 0) {
        /* nothing running: empty dock (keeps the shelf visible) */
        width = 2.0f;
    } else {
        width = aura_dock_layout((float)ui->pointer_x, AURA_DOCK_ICON_SIZE,
                                 AURA_DOCK_MAGNIFICATION,
                                 AURA_DOCK_NEIGHBOR_RANGE, 1.15f,
                                 AURA_DOCK_GAP, n, centers, scales);
    }
    dock_x = (ui->out_w - width) / 2.0f;
    dock_y = ui->out_h - H - AURA_DOCK_BOTTOM_MARGIN;
    if (dock_x < 4)
        dock_x = 4;

    ab = aura_buffer_create((int)width + 2, H);
    if (!ab)
        return;

    ui->ntiles = 0;
    for (i = 0; i < n; i++) {
        AuraWindow *w = wins[i];
        float size = AURA_DOCK_ICON_SIZE * scales[i];
        float cx = centers[i], cy = H / 2.0f;
        float x0 = cx - size / 2.0f, y0 = cy - size / 2.0f;
        bool focused = (wm_focused(wm) == w) && !w->minimized;
        AuraColor c = tile_c;
        char letter[2] = { '?', '\0' };
        const char *label = w->title ? w->title : w->app_id;

        if (w->minimized)
            c.a = (uint8_t)(c.a * 0.55f);
        if (label && *label)
            letter[0] = *label;

        draw_rounded_rect(ab->data, (int)width + 2, H,
                          (int)x0, (int)y0, (int)size, (int)size,
                          AURA_DOCK_TILE_RADIUS, c);
        /* icon letter */
        if (size >= 24) {
            int scale = size >= 64 ? 3 : 2;
            draw_text(ab->data, (int)width + 2, H,
                      (int)(cx - 5 * scale / 2.0f),
                      (int)(cy - 7 * scale / 2.0f), letter, scale, txt);
        }
        /* running indicator */
        draw_rounded_rect(ab->data, (int)width + 2, H,
                          (int)(cx - AURA_DOCK_INDICATOR_SIZE / 2.0f),
                          H - 12, AURA_DOCK_INDICATOR_SIZE,
                          AURA_DOCK_INDICATOR_SIZE,
                          AURA_DOCK_INDICATOR_SIZE / 2,
                          focused ? ind_on : ind_off);

        if (ui->ntiles < 64) {
            ui->tiles[ui->ntiles].wmwin = w;
            ui->tiles[ui->ntiles].x = (int)(dock_x + x0);
            ui->tiles[ui->ntiles].y = (int)(dock_y + y0);
            ui->tiles[ui->ntiles].size = (int)size;
            ui->tiles[ui->ntiles].minimized = w->minimized;
            ui->ntiles++;
        }
    }

    aura_scene_set_pixels(ui->dock_node, ab);
    wlr_scene_node_set_position(&ui->dock_node->node, (int)dock_x,
                                (int)dock_y);
}

/* ------------------------------------------------------------------ */
/* window chrome: title bar + traffic lights + shadow                  */
/* ------------------------------------------------------------------ */

static void render_deco(struct aura_view *win)
{
    struct aura_ui *ui = win->server->ui;
    AuraWindow *w = win->wmwin;
    int ww = w->width, hh = AURA_WINDOW_TITLEBAR_HEIGHT;
    AuraColor bg, txt, tl;
    struct aura_buffer *ab;
    int light, i;

    if (ww < 1 || !win->toplevel)
        return;

    bg = (wm_focused(win->server->wm) == w)
        ? (ui->dark ? (AuraColor)AURA_COLOR_DARK_SURFACE
                    : (AuraColor)AURA_COLOR_LIGHT_SURFACE)
        : (ui->dark ? (AuraColor)AURA_COLOR_DARK_CONTROL
                    : (AuraColor)AURA_COLOR_LIGHT_CONTROL);
    txt = ui->dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                   : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY;

    ab = aura_buffer_create(ww, hh);
    if (!ab)
        return;
    draw_rounded_rect(ab->data, ww, hh, 0, 0, ww, hh, 0, bg);

    for (i = 0; i < 3; i++) {
        int cx = AURA_WINDOW_TRAFFIC_MARGIN_LEFT +
                 AURA_WINDOW_TRAFFIC_DIAMETER / 2 +
                 i * (AURA_WINDOW_TRAFFIC_DIAMETER + AURA_WINDOW_TRAFFIC_GAP);
        int cy = hh / 2;
        AuraColor c = (AuraColor)(i == 0 ? (ui->dark
                ? (AuraColor)AURA_COLOR_DARK_RED
                : (AuraColor)AURA_COLOR_LIGHT_RED)
            : i == 1 ? (ui->dark ? (AuraColor)AURA_COLOR_DARK_YELLOW
                                 : (AuraColor)AURA_COLOR_LIGHT_YELLOW)
            : (ui->dark ? (AuraColor)AURA_COLOR_DARK_GREEN
                        : (AuraColor)AURA_COLOR_LIGHT_GREEN));
        draw_circle(ab->data, ww, hh, cx, cy, AURA_WINDOW_TRAFFIC_DIAMETER / 2,
                    c);
        light = win->deco_hover;
        if (light == i + 1) {
            const char *g = i == 0 ? "x" : i == 1 ? "-" : "+";
            AuraColor dark = AURA_RGBA(60, 20, 20, 255);
            draw_text(ab->data, ww, hh, cx - 2, cy - 3, g, 1, dark);
        }
    }

    if (w->title && *w->title) {
        int tx = AURA_WINDOW_TRAFFIC_MARGIN_LEFT +
                 3 * (AURA_WINDOW_TRAFFIC_DIAMETER + AURA_WINDOW_TRAFFIC_GAP);
        draw_text(ab->data, ww, hh, tx, (hh - 7) / 2, w->title, 1, txt);
    }

    aura_scene_set_pixels(win->deco_buf, ab);
    wlr_scene_node_set_position(&win->deco_tree->node, 0, 0);
    (void)tl;
}

static void render_shadow(struct aura_view *win)
{
    AuraWindow *w = win->wmwin;
    struct aura_ui *ui = win->server->ui;
    int sx, sy, sw, sh, m, layer;
    struct aura_buffer *ab;
    float alpha = AURA_WINDOW_SHADOW_ALPHA;
    AuraColor c = ui->dark ? (AuraColor)AURA_COLOR_DARK_SHADOW
                           : (AuraColor)AURA_COLOR_LIGHT_SHADOW;

    aura_shadow_geometry(0, 0, w->width, w->height,
                         AURA_WINDOW_SHADOW_RADIUS,
                         AURA_WINDOW_SHADOW_OFFSET_Y, &sx, &sy, &sw, &sh);
    m = AURA_WINDOW_SHADOW_RADIUS / 2;
    if (sw < 1 || sh < 1)
        return;

    ab = aura_buffer_create(sw, sh);
    if (!ab)
        return;
    /* layered rounded rects approximate a soft drop shadow */
    for (layer = 0; layer < 3; layer++) {
        int inset = m - 2 + layer * 4;
        AuraColor lc = c;
        lc.a = (uint8_t)(lc.a * alpha / (layer + 1));
        draw_rounded_rect(ab->data, sw, sh,
                          inset + 2, inset + 2 - AURA_WINDOW_SHADOW_OFFSET_Y / 2,
                          sw - 2 * (inset + 2), sh - 2 * (inset + 2),
                          AURA_WINDOW_CORNER_RADIUS + layer * 2, lc);
    }
    aura_scene_set_pixels(win->shadow, ab);
    wlr_scene_node_set_position(&win->shadow->node, -m, -m);
}

void ui_window_update(struct aura_view *win)
{
    if (!win || !win->wmwin || !win->wmwin->mapped)
        return;
    render_shadow(win);
    render_deco(win);
}

void ui_window_sync(struct aura_view *win)
{
    bool visible;
    if (!win || !win->wmwin)
        return;
    visible = win->toplevel &&
              wm_visible(win->server->wm, win->wmwin);
    wlr_scene_node_set_enabled(&win->tree->node, visible);
}

/* ------------------------------------------------------------------ */
/* Aura Search overlay                                                 */
/* ------------------------------------------------------------------ */

static void render_overlay(struct aura_ui *ui)
{
    int w = 560, h = 64;
    struct aura_buffer *ab;
    AuraColor bg, txt, txt2;

    if (!ui->overlay)
        return;
    ab = aura_buffer_create(w, h);
    if (!ab)
        return;
    bg = ui->dark ? (AuraColor)AURA_COLOR_DARK_OVERLAY
                  : (AuraColor)AURA_COLOR_LIGHT_OVERLAY;
    txt = ui->dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                   : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY;
    txt2 = ui->dark ? (AuraColor)AURA_COLOR_DARK_TEXT_SECONDARY
                    : (AuraColor)AURA_COLOR_LIGHT_TEXT_SECONDARY;

    draw_rounded_rect(ab->data, w, h, 0, 0, w, h, 16, bg);
    draw_ring(ab->data, w, h, 26, h / 2, 9, 2, txt);
    draw_rounded_rect(ab->data, w, h, 36, h / 2 + 6, 10, 2, 1, txt);
    if (ui->query[0])
        draw_text(ab->data, w, h, 56, (h - 14) / 2, ui->query, 2, txt);
    else
        draw_text(ab->data, w, h, 56, (h - 14) / 2, "Search", 2, txt2);

    aura_scene_set_pixels(ui->overlay_node, ab);
    wlr_scene_node_set_position(&ui->overlay_node->node,
                                (ui->out_w - w) / 2, 96);
}

/* ------------------------------------------------------------------ */
/* login screen                                                        */
/* ------------------------------------------------------------------ */

static void render_login(struct aura_ui *ui)
{
    struct aura_buffer *ab;
    AuraColor dim, bg, txt, txt2, ctl;
    int pw = 340, ph = 250;
    int px = (ui->out_w - pw) / 2, py = (ui->out_h - ph) / 2;
    int i;

    if (!ui->login || ui->out_w < 1)
        return;
    ab = aura_buffer_create(ui->out_w, ui->out_h);
    if (!ab)
        return;

    dim = AURA_RGBA(20, 20, 24, 130);
    bg = ui->dark ? (AuraColor)AURA_COLOR_DARK_SURFACE
                  : (AuraColor)AURA_COLOR_LIGHT_SURFACE;
    txt = ui->dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                   : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY;
    txt2 = ui->dark ? (AuraColor)AURA_COLOR_DARK_TEXT_SECONDARY
                    : (AuraColor)AURA_COLOR_LIGHT_TEXT_SECONDARY;
    ctl = ui->dark ? (AuraColor)AURA_COLOR_DARK_CONTROL
                   : (AuraColor)AURA_COLOR_LIGHT_CONTROL;

    draw_clear(ab->data, ui->out_w, ui->out_h, dim);
    draw_rounded_rect(ab->data, ui->out_w, ui->out_h, px, py, pw, ph, 16, bg);

    draw_text(ab->data, ui->out_w, ui->out_h,
              px + (pw - text_width("Aura OS", 3)) / 2, py + 24,
              "Aura OS", 3, txt);
    draw_ring(ab->data, ui->out_w, ui->out_h, px + pw / 2, py + 96, 26, 3,
              txt);
    draw_text(ab->data, ui->out_w, ui->out_h,
              px + (pw - text_width("aura", 1)) / 2, py + 128,
              "aura", 1, txt2);

    draw_rounded_rect(ab->data, ui->out_w, ui->out_h,
                      px + 56, py + 152, pw - 112, 32, 7, ctl);
    for (i = 0; i < ui->pw_n && i < 16; i++)
        draw_circle(ab->data, ui->out_w, ui->out_h,
                    px + 68 + i * 14, py + 168, 3, txt);
    if (ui->pw_n == 0)
        draw_text(ab->data, ui->out_w, ui->out_h,
                  px + 68, py + 164, "password", 1, txt2);

    draw_text(ab->data, ui->out_w, ui->out_h,
              px + (pw - text_width("Enter to continue", 1)) / 2, py + 205,
              "Enter to continue", 1, txt2);

    aura_scene_set_pixels(ui->login_node, ab);
    wlr_scene_node_set_position(&ui->login_node->node, 0, 0);
}

/* ------------------------------------------------------------------ */
/* public entry points                                                 */
/* ------------------------------------------------------------------ */

static int tick_cb(void *data)
{
    struct aura_ui *ui = data;
    render_bar(ui);
    return 0;
}

struct aura_ui *ui_create(struct aura_server *server)
{
    struct aura_ui *ui = calloc(1, sizeof(*ui));
    struct timespec ts;

    ui->server = server;
    ui->tree = wlr_scene_tree_create(&server->scene->tree);
    ui->bar_node = wlr_scene_buffer_create(ui->tree, NULL);
    ui->dock_node = wlr_scene_buffer_create(ui->tree, NULL);
    ui->overlay_node = wlr_scene_buffer_create(ui->tree, NULL);
    ui->login_node = wlr_scene_buffer_create(ui->tree, NULL);
    wlr_scene_node_set_enabled(&ui->overlay_node->node, false);
    wlr_scene_node_set_enabled(&ui->login_node->node, false);

    ui->tick = wl_event_loop_add_timer(server->event_loop, tick_cb, ui);
    wl_event_source_timer_update(ui->tick, 1000);

    /* Auto dark mode by local time (07:00-18:00 = light). */
    clock_gettime(CLOCK_REALTIME, &ts);
    {
        time_t now = time(NULL);
        struct tm tm;
        localtime_r(&now, &tm);
        ui->dark = (tm.tm_hour < 7 || tm.tm_hour >= 18);
    }
    return ui;
}

void ui_destroy(struct aura_ui *ui)
{
    if (!ui)
        return;
    if (ui->tick)
        wl_event_source_remove(ui->tick);
    free(ui);
}

void ui_output_size(struct aura_ui *ui, int *w, int *h)
{
    *w = ui->out_w;
    *h = ui->out_h;
}

void ui_output_ready(struct aura_ui *ui, struct wlr_output *output)
{
    int w, h;
    wlr_output_effective_resolution(output, &w, &h);
    ui->out_w = w;
    ui->out_h = h;
    render_bar(ui);
    render_dock(ui);
    render_overlay(ui);
    render_login(ui);
}

void ui_render_global(struct aura_ui *ui)
{
    render_bar(ui);
    render_dock(ui);
    render_overlay(ui);
    render_login(ui);
}

void ui_focus_changed(struct aura_server *server)
{
    struct aura_view *win;
    struct aura_ui *ui = server->ui;
    AuraWindow *f = wm_focused(server->wm);

    snprintf(ui->bar_left, sizeof(ui->bar_left), "%s",
             f && (f->title || f->app_id)
                 ? (f->title ? f->title : f->app_id) : "Aura OS");
    wl_list_for_each(win, &server->windows, link)
        if (win->wmwin && win->wmwin->mapped)
            render_deco(win);
    render_bar(ui);
    render_dock(ui);
}

void ui_pointer_motion(struct aura_ui *ui, double x, double y)
{
    AuraWm *wm = ui->server->wm;
    AuraWindow *w;
    struct aura_view *win;
    int tl = AURA_TL_NONE;
    unsigned id = 0;

    ui->pointer_x = x;
    ui->pointer_y = y;
    render_dock(ui);

    w = wm_window_at(wm, (int)x, (int)y);
    if (w) {
        int ly = (int)y - w->y;
        if (ly >= 0 && ly <= AURA_WINDOW_TITLEBAR_HEIGHT) {
            tl = wm_traffic_light_at(w, (int)x - w->x, ly,
                                     AURA_WINDOW_TITLEBAR_HEIGHT,
                                     AURA_WINDOW_TRAFFIC_DIAMETER,
                                     AURA_WINDOW_TRAFFIC_GAP,
                                     AURA_WINDOW_TRAFFIC_MARGIN_LEFT);
            id = w->id;
        }
    }
    if (id != ui->hover_win_id || tl != ui->hover_tl) {
        ui->hover_win_id = id;
        ui->hover_tl = tl;
        win = window_by_id(ui->server, id);
        if (win) {
            win->deco_hover = tl;
            render_deco(win);
        }
    }
}

AuraWindow *ui_dock_hit(struct aura_ui *ui, double x, double y)
{
    size_t i;
    for (i = 0; i < ui->ntiles; i++) {
        struct dock_tile *t = &ui->tiles[i];
        if (x >= t->x && x < t->x + t->size &&
            y >= t->y && y < t->y + t->size)
            return t->wmwin;
    }
    return NULL;
}

void ui_toggle_overlay(struct aura_ui *ui)
{
    ui->overlay = !ui->overlay;
    if (!ui->overlay)
        ui->query[0] = '\0';
    wlr_scene_node_set_enabled(&ui->overlay_node->node, ui->overlay);
    render_overlay(ui);
}

void ui_overlay_key(struct aura_ui *ui, char c)
{
    size_t n = strlen(ui->query);
    if (c == '\b') {
        if (n)
            ui->query[n - 1] = '\0';
    } else if (n < sizeof(ui->query) - 1) {
        ui->query[n] = c;
        ui->query[n + 1] = '\0';
    }
    render_overlay(ui);
}

bool ui_overlay_active(struct aura_ui *ui) { return ui->overlay; }

void ui_overview_toggle(struct aura_server *server)
{
    struct aura_ui *ui = server->ui;
    AuraWm *wm = server->wm;
    AuraWindow *wins[64];
    size_t n, i;
    int rects[64][4];

    ui->overview = !ui->overview;
    if (!ui->overview) {
        for (i = 0; i < wm->n; i++) {
            struct aura_view *win;
            AuraWindow *w = wm->windows[i];
            if (!w->mapped || w->minimized)
                continue;
            win = window_by_wm(server, w);
            w->x = w->ov_x;
            w->y = w->ov_y;
            if (win)
                wlr_scene_node_set_position(&win->tree->node, w->x, w->y);
        }
        ui_render_global(ui);
        return;
    }

    n = wm_overview_windows(wm, wins, 64);
    wm_overview_layout(wm, ui->out_w, ui->out_h - AURA_BAR_HEIGHT, rects, 64);
    for (i = 0; i < n; i++) {
        struct aura_view *win = window_by_wm(server, wins[i]);
        AuraWindow *w = wins[i];
        w->ov_x = w->x;
        w->ov_y = w->y;
        w->x = rects[i][0];
        w->y = rects[i][1] + AURA_BAR_HEIGHT;
        w->width = rects[i][2];
        w->height = rects[i][3];
        if (win) {
            wlr_scene_node_set_position(&win->tree->node, w->x, w->y);
            render_shadow(win);
            render_deco(win);
        }
    }
}

bool ui_overview_active(struct aura_ui *ui) { return ui->overview; }

void ui_show_login(struct aura_ui *ui, bool show)
{
    ui->login = show;
    if (!show)
        ui->pw_n = 0;
    wlr_scene_node_set_enabled(&ui->login_node->node, show);
    render_login(ui);
    render_bar(ui);
    render_dock(ui);
}

bool ui_login_active(struct aura_ui *ui) { return ui->login; }

void ui_login_key(struct aura_ui *ui, char c)
{
    if (ui->pw_n < 32) {
        ui->pw[ui->pw_n++] = c;
        render_login(ui);
    }
}

void ui_login_backspace(struct aura_ui *ui)
{
    if (ui->pw_n) {
        ui->pw_n--;
        render_login(ui);
    }
}

void ui_login_enter(struct aura_ui *ui)
{
    /* Demo authentication: any non-empty password unlocks. The real PAM
     * path lands with multi-user accounts (roadmap stage 6). */
    if (ui->pw_n > 0)
        ui_show_login(ui, false);
}

void ui_spaces_changed(struct aura_server *server)
{
    struct aura_view *win;
    wl_list_for_each(win, &server->windows, link)
        ui_window_sync(win);
    render_dock(server->ui);
    ui_focus_changed(server);
}

void ui_set_hover(struct aura_ui *ui, unsigned win_id, int light)
{
    struct aura_view *win = window_by_id(ui->server, win_id);
    ui->hover_win_id = win_id;
    ui->hover_tl = light;
    if (win) {
        win->deco_hover = light;
        render_deco(win);
    }
}
