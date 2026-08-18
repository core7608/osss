/* Aura OS — aura-activity: the task manager. GPL-3.0-or-later.
 *
 * Processes appear under Aura's own terminology (via the name registry),
 * never as raw Linux service names. Unknown binaries are grouped as
 * "Background process". Windows apps surface as "App Bridge".
 */
#define _GNU_SOURCE
#include "activity.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tokens.h"

/* ------------------------------------------------------------------ */
/* name registry                                                       */
/* ------------------------------------------------------------------ */

struct reg_entry {
    const char *pattern; /* exact, or "wine*" style prefix */
    const char *friendly;
};

static const struct reg_entry registry[] = {
    { "aura-shell", "Aura Shell" },
    { "aura-init", "Aura Init" },
    { "aura-exec", "Aura Launcher" },
    { "wine*", "App Bridge" },
    { "wineserver*", "App Bridge" },
    { "aura-files", "Files" },
    { "aura-settings", "Settings" },
    { "aura-activity", "Activity" },
    { "aura-appcenter", "App Center" },
    { "aura-update", "Software Update" },
    { "dbus-daemon", "System Service" },
    { "pipewire", "Audio Service" },
    { "wireplumber", "Audio Service" },
    { "NetworkManager", "Network Service" },
    { "bluetoothd", "Bluetooth Service" },
    { "udisksd", "Storage Service" },
    { "upowerd", "Power Service" },
    { "colord", "Color Service" },
    { "getty", "Console Service" },
    { "mdev", "Device Service" },
    { "weston-terminal", "Background process" },
    { NULL, NULL },
};

void act_friendly_name(const char *comm, char *out, size_t outsz)
{
    int i;
    for (i = 0; registry[i].pattern; i++) {
        const char *p = registry[i].pattern;
        size_t n = strlen(p);
        int match;
        if (p[n - 1] == '*')
            match = strncmp(comm, p, n - 1) == 0;
        else
            match = strcmp(comm, p) == 0;
        if (match) {
            snprintf(out, outsz, "%s", registry[i].friendly);
            return;
        }
    }
    snprintf(out, outsz, "Background process");
}

/* ------------------------------------------------------------------ */
/* /proc parsing                                                       */
/* ------------------------------------------------------------------ */

static int parse_stat(const char *buf, char *comm, size_t csz,
                      long long *utime, long long *stime)
{
    const char *open, *close, *p;
    int tok = 0;

    open = strchr(buf, '(');
    close = strrchr(buf, ')');
    if (!open || !close || close <= open)
        return -1;
    {
        size_t n = (size_t)(close - open - 1);
        if (n >= csz)
            n = csz - 1;
        memcpy(comm, open + 1, n);
        comm[n] = '\0';
    }
    /* fields after ')': state is first (field 3); utime=field 14 ->
     * token index 11; stime=field 15 -> index 12 */
    p = close + 1;
    while (*p && tok <= 12) {
        while (*p == ' ')
            p++;
        if (!*p)
            break;
        if (tok == 11)
            *utime = atoll(p);
        if (tok == 12)
            *stime = atoll(p);
        while (*p && *p != ' ')
            p++;
        tok++;
    }
    return 0;
}

static long long read_statm_rss(const char *path)
{
    FILE *f = fopen(path, "r");
    long long size = 0, resident = 0;
    if (!f)
        return 0;
    if (fscanf(f, "%lld %lld", &size, &resident) != 2) {
        fclose(f);
        return 0;
    }
    fclose(f);
    return resident * 4; /* pages of 4 KiB -> KiB */
}

typedef struct {
    char *friendly;
    long long rss;
    long long cpu;
} GroupAcc;

static GroupAcc *find_group(GroupAcc *g, int n, const char *name)
{
    int i;
    for (i = 0; i < n; i++)
        if (!strcmp(g[i].friendly, name))
            return &g[i];
    return NULL;
}

static int cmp_groups(const void *a, const void *b)
{
    const ActGroup *x = *(const ActGroup *const *)a;
    const ActGroup *y = *(const ActGroup *const *)b;
    if (x->rss_kb != y->rss_kb)
        return y->rss_kb > x->rss_kb ? 1 : -1;
    return strcmp(x->friendly, y->friendly);
}

int act_scan(const char *procdir, ActGroup ***out)
{
    DIR *d = opendir(procdir);
    struct dirent *de;
    GroupAcc *groups = NULL;
    int ngroups = 0, gcap = 0;
    ActGroup **result = NULL;

    if (!d)
        return -1;
    while ((de = readdir(d))) {
        char statpath[512], statmpath[512], buf[1024], comm[64],
            friendly[64];
        FILE *f;
        long long ut = 0, st = 0, rss;

        if (de->d_name[0] < '0' || de->d_name[0] > '9')
            continue;
        snprintf(statpath, sizeof(statpath), "%s/%s/stat", procdir,
                 de->d_name);
        snprintf(statmpath, sizeof(statmpath), "%s/%s/statm", procdir,
                 de->d_name);
        f = fopen(statpath, "r");
        if (!f)
            continue;
        {
            size_t got = fread(buf, 1, sizeof(buf) - 1, f);
            buf[got] = '\0';
        }
        fclose(f);
        if (parse_stat(buf, comm, sizeof(comm), &ut, &st) != 0)
            continue;
        rss = read_statm_rss(statmpath);
        act_friendly_name(comm, friendly, sizeof(friendly));
        {
            GroupAcc *g = find_group(groups, ngroups, friendly);
            if (!g) {
                if (ngroups == gcap) {
                    gcap = gcap ? gcap * 2 : 16;
                    groups = realloc(groups,
                                     (size_t)gcap * sizeof(*groups));
                }
                g = &groups[ngroups++];
                g->friendly = strdup(friendly);
                g->rss = 0;
                g->cpu = 0;
            }
            g->rss += rss;
            g->cpu += ut + st;
        }
    }
    closedir(d);

    result = calloc((size_t)ngroups + 1, sizeof(*result));
    {
        int i;
        for (i = 0; i < ngroups; i++) {
            ActGroup *a = calloc(1, sizeof(*a));
            a->friendly = groups[i].friendly;
            a->rss_kb = groups[i].rss;
            a->cpu_ticks = groups[i].cpu;
            result[i] = a;
        }
        free(groups);
    }
    qsort(result, (size_t)ngroups, sizeof(*result), cmp_groups);
    result[ngroups] = NULL;
    *out = result;
    return ngroups;
}

void act_groups_free(ActGroup **g)
{
    int i;
    if (!g)
        return;
    for (i = 0; g[i]; i++) {
        free(g[i]->friendly);
        free(g[i]);
    }
    free(g);
}

/* ------------------------------------------------------------------ */

void activity_render(AuraCanvas *c, int x, int y, int w, int h,
                     ActGroup **g, int n, int selected)
{
    int i;
    char detail[64];
    ui_window(c, x, y, w, h, "Activity", true);
    for (i = 0; i < n && i < 12; i++) {
        if (g[i]->rss_kb >= 1024 * 1024)
            snprintf(detail, sizeof(detail), "%.1f GB",
                     (double)g[i]->rss_kb / (1024 * 1024));
        else if (g[i]->rss_kb >= 1024)
            snprintf(detail, sizeof(detail), "%lld MB", g[i]->rss_kb / 1024);
        else
            snprintf(detail, sizeof(detail), "%lld KB", g[i]->rss_kb);
        ui_row(c, x + 20, y + AURA_WINDOW_TITLEBAR_HEIGHT + 12 + i * 27,
               w - 40, g[i]->friendly, detail, i == selected);
    }
}
