/* Aura OS — aura-vault: snapshot timeline + retention. GPL-3.0-or-later.
 *
 * Snapshots live as btrfs subvolumes (rsync fallback on other
 * filesystems); the timeline UI browses them visually. Retention follows
 * the classic Time-Machine-shaped curve: hourly for a day, daily for a
 * month, weekly for a quarter.
 */
#define _GNU_SOURCE
#include "vault.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "tokens.h"

static int cmp_snaps(const void *a, const void *b)
{
    const VSnap *x = a;
    const VSnap *y = b;
    return (y->ts > x->ts) - (y->ts < x->ts);
}

int vault_snaps(const char *dir, VSnap **out)
{
    DIR *d = opendir(dir);
    struct dirent *de;
    VSnap *list = NULL;
    int n = 0, cap = 0;

    if (!d)
        return -1;
    while ((de = readdir(d))) {
        long long ts;
        if (sscanf(de->d_name, "aura-%lld", &ts) != 1)
            continue;
        if (n == cap) {
            cap = cap ? cap * 2 : 16;
            list = realloc(list, (size_t)cap * sizeof(*list));
        }
        memset(&list[n], 0, sizeof(list[n]));
        list[n].ts = ts;
        list[n].name = strdup(de->d_name);
        n++;
    }
    closedir(d);
    if (n == 0) {
        *out = calloc(1, sizeof(**out));
        return 0;
    }
    qsort(list, (size_t)n, sizeof(*list), cmp_snaps);
    /* sentinel entry so free loops can stop at name == NULL */
    list = realloc(list, ((size_t)n + 1) * sizeof(*list));
    memset(&list[n], 0, sizeof(list[n]));
    *out = list;
    return n;
}

void vault_snaps_free(VSnap *s)
{
    int i;
    if (!s)
        return;
    /* count via the names' allocation: we only free what we own */
    for (i = 0; s[i].name; i++)
        free(s[i].name);
    free(s);
}

int vault_prune_plan(VSnap *snaps, int n, int *keep)
{
    long long hour_buckets[24], day_buckets[30], week_buckets[12];
    int nh = 0, nd = 0, nw = 0, kept = 0, i;
    memset(hour_buckets, -1, sizeof(hour_buckets));
    memset(day_buckets, -1, sizeof(day_buckets));
    memset(week_buckets, -1, sizeof(week_buckets));

    for (i = 0; i < n; i++) {
        long long hour = snaps[i].ts / 3600;
        long long day = snaps[i].ts / 86400;
        long long week = snaps[i].ts / 604800;
        int slot, seen = 0, j;

        keep[i] = 0;
        for (j = 0; j < nh; j++)
            if (hour_buckets[j] == hour)
                seen = 1;
        if (!seen && nh < 24) {
            hour_buckets[nh++] = hour;
            keep[i] = 1;
            kept++;
            continue;
        }
        seen = 0;
        for (j = 0; j < nd; j++)
            if (day_buckets[j] == day)
                seen = 1;
        if (!seen && nd < 30) {
            day_buckets[nd++] = day;
            keep[i] = 1;
            kept++;
            continue;
        }
        seen = 0;
        for (j = 0; j < nw; j++)
            if (week_buckets[j] == week)
                seen = 1;
        if (!seen && nw < 12) {
            week_buckets[nw++] = week;
            keep[i] = 1;
            kept++;
            continue;
        }
        slot = 0;
        (void)slot;
    }
    return kept;
}

void vault_render(AuraCanvas *c, int x, int y, int w, int h,
                  VSnap *snaps, int n, const int *keep, int selected)
{
    int i;
    ui_window(c, x, y, w, h, "Aura Vault", true);
    for (i = 0; i < n && i < 10; i++) {
        char row[128], tsbuf[64];
        time_t t = (time_t)snaps[i].ts;
        struct tm tm;
        localtime_r(&t, &tm);
        strftime(tsbuf, sizeof(tsbuf), "%b %d, %H:%M", &tm);
        snprintf(row, sizeof(row), "%s", tsbuf);
        ui_row(c, x + 20, y + AURA_WINDOW_TITLEBAR_HEIGHT + 12 + i * 30,
               w - 40, row, keep && keep[i] ? "Kept" : "To prune",
               i == selected);
    }
}
