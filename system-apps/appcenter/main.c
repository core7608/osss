/* Aura OS — aura-appcenter CLI. GPL-3.0-or-later. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "appcenter.h"
#include "ui.h"
#include "tokens.h"

static const char *catalog_dir(void)
{
    static char buf[512];
    const char *env = getenv("AURA_COMPAT_ROOT");
    if (env && *env)
        snprintf(buf, sizeof(buf), "%s/catalog", env);
    else
        snprintf(buf, sizeof(buf), "/usr/lib/aura/.compat/catalog");
    return buf;
}

int main(int argc, char **argv)
{
    AppEntry **apps = NULL;
    int n, i;
    const char *compat = getenv("AURA_COMPAT_ROOT");
    if (!compat || !*compat)
        compat = "/usr/lib/aura/.compat";

    if (argc >= 2 && !strcmp(argv[1], "list")) {
        n = ac_load(catalog_dir(), &apps);
        if (n < 0) {
            fprintf(stderr, "aura-appcenter: no catalog available\n");
            return 1;
        }
        for (i = 0; apps[i]; i++)
            printf("%-12s %-20s %-16s %s\n", apps[i]->id, apps[i]->name,
                   apps[i]->category,
                   ac_installed(apps[i], compat) ? "(installed)" : "");
        ac_entries_free(apps);
        return 0;
    }
    if (argc >= 3 && !strcmp(argv[1], "plan") ) {
        n = ac_load(catalog_dir(), &apps);
        for (i = 0; apps && apps[i]; i++) {
            if (!strcmp(apps[i]->id, argv[2])) {
                char **av = ac_install_argv(apps[i], "/tmp/download.exe");
                printf("aura-appcenter: install plan for %s:\n", apps[i]->name);
                printf("  %s %s %s\n", av[0], av[1], av[2]);
                free(av[0]); free(av[1]); free(av[2]); free(av);
                ac_entries_free(apps);
                return 0;
            }
        }
        fprintf(stderr, "aura-appcenter: unknown app '%s'\n", argv[2]);
        ac_entries_free(apps);
        return 1;
    }
    if (argc >= 3 && !strcmp(argv[1], "--render")) {
        AuraCanvas *c = ui_canvas(980, 620,
                                  ui_dark ? (AuraColor)AURA_COLOR_DARK_BACKGROUND
                                          : (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        n = ac_load(catalog_dir(), &apps);
        if (!c)
            return 1;
        appcenter_render(c, 10, 10, 960, 600, apps, n, compat, 0);
        ui_save_ppm(c, argv[2]);
        ui_canvas_free(c);
        ac_entries_free(apps);
        return 0;
    }
    fprintf(stderr,
            "aura-appcenter — the Aura OS app store\n"
            "usage: aura-appcenter list\n"
            "       aura-appcenter plan <id>\n"
            "       aura-appcenter --render <out.ppm>\n");
    return 2;
}
