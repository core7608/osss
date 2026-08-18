/* Aura OS — aura-appcenter: one-click catalog installer. GPL-3.0-or-later. */
#ifndef AURA_APPCENTER_H
#define AURA_APPCENTER_H

#include "ui.h"

typedef struct {
    char *id;
    char *name;
    char *summary;
    char *category;
    char *license;
    char *website;
    char *url;
    char *type;   /* exe | msi */
    long long size;
    char *sha256; /* pinned by CI when the store is mirrored */
} AppEntry;

/* Load every catalog manifest (TOML) from dir. */
int ac_load(const char *dir, AppEntry ***out);
void ac_entries_free(AppEntry **apps);

/* Is the app already installed? (install records under
 * <compat_root>/install, matched by name or by the catalog id.) */
int ac_installed(const AppEntry *a, const char *compat_root);

/* Verify a downloaded installer against the pinned checksum
 * (empty checksum = skip verification). */
int ac_verify(const char *file, const char *sha256_hex);

/* The install command: the silent launcher shim does everything. */
char **ac_install_argv(const AppEntry *a, const char *file);

void appcenter_render(AuraCanvas *c, int x, int y, int w, int h,
                      AppEntry **apps, int n, const char *compat_root,
                      int selected);

#endif
