/* Aura OS — aura-files: the file manager (Finder-style virtual views).
 * GPL-3.0-or-later. */
#ifndef AURA_FILES_H
#define AURA_FILES_H

#include "ui.h"

typedef struct {
    char *name;
    char *kind;
    long long size;
    int is_dir;
} FsEntry;

typedef struct {
    char *alias;   /* user-facing alias, e.g. "/Applications" */
    char *label;
    int virtual_apps; /* 1 = aggregate compat install records */
} FsRoot;

/* The four user-facing roots — everything else is structurally unreachable. */
extern const char *FS_SIDEBAR[4];

/* Resolve an alias path to a real path. On failure returns -1 with a
 * friendly message. Never resolves outside the whitelisted roots. */
int fs_resolve(const char *alias_path, char *out, size_t outsz,
               char *err, size_t errsz);

/* List a real directory (or the virtual Applications store). Skips every
 * dotfile and all shell config files. Returns entries (dirs first). */
int fs_list(const char *real_path, FsEntry ***out);
void fs_entries_free(FsEntry **e);

/* Render the app window: sidebar + rows. */
void files_render(AuraCanvas *c, int x, int y, int w, int h,
                  FsEntry **entries, int n, int selected);

#endif
