/* Aura OS — aura-shell: compositor-drawn UI (menu bar, Dock, chrome).
 * GPL-3.0-or-later. */
#ifndef AURA_UI_H
#define AURA_UI_H

#include <stdbool.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_scene.h>

#include "wm.h"

struct aura_server;
struct aura_view;

struct aura_ui *ui_create(struct aura_server *server);
void ui_destroy(struct aura_ui *ui);

/* Called when an output appears: sizes the chrome to it. */
void ui_output_ready(struct aura_ui *ui, struct wlr_output *output);

/* Redraws bar + dock + overlays that depend on global state. */
void ui_render_global(struct aura_ui *ui);

/* Window chrome: shadow + titlebar (title, traffic lights, active state). */
void ui_window_update(struct aura_view *win);
/* Applies minimized/space visibility to the scene node. */
void ui_window_sync(struct aura_view *win);

void ui_focus_changed(struct aura_server *server);

/* Pointer feedback: dock magnification + traffic-light hover. */
void ui_pointer_motion(struct aura_ui *ui, double x, double y);

/* Dock hit test at screen coordinates; returns the wm window or NULL. */
AuraWindow *ui_dock_hit(struct aura_ui *ui, double x, double y);

/* Aura Search overlay (Cmd+Space). */
void ui_toggle_overlay(struct aura_ui *ui);
void ui_overlay_key(struct aura_ui *ui, char c);
bool ui_overlay_active(struct aura_ui *ui);

/* Mission-Control-style overview. */
void ui_overview_toggle(struct aura_server *server);
bool ui_overview_active(struct aura_ui *ui);

/* Output size accessor (zoom/margins need it in seat.c). */
void ui_output_size(struct aura_ui *ui, int *w, int *h);

/* Login screen (the compositor IS the login screen; no display manager). */
void ui_show_login(struct aura_ui *ui, bool show);
bool ui_login_active(struct aura_ui *ui);
void ui_login_key(struct aura_ui *ui, char c);
void ui_login_backspace(struct aura_ui *ui);
void ui_login_enter(struct aura_ui *ui);

/* Space switch: applies visibility to every window. */
void ui_spaces_changed(struct aura_server *server);

/* Traffic-light hover state for a window; renders on change. */
void ui_set_hover(struct aura_ui *ui, unsigned win_id, int light);

#endif
