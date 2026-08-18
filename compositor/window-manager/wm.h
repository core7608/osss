/* Aura OS — aura-shell: window manager core (pure state, no wlroots).
 * GPL-3.0-or-later.
 *
 * The floating WM model: focus policies, spaces, Stage grouping, zoom
 * (maximize-with-margins), overview grid layout, and traffic-light hit
 * testing. Rendering and protocol glue live in src/; this module is unit
 * tested standalone.
 */
#ifndef AURA_WM_H
#define AURA_WM_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    AURA_TL_NONE = 0,
    AURA_TL_CLOSE,
    AURA_TL_MINIMIZE,
    AURA_TL_ZOOM,
} AuraTrafficLight;

typedef struct aura_window {
    unsigned id;
    void *handle;      /* opaque: wlr_xdg_surface* for the compositor */
    char *title;
    char *app_id;
    int space;         /* 0-based space index */
    char stage[64];    /* stage label, "" = none */
    /* geometry (output-local) */
    int x, y, width, height;
    int prev_x, prev_y, prev_w, prev_h; /* saved for zoom restore */
    int ov_x, ov_y;                     /* saved for overview restore */
    bool mapped, minimized, zoomed, fullscreen;
} AuraWindow;

typedef struct aura_wm {
    AuraWindow **windows; size_t n, cap;
    AuraWindow **focus_stack; size_t stack_n, stack_cap; /* MRU, head first */
    AuraWindow **minimized; size_t min_n, min_cap;
    int nspaces;
    int active_space;
    char **stages; size_t nstages;
} AuraWm;

AuraWm *wm_create(int nspaces);
void wm_destroy(AuraWm *wm);

AuraWindow *wm_add(AuraWm *wm);
void wm_remove(AuraWm *wm, AuraWindow *win);

/* Focus. NULL clears. Head of focus_stack is the focused window. */
void wm_focus(AuraWm *wm, AuraWindow *win);
AuraWindow *wm_focused(const AuraWm *wm);

/* Topmost *visible* window whose rect contains (x,y); NULL otherwise. */
AuraWindow *wm_window_at(const AuraWm *wm, int x, int y);

bool wm_visible(const AuraWm *wm, const AuraWindow *win);

void wm_move(AuraWm *wm, AuraWindow *win, int x, int y);
/* Resize with minimums; keeps the top-left corner fixed. */
void wm_resize(AuraWm *wm, AuraWindow *win, int w, int h);

/* Zoom = maximize with margins inside (area_w, area_h); toggles back. */
void wm_zoom_toggle(AuraWm *wm, AuraWindow *win, int area_w, int area_h,
                    int top_margin);

void wm_minimize(AuraWm *wm, AuraWindow *win);
void wm_restore(AuraWm *wm, AuraWindow *win);

/* Space switching; windows carry their own space and are shown only there. */
void wm_space_switch(AuraWm *wm, int dir); /* dir: -1 left, +1 right */
void wm_space_move_window(AuraWm *wm, AuraWindow *win, int dir);

/* Overview (Mission Control): grid layout of visible windows into
 * (area_w, area_h). Fills rects[] (x,y,w,h) in the same order as
 * wm_overview_windows(). Returns the number of rects written. */
size_t wm_overview_windows(const AuraWm *wm, AuraWindow **out, size_t max);
size_t wm_overview_layout(const AuraWm *wm, int area_w, int area_h,
                          int rects[][4], size_t max);

/* Traffic-light hit test in window-local coordinates (origin = titlebar
 * left). Returns the pressed control or AURA_TL_NONE. */
AuraTrafficLight wm_traffic_light_at(const AuraWindow *win, int lx, int ly,
                                     int titlebar_h, int diameter, int gap,
                                     int margin_left);

/* Stage grouping (Stage-Manager-like window sets). */
void wm_stage_set(AuraWm *wm, AuraWindow *win, const char *stage);
size_t wm_stage_windows(const AuraWm *wm, const char *stage,
                        AuraWindow **out, size_t max);

#endif
