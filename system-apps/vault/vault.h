/* Aura OS — aura-vault: Time-Machine-style visual backups. GPL-3.0-or-later. */
#ifndef AURA_VAULT_H
#define AURA_VAULT_H

#include "ui.h"

typedef struct {
    long long ts;   /* unix time */
    char *name;     /* aura-<epoch> */
} VSnap;

/* Parse the snapshot directory (aura-<epoch> entries, newest first). */
int vault_snaps(const char *dir, VSnap **out); /* array of structs */
void vault_snaps_free(VSnap *s);

/* Retention plan: keep the last 24 hourly, 30 daily, 12 weekly.
 * keep[i] = 1 for every snapshot to retain. Returns kept count. */
int vault_prune_plan(VSnap *snaps, int n, int *keep);

void vault_render(AuraCanvas *c, int x, int y, int w, int h,
                  VSnap *snaps, int n, const int *keep, int selected);

#endif
