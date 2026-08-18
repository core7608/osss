/* Aura OS — aura-init: dependency graph and parallel start plan.
 * GPL-3.0-or-later.
 *
 * Kahn's algorithm over service dependencies. Both `after` and `requires`
 * create ordering edges; `requires` additionally gates startup on the
 * dependency actually being UP (checked at start time, see main.c).
 * `before` creates reverse edges. Cycles are detected, reported, excluded
 * from the plan, and the involved services are marked FAILED so the boot
 * log and crash diagnostics stay honest.
 */
#include "graph.h"
#include "log.h"
#include "util.h"

#include <stdlib.h>
#include <string.h>

static ssize_t index_of(Service **svcs, size_t n, const char *name)
{
    size_t i;
    for (i = 0; i < n; i++)
        if (!strcmp(svcs[i]->name, name))
            return (ssize_t)i;
    return -1;
}

/* Append j to the adjacency list of i. */
static void add_edge(size_t ***adj, size_t **adjn, size_t **adjcap,
                     size_t i, size_t j)
{
    if ((*adjn)[i] == (*adjcap)[i]) {
        (*adjcap)[i] = (*adjcap)[i] ? (*adjcap)[i] * 2 : 4;
        (*adj)[i] = realloc((*adj)[i], (*adjcap)[i] * sizeof(size_t));
        if (!(*adj)[i])
            abort();
    }
    (*adj)[i][(*adjn)[i]++] = j;
}

int plan_build(Service **svcs, size_t n, Plan *plan)
{
    size_t **adj = NULL;
    size_t *adjn = NULL, *adjcap = NULL, *indeg = NULL;
    size_t *wave_buf = NULL;
    int *queued = NULL;
    size_t i, j;
    int has_cycle = 0;

    memset(plan, 0, sizeof(*plan));
    if (n == 0)
        return 0;

    adj = xmalloc(n * sizeof(*adj));
    adjn = xmalloc(n * sizeof(*adjn));
    adjcap = xmalloc(n * sizeof(*adjcap));
    indeg = xmalloc(n * sizeof(*indeg));
    queued = xmalloc(n * sizeof(*queued));
    memset(adj, 0, n * sizeof(*adj));
    memset(adjn, 0, n * sizeof(*adjn));
    memset(adjcap, 0, n * sizeof(*adjcap));
    memset(indeg, 0, n * sizeof(*indeg));
    memset(queued, 0, n * sizeof(*queued));

    for (i = 0; i < n; i++) {
        Service *s = svcs[i];
        size_t k;
        for (k = 0; k < s->nafter; k++) {
            ssize_t dep = index_of(svcs, n, s->after[k]);
            if (dep < 0) {
                log_line("warn", "service %s: unknown 'after' dependency '%s'",
                         s->name, s->after[k]);
                continue;
            }
            add_edge(&adj, &adjn, &adjcap, (size_t)dep, i);
            indeg[i]++;
        }
        for (k = 0; k < s->nrequires; k++) {
            ssize_t dep = index_of(svcs, n, s->requires[k]);
            if (dep < 0) {
                log_line("warn",
                         "service %s: unknown 'requires' dependency '%s'",
                         s->name, s->requires[k]);
                continue;
            }
            add_edge(&adj, &adjn, &adjcap, (size_t)dep, i);
            indeg[i]++;
        }
        for (k = 0; k < s->nbefore; k++) {
            ssize_t after = index_of(svcs, n, s->before[k]);
            if (after < 0) {
                log_line("warn", "service %s: unknown 'before' service '%s'",
                         s->name, s->before[k]);
                continue;
            }
            add_edge(&adj, &adjn, &adjcap, i, (size_t)after);
            indeg[after]++;
        }
    }

    plan->waves = xmalloc(n * sizeof(*plan->waves));
    plan->wave_sizes = xmalloc(n * sizeof(*plan->wave_sizes));
    wave_buf = xmalloc(n * sizeof(*wave_buf));

    while (1) {
        size_t ready = 0, processed = 0;
        for (i = 0; i < n; i++)
            if (!queued[i] && indeg[i] == 0)
                wave_buf[ready++] = i;

        if (ready == 0)
            break; /* nothing left: done, or only cycles remain */

        {
            Service **w = xmalloc((ready + 1) * sizeof(*w));
            for (j = 0; j < ready; j++) {
                size_t idx = wave_buf[j];
                queued[idx] = 1;
                w[j] = svcs[idx];
                processed++;
            }
            w[ready] = NULL;
            plan->waves[plan->nwaves] = w;
            plan->wave_sizes[plan->nwaves] = ready;
            plan->nwaves++;
        }

        for (j = 0; j < ready; j++) {
            size_t idx = wave_buf[j];
            for (i = 0; i < adjn[idx]; i++)
                indeg[adj[idx][i]]--;
        }
        (void)processed;
    }

    /* Any service never queued is part of a cycle. */
    {
        size_t cyc = 0;
        Service **cyc_list;
        for (i = 0; i < n; i++)
            if (!queued[i])
                cyc++;
        cyc_list = xmalloc((cyc + 1) * sizeof(*cyc_list));
        cyc = 0;
        for (i = 0; i < n; i++) {
            if (!queued[i]) {
                log_line("error",
                         "service %s: dependency cycle detected — excluded "
                         "from the start plan",
                         svcs[i]->name);
                svcs[i]->state = SVC_FAILED;
                cyc_list[cyc++] = svcs[i];
            }
        }
        cyc_list[cyc] = NULL;
        plan->cyclic = cyc_list;
        if (cyc > 0)
            has_cycle = -1;
    }

    free(wave_buf);
    free(queued);
    free(indeg);
    for (i = 0; i < n; i++)
        free(adj[i]);
    free(adj);
    free(adjn);
    free(adjcap);
    return has_cycle;
}

void plan_free(Plan *plan)
{
    size_t i;
    for (i = 0; i < plan->nwaves; i++)
        free(plan->waves[i]);
    free(plan->waves);
    free(plan->wave_sizes);
    free(plan->cyclic);
    memset(plan, 0, sizeof(*plan));
}

void plan_print(const Plan *plan, FILE *out)
{
    size_t i, j;
    for (i = 0; i < plan->nwaves; i++) {
        fprintf(out, "wave %zu: ", i + 1);
        for (j = 0; j < plan->wave_sizes[i]; j++)
            fprintf(out, "%s%s", plan->waves[i][j]->name,
                    j + 1 < plan->wave_sizes[i] ? ", " : "");
        fputc('\n', out);
    }
    if (plan->cyclic && plan->cyclic[0]) {
        fputs("cyclic (excluded): ", out);
        for (i = 0; plan->cyclic[i]; i++)
            fprintf(out, "%s%s", plan->cyclic[i]->name,
                    plan->cyclic[i + 1] ? ", " : "");
        fputc('\n', out);
    }
}
