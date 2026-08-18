/* Aura OS — aura-activity: the task manager. GPL-3.0-or-later. */
#ifndef AURA_ACTIVITY_H
#define AURA_ACTIVITY_H

#include "ui.h"

typedef struct {
    char *friendly; /* Aura terminology, never raw service names */
    long long rss_kb;
    long long cpu_ticks;
} ActGroup;

/* Scan the proc directory, resolve every process through the name
 * registry, group by friendly name, sort by memory (desc). */
int act_scan(const char *procdir, ActGroup ***out);
void act_groups_free(ActGroup **g);

/* Name registry: binary -> friendly terminology (pattern match, * suffix). */
void act_friendly_name(const char *comm, char *out, size_t outsz);

void activity_render(AuraCanvas *c, int x, int y, int w, int h,
                     ActGroup **g, int n, int selected);

#endif
