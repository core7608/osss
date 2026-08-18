/* Aura OS — aura-files: virtual-view file manager. GPL-3.0-or-later.
 *
 * The real filesystem is *mapped*, not shown:
 *   - the sidebar offers exactly four roots: Desktop, Documents, Downloads,
 *     Applications — nothing else;
 *   - dotfiles and shell configs are structurally invisible;
 *   - "/Applications" is virtual: it aggregates the compat layer's install
 *     records (installed Windows apps) — never a raw directory;
 *   - path resolution is whitelisted: realpath() must stay inside one of
 *     the allowed roots, so "/..", symlinks and /etc are unreachable.
 */
#define _GNU_SOURCE
#include "tokens.h"
#include "files.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ui.h"

const char *FS_SIDEBAR[4] = {
    "Desktop", "Documents", "Downloads", "Applications"
};

static const char *hidden_names[] = {
    ".bashrc", ".bash_profile", ".profile", ".zshrc", ".zshenv",
    ".zprofile", ".cshrc", ".tcshrc", ".vimrc", ".inputrc", ".config",
    ".cache", ".local", NULL
};

static const char *compat_install_dir(void)
{
    static char buf[512];
    const char *env = getenv("AURA_COMPAT_ROOT");
    if (env && *env) {
        snprintf(buf, sizeof(buf), "%s/install", env);
    } else {
        snprintf(buf, sizeof(buf), "/usr/lib/aura/.compat/install");
    }
    return buf;
}

static const char *home_dir(void)
{
    static char buf[512];
    const char *h = getenv("HOME");
    if (!h || !*h)
        h = "/home/user";
    snprintf(buf, sizeof(buf), "%s", h);
    return buf;
}

/* ------------------------------------------------------------------ */

static int path_under(const char *path, const char *root)
{
    size_t n = strlen(root);
    return strncmp(path, root, n) == 0 &&
           (path[n] == '\0' || path[n] == '/');
}

static int allowed_root(const char *real)
{
    char buf[512];
    const char *h = home_dir();
    if (path_under(real, h))
        return 1;
    /* Documents/Downloads/Desktop must be inside home anyway; the compat
     * install store is the one extra whitelisted location. */
    snprintf(buf, sizeof(buf), "%s", compat_install_dir());
    if (path_under(real, buf))
        return 1;
    return 0;
}

int fs_resolve(const char *alias_path, char *out, size_t outsz,
               char *err, size_t errsz)
{
    char real[1024];
    const char *h = home_dir();

    if (!alias_path || !*alias_path) {
        snprintf(err, errsz, "no location given");
        return -1;
    }
    if (!strcmp(alias_path, "/") || !strcmp(alias_path, "/Users")) {
        snprintf(out, outsz, "%s", h);
        return 0;
    }
    if (!strncmp(alias_path, "/Applications", 13)) {
        if (alias_path[13] == '\0') {
            snprintf(out, outsz, "%s", compat_install_dir());
            return 0;
        }
        snprintf(err, errsz, "the Applications folder holds installed apps only");
        return -1;
    }
    if (!strncmp(alias_path, "/Users/", 7)) {
        snprintf(real, sizeof(real), "%s/%s", h, alias_path + 7);
    } else if (alias_path[0] == '/') {
        snprintf(err, errsz, "that location is outside your folders");
        return -1;
    } else {
        snprintf(real, sizeof(real), "%s/%s", h, alias_path);
    }

    /* whitelist: resolved path must stay inside home (or the app store) */
    {
        char canon[1024];
        if (!realpath(real, canon)) {
            snprintf(err, errsz, "no such location");
            return -1;
        }
        if (!allowed_root(canon)) {
            snprintf(err, errsz,
                     "that location is outside your folders (system paths "
                     "are not shown)");
            return -1;
        }
        snprintf(out, outsz, "%s", canon);
    }
    return 0;
}

/* ------------------------------------------------------------------ */

static int is_hidden(const char *name)
{
    int i;
    if (name[0] == '.')
        return 1;
    for (i = 0; hidden_names[i]; i++)
        if (!strcmp(name, hidden_names[i]))
            return 1;
    return 0;
}

static const char *kind_of(const char *name, int is_dir)
{
    const char *dot;
    if (is_dir)
        return "Folder";
    dot = strrchr(name, '.');
    if (!dot)
        return "File";
    if (!strcasecmp(dot, ".exe"))
        return "Windows application";
    if (!strcasecmp(dot, ".msi"))
        return "Installer package";
    if (!strcasecmp(dot, ".bat"))
        return "Batch script";
    if (!strcasecmp(dot, ".png") || !strcasecmp(dot, ".jpg") ||
        !strcasecmp(dot, ".gif") || !strcasecmp(dot, ".webp"))
        return "Image";
    if (!strcasecmp(dot, ".mp3") || !strcasecmp(dot, ".flac") ||
        !strcasecmp(dot, ".wav"))
        return "Music";
    if (!strcasecmp(dot, ".mp4") || !strcasecmp(dot, ".mkv") ||
        !strcasecmp(dot, ".avi"))
        return "Video";
    if (!strcasecmp(dot, ".pdf"))
        return "Document";
    if (!strcasecmp(dot, ".txt") || !strcasecmp(dot, ".md"))
        return "Text";
    if (!strcasecmp(dot, ".zip") || !strcasecmp(dot, ".7z") ||
        !strcasecmp(dot, ".rar"))
        return "Archive";
    return "File";
}

static int cmp_entries(const void *a, const void *b)
{
    const FsEntry *x = *(const FsEntry *const *)a;
    const FsEntry *y = *(const FsEntry *const *)b;
    if (x->is_dir != y->is_dir)
        return y->is_dir - x->is_dir;
    return strcasecmp(x->name, y->name);
}

static int list_real_dir(const char *path, FsEntry ***out)
{
    DIR *d = opendir(path);
    struct dirent *de;
    FsEntry **list = NULL;
    int n = 0, cap = 0;

    if (!d)
        return -1;
    while ((de = readdir(d))) {
        FsEntry *e;
        struct stat st;
        char full[1024];

        if (is_hidden(de->d_name))
            continue;
        snprintf(full, sizeof(full), "%s/%s", path, de->d_name);
        if (stat(full, &st) != 0)
            continue;
        e = calloc(1, sizeof(*e));
        e->name = strdup(de->d_name);
        e->is_dir = S_ISDIR(st.st_mode);
        e->size = e->is_dir ? 0 : (long long)st.st_size;
        e->kind = strdup(kind_of(de->d_name, e->is_dir));
        if (n == cap) {
            cap = cap ? cap * 2 : 16;
            list = realloc(list, (size_t)cap * sizeof(*list));
        }
        list[n++] = e;
    }
    closedir(d);
    if (n == 0) {
        *out = calloc(1, sizeof(**out));
        **out = NULL;
        return 0;
    }
    qsort(list, (size_t)n, sizeof(*list), cmp_entries);
    list = realloc(list, ((size_t)n + 1) * sizeof(*list));
    list[n] = NULL;
    *out = list;
    return n;
}

/* The virtual Applications folder: installed Windows apps, one entry per
 * install record (name field), never the raw tree. */
static int list_virtual_apps(const char *path, FsEntry ***out)
{
    DIR *d = opendir(path);
    struct dirent *de;
    FsEntry **list = NULL;
    int n = 0, cap = 0;

    if (!d)
        return -1;
    while ((de = readdir(d))) {
        char full[1024];
        FILE *f;
        char line[512];
        FsEntry *e = NULL;

        if (de->d_name[0] == '.')
            continue;
        snprintf(full, sizeof(full), "%s/%s", path, de->d_name);
        f = fopen(full, "r");
        if (!f)
            continue;
        while (fgets(line, sizeof(line), f)) {
            char key[64], val[256];
            if (sscanf(line, " %63[^=]= \"%255[^\"]\"", key, val) == 2) {
                char *k = key + strlen(key);
                while (k > key && (k[-1] == ' ' || k[-1] == '\t'))
                    k--;
                *k = '\0';
            }
            if (!strcmp(key, "name")) {
                e = calloc(1, sizeof(*e));
                e->name = strdup(val);
                e->kind = strdup("Application");
                e->is_dir = 0;
                break;
            }
        }
        fclose(f);
        if (!e)
            continue;
        if (n == cap) {
            cap = cap ? cap * 2 : 16;
            list = realloc(list, (size_t)cap * sizeof(*list));
        }
        list[n++] = e;
    }
    closedir(d);
    qsort(list, (size_t)n, sizeof(*list), cmp_entries);
    list = realloc(list, ((size_t)n + 1) * sizeof(*list));
    list[n] = NULL;
    *out = list;
    return n;
}

int fs_list(const char *real_path, FsEntry ***out)
{
    char apps[512];
    snprintf(apps, sizeof(apps), "%s", compat_install_dir());
    if (!strcmp(real_path, apps))
        return list_virtual_apps(real_path, out);
    return list_real_dir(real_path, out);
}

void fs_entries_free(FsEntry **e)
{
    int i;
    if (!e)
        return;
    for (i = 0; e[i]; i++) {
        free(e[i]->name);
        free(e[i]->kind);
        free(e[i]);
    }
    free(e);
}

/* ------------------------------------------------------------------ */

void files_render(AuraCanvas *c, int x, int y, int w, int h,
                  FsEntry **entries, int n, int selected)
{
    int i;
    char sizebuf[32];
    ui_window(c, x, y, w, h, "Files", true);
    ui_sidebar(c, x + 10, y + AURA_WINDOW_TITLEBAR_HEIGHT + 6, 130,
               h - AURA_WINDOW_TITLEBAR_HEIGHT - 16, FS_SIDEBAR, 4, 0);
    for (i = 0; i < n && i < 12; i++) {
        if (entries[i]->is_dir)
            snprintf(sizebuf, sizeof(sizebuf), "%s", entries[i]->kind);
        else if (entries[i]->size >= 1024 * 1024)
            snprintf(sizebuf, sizeof(sizebuf), "%s  %.1f MB", entries[i]->kind,
                     (double)entries[i]->size / (1024 * 1024));
        else if (entries[i]->size >= 1024)
            snprintf(sizebuf, sizeof(sizebuf), "%s  %lld KB", entries[i]->kind,
                     entries[i]->size / 1024);
        else
            snprintf(sizebuf, sizeof(sizebuf), "%s", entries[i]->kind);
        ui_row(c, x + 150, y + AURA_WINDOW_TITLEBAR_HEIGHT + 10 + i * 27,
               w - 170, entries[i]->name, sizebuf, i == selected);
    }
}
