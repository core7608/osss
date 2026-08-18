/* Aura OS — aura-shell: window manager core. GPL-3.0-or-later. */
#include "wm.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdlib.h>
#include <string.h>

static AuraWindow **push(AuraWindow ***arr, size_t *n, size_t *cap,
                         AuraWindow *win)
{
    if (*n == *cap) {
        *cap = *cap ? *cap * 2 : 8;
        *arr = realloc(*arr, *cap * sizeof(**arr));
        if (!*arr)
            abort();
    }
    (*arr)[(*n)++] = win;
    return *arr;
}

AuraWm *wm_create(int nspaces)
{
    AuraWm *wm = calloc(1, sizeof(*wm));
    wm->nspaces = nspaces > 0 ? nspaces : 1;
    return wm;
}

void wm_destroy(AuraWm *wm)
{
    size_t i;
    if (!wm)
        return;
    for (i = 0; i < wm->n; i++) {
        free(wm->windows[i]->title);
        free(wm->windows[i]->app_id);
        free(wm->windows[i]);
    }
    for (i = 0; i < wm->nstages; i++)
        free(wm->stages[i]);
    free(wm->windows);
    free(wm->focus_stack);
    free(wm->minimized);
    free(wm->stages);
    free(wm);
}

AuraWindow *wm_add(AuraWm *wm)
{
    AuraWindow *win = calloc(1, sizeof(*win));
    static unsigned next_id = 1;
    win->id = next_id++;
    push(&wm->windows, &wm->n, &wm->cap, win);
    return win;
}

static void array_remove(AuraWindow **arr, size_t *n, AuraWindow *win)
{
    size_t i;
    for (i = 0; i < *n; i++) {
        if (arr[i] == win) {
            memmove(&arr[i], &arr[i + 1], (*n - i - 1) * sizeof(*arr));
            (*n)--;
            return;
        }
    }
}

void wm_remove(AuraWm *wm, AuraWindow *win)
{
    array_remove(wm->windows, &wm->n, win);
    array_remove(wm->focus_stack, &wm->stack_n, win);
    array_remove(wm->minimized, &wm->min_n, win);
    free(win->title);
    free(win->app_id);
    free(win);
}

void wm_focus(AuraWm *wm, AuraWindow *win)
{
    if (!win) {
        wm->focus_stack[0] = NULL;
        wm->stack_n = 0;
        return;
    }
    array_remove(wm->focus_stack, &wm->stack_n, win);
    if (wm->stack_n == wm->stack_cap) {
        wm->stack_cap = wm->stack_cap ? wm->stack_cap * 2 : 8;
        wm->focus_stack = realloc(wm->focus_stack,
                                  wm->stack_cap * sizeof(*wm->focus_stack));
    }
    memmove(&wm->focus_stack[1], &wm->focus_stack[0],
            wm->stack_n * sizeof(*wm->focus_stack));
    wm->focus_stack[0] = win;
    wm->stack_n++;
}

AuraWindow *wm_focused(const AuraWm *wm)
{
    return wm->stack_n ? wm->focus_stack[0] : NULL;
}

bool wm_visible(const AuraWm *wm, const AuraWindow *win)
{
    return win->mapped && !win->minimized && win->space == wm->active_space;
}

AuraWindow *wm_window_at(const AuraWm *wm, int x, int y)
{
    /* topmost first: focus stack head, then the rest in MRU order */
    size_t i;
    for (i = 0; i < wm->stack_n; i++) {
        AuraWindow *win = wm->focus_stack[i];
        if (!wm_visible(wm, win))
            continue;
        if (x >= win->x && x < win->x + win->width &&
            y >= win->y && y < win->y + win->height)
            return win;
    }
    return NULL;
}

void wm_move(AuraWm *wm, AuraWindow *win, int x, int y)
{
    (void)wm;
    win->x = x;
    win->y = y;
}

void wm_resize(AuraWm *wm, AuraWindow *win, int w, int h)
{
    (void)wm;
    win->width = w < 160 ? 160 : w;
    win->height = h < 120 ? 120 : h;
}

void wm_zoom_toggle(AuraWm *wm, AuraWindow *win, int area_w, int area_h,
                    int top_margin)
{
    (void)wm;
    if (!win->zoomed) {
        win->prev_x = win->x;
        win->prev_y = win->y;
        win->prev_w = win->width;
        win->prev_h = win->height;
        win->x = 8;
        win->y = top_margin + 8;
        win->width = area_w - 16;
        win->height = area_h - top_margin - 16;
        win->zoomed = true;
    } else {
        win->x = win->prev_x;
        win->y = win->prev_y;
        win->width = win->prev_w;
        win->height = win->prev_h;
        win->zoomed = false;
    }
}

void wm_minimize(AuraWm *wm, AuraWindow *win)
{
    if (!win->minimized) {
        win->minimized = true;
        push(&wm->minimized, &wm->min_n, &wm->min_cap, win);
    }
}

void wm_restore(AuraWm *wm, AuraWindow *win)
{
    if (win->minimized) {
        win->minimized = false;
        array_remove(wm->minimized, &wm->min_n, win);
    }
    wm_focus(wm, win);
}

void wm_space_switch(AuraWm *wm, int dir)
{
    wm->active_space =
        (wm->active_space + dir + wm->nspaces) % wm->nspaces;
}

void wm_space_move_window(AuraWm *wm, AuraWindow *win, int dir)
{
    win->space = (win->space + dir + wm->nspaces) % wm->nspaces;
}

size_t wm_overview_windows(const AuraWm *wm, AuraWindow **out, size_t max)
{
    size_t i, k = 0;
    for (i = 0; i < wm->n; i++) {
        AuraWindow *win = wm->windows[i];
        if (!wm_visible(wm, win))
            continue;
        if (k < max)
            out[k] = win;
        k++;
    }
    return k;
}

size_t wm_overview_layout(const AuraWm *wm, int area_w, int area_h,
                          int rects[][4], size_t max)
{
    size_t n = wm_overview_windows(wm, NULL, 0);
    size_t i;
    int cols, rows, cell_w, cell_h;
    int pad = 24, gap = 16;

    if (n == 0)
        return 0;
    cols = (int)ceil(sqrt((double)n * area_w / (double)area_h));
    if (cols < 1)
        cols = 1;
    rows = (int)ceil((double)n / cols);
    cell_w = (area_w - 2 * pad - (cols - 1) * gap) / cols;
    cell_h = (area_h - 2 * pad - (rows - 1) * gap) / rows;

    for (i = 0; i < n && i < max; i++) {
        int r = (int)i / cols, c = (int)i % cols;
        rects[i][0] = pad + c * (cell_w + gap) + gap / 2;
        rects[i][1] = pad + r * (cell_h + gap) + gap / 2;
        rects[i][2] = cell_w;
        rects[i][3] = cell_h;
    }
    return n < max ? n : max;
}

AuraTrafficLight wm_traffic_light_at(const AuraWindow *win, int lx, int ly,
                                     int titlebar_h, int diameter, int gap,
                                     int margin_left)
{
    int cx;
    int cy = titlebar_h / 2;
    int r = diameter / 2;
    int dy, d2;
    (void)win;

    if (lx < margin_left - r - 2 || lx > margin_left + 3 * (diameter + gap) ||
        ly < 0 || ly > titlebar_h)
        return AURA_TL_NONE;

    dy = ly - cy;
    d2 = dy * dy + r * r; /* circle distance only needs vertical part */

    cx = margin_left + r;
    if (abs(lx - cx) <= r && dy * dy + (lx - cx) * (lx - cx) <= r * r)
        return AURA_TL_CLOSE;
    cx = margin_left + 2 * r + gap + r;
    if (abs(lx - cx) <= r && dy * dy + (lx - cx) * (lx - cx) <= r * r)
        return AURA_TL_MINIMIZE;
    cx = margin_left + 2 * (2 * r + gap) + r;
    if (abs(lx - cx) <= r && dy * dy + (lx - cx) * (lx - cx) <= r * r)
        return AURA_TL_ZOOM;
    (void)d2;
    return AURA_TL_NONE;
}

void wm_stage_set(AuraWm *wm, AuraWindow *win, const char *stage)
{
    size_t i;
    snprintf(win->stage, sizeof(win->stage), "%s", stage ? stage : "");
    for (i = 0; i < wm->nstages; i++) {
        if (!strcmp(wm->stages[i], stage ? stage : ""))
            return;
    }
    if (stage && *stage) {
        wm->stages = realloc(wm->stages, (wm->nstages + 1) * sizeof(char *));
        wm->stages[wm->nstages++] = strdup(stage);
    }
}

size_t wm_stage_windows(const AuraWm *wm, const char *stage,
                        AuraWindow **out, size_t max)
{
    size_t i, k = 0;
    for (i = 0; i < wm->n; i++) {
        if (!strcmp(wm->windows[i]->stage, stage ? stage : "")) {
            if (k < max)
                out[k] = wm->windows[i];
            k++;
        }
    }
    return k;
}
