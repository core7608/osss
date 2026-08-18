/* Aura OS — aura-files CLI. GPL-3.0-or-later. */
#include <stdio.h>
#include <string.h>

#include "files.h"
#include "ui.h"
#include "tokens.h"

static int list_cmd(const char *alias)
{
    char real[1024], err[256];
    FsEntry **entries = NULL;
    int n, i;

    if (fs_resolve(alias, real, sizeof(real), err, sizeof(err)) != 0) {
        fprintf(stderr, "aura-files: %s\n", err);
        return 1;
    }
    n = fs_list(real, &entries);
    if (n < 0) {
        fprintf(stderr, "aura-files: cannot open %s\n", alias);
        return 1;
    }
    for (i = 0; entries[i]; i++)
        printf("%-28s %s\n", entries[i]->name, entries[i]->kind);
    fs_entries_free(entries);
    return 0;
}

int main(int argc, char **argv)
{
    int i;

    if (argc >= 2 && !strcmp(argv[1], "list") && argc >= 3)
        return list_cmd(argv[2]);
    if (argc >= 2 && !strcmp(argv[1], "resolve") && argc >= 3) {
        char real[1024], err[256];
        if (fs_resolve(argv[2], real, sizeof(real), err, sizeof(err)) != 0) {
            fprintf(stderr, "aura-files: %s\n", err);
            return 1;
        }
        printf("%s\n", real);
        return 0;
    }
    if (argc >= 3 && !strcmp(argv[1], "--render")) {
        AuraCanvas *c = ui_canvas(900, 560,
                                  ui_dark ? (AuraColor)AURA_COLOR_DARK_BACKGROUND
                                          : (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        FsEntry **entries = NULL;
        int n;
        char real[1024], err[256] = "";
        if (fs_resolve("Desktop", real, sizeof(real), err, sizeof(err)) == 0)
            n = fs_list(real, &entries);
        else
            n = 0;
        if (!c)
            return 1;
        files_render(c, 20, 20, 860, 520, entries, n, 0);
        ui_save_ppm(c, argv[2]);
        ui_canvas_free(c);
        fs_entries_free(entries);
        return 0;
    }
    fprintf(stderr,
            "aura-files — the Aura OS file manager\n"
            "usage: aura-files list <location>       (Desktop, Documents, ...)\n"
            "       aura-files resolve <location>\n"
            "       aura-files --render <out.ppm>\n");
    (void)i;
    return 2;
}
