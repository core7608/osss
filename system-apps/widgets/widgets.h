/* Aura OS — aura-widgets: desktop widgets (calendar, notes). GPL-3.0-or-later. */
#ifndef AURA_WIDGETS_H
#define AURA_WIDGETS_H

#include "ui.h"

/* Calendar math: days in month (leap-aware); weekday 0=Sunday. */
int cal_days_in_month(int year, int month);
int cal_weekday(int year, int month, int day);

/* Notes (persist to ~/.config/aura/widgets/notes — a hidden path). */
int notes_add(char ***list, int *n, const char *text);
int notes_save(char **list, int n, const char *path);
int notes_load(char ***list, int *n, const char *path);
const char *notes_path(void);

void widgets_render(AuraCanvas *c, int x, int y, int w, int h,
                    int year, int month, int today, char **notes, int nnotes);

#endif
