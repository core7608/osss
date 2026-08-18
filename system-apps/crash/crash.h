/* Aura OS — aura-crash: the crash reporter (.aura-crash records).
 * GPL-3.0-or-later. */
#ifndef AURA_CRASH_H
#define AURA_CRASH_H

#include "ui.h"

typedef struct {
    char *name;
    char *message;
    char *file;
    long long timestamp;
    int signal;
    int exit_status;
} CrashRec;

/* Parse one .aura-crash record (Aura's own JSON format). */
int crash_parse(const char *text, CrashRec *r);
void crash_rec_free(CrashRec *r);

/* Scan a directory for *.aura-crash files (newest first). */
int crash_scan(const char *dir, CrashRec ***out);
void crash_recs_free(CrashRec **rs);

void crash_render(AuraCanvas *c, int x, int y, int w, int h,
                  CrashRec **rs, int n, int selected);

#endif
