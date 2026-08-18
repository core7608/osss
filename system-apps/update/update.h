/* Aura OS — aura-update: Software Update (wraps the package manager
 * invisibly). GPL-3.0-or-later. */
#ifndef AURA_UPDATE_H
#define AURA_UPDATE_H

#include "ui.h"

typedef enum {
    U_IDLE,
    U_CHECKING,
    U_AVAILABLE,
    U_DOWNLOADING,
    U_READY,   /* "Restart to finish updating" */
} UpdStage;

typedef struct {
    char version[64];
    char url[512];
    char sha256[128];
} UpdManifest;

/* Parse /etc/aura/update-manifest (version/url/sha256). */
int upd_manifest_load(const char *path, UpdManifest *m);

/* A/B boot slots: reads the current slot ('A'/'B'), returns the next. */
char upd_slot_read(const char *path);
char upd_slot_next(char current);
int upd_slot_write(const char *path, char slot);

void update_render(AuraCanvas *c, int x, int y, int w, int h,
                   UpdStage stage, const char *version, int pct);

#endif
