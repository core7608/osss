/* Aura OS — aura-init: dependency graph and parallel start plan.
 * GPL-3.0-or-later. */
#ifndef AURA_GRAPH_H
#define AURA_GRAPH_H

#include "config.h"

#include <stdio.h>

typedef struct {
    Service ***waves;      /* waves[i] is NULL-terminated */
    size_t *wave_sizes;    /* element counts per wave */
    size_t nwaves;
    Service **cyclic;      /* NULL-terminated; excluded from the plan */
} Plan;

/* Build the parallel start plan (topological waves via Kahn's algorithm).
 * Edges: after + requires + reverse(before). Returns 0 on success, -1 if
 * cycles exist (cyclic services are excluded and returned in plan->cyclic). */
int plan_build(Service **svcs, size_t nsvcs, Plan *plan);
void plan_free(Plan *plan);

/* Human-readable plan for --dry-run and the boot log. */
void plan_print(const Plan *plan, FILE *out);

#endif
