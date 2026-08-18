/* Aura OS — aura-appcenter unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "tokens.h"
#include "../appcenter.h"
#include "../../aura-ui/ui.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

int main(void)
{
    char dir[256], compat[256], path[600];
    AppEntry **apps = NULL;
    int n, i;

    printf("aura-appcenter tests\n");

    snprintf(dir, sizeof(dir), "/tmp/aura-cat-test-%d", (int)getpid());
    snprintf(compat, sizeof(compat), "/tmp/aura-compat-test-%d",
             (int)getpid());
    {
        char cmd[700];
        snprintf(cmd, sizeof(cmd),
                 "rm -rf %s %s && mkdir -p %s %s/install", dir, compat, dir,
                 compat);
        system(cmd);
    }
    snprintf(path, sizeof(path), "%s/demo.toml", dir);
    {
        FILE *f = fopen(path, "w");
        if (f)
            fputs("id = \"demo\"\n"
                  "name = \"Demo App\"\n"
                  "summary = \"A demo.\"\n"
                  "category = \"Utilities\"\n"
                  "license = \"GPL-3.0-or-later\"\n"
                  "website = \"https://example.com\"\n"
                  "installer = { url = \"https://example.com/demo.exe\", "
                  "type = \"exe\", size = 123456, sha256 = \"\" }\n", f);
        if (f)
            fclose(f);
    }
    snprintf(path, sizeof(path), "%s/pack.toml", dir);
    {
        FILE *f = fopen(path, "w");
        if (f)
            fputs("id = \"pack\"\n"
                  "name = \"Pack\"\n"
                  "summary = \"P.\"\n"
                  "category = \"Tools\"\n"
                  "installer = { url = \"https://example.com/pack.msi\", "
                  "type = \"msi\", size = 999, sha256 = \"\" }\n", f);
        if (f)
            fclose(f);
    }
    snprintf(path, sizeof(path), "%s/junk.txt", dir);
    { FILE *f = fopen(path, "w"); if (f) fclose(f); }

    n = ac_load(dir, &apps);
    CHECK(n == 2);
    CHECK(apps[0] && !strcmp(apps[0]->id, "demo"));
    CHECK(apps[0]->size == 123456);
    CHECK(apps[1] && !strcmp(apps[1]->type, "msi"));

    /* installed detection via install records */
    CHECK(ac_installed(apps[0], compat) == 0);
    snprintf(path, sizeof(path), "%s/install/abc.toml", compat);
    { FILE *f = fopen(path, "w");
      if (f) { fputs("name = \"Demo App\"\n", f); fclose(f); } }
    CHECK(ac_installed(apps[0], compat) == 1);
    CHECK(ac_installed(apps[1], compat) == 0);

    /* install plan argv */
    {
        char **av = ac_install_argv(apps[0], "/x/demo.exe");
        CHECK(av && !strcmp(av[0], "aura-exec") && !strcmp(av[1], "--yes") &&
              !strcmp(av[2], "/x/demo.exe") && av[3] == NULL);
        free(av[0]); free(av[1]); free(av[2]); free(av);
    }

    /* empty-pin verification passes; unknown file fails */
    CHECK(ac_verify("/nonexistent", "") == 0);
    CHECK(ac_verify("/nonexistent", "abc123") == -1);

    /* render: selected card ring visible */
    {
        AuraCanvas *c = ui_canvas(980, 620, (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        int lit = 0;
        appcenter_render(c, 10, 10, 960, 600, apps, n, compat, 0);
        for (i = 0; i < c->w * c->h; i++)
            if (c->pix[i].r > 240 && c->pix[i].g > 240 && c->pix[i].b > 240)
                lit++;
        CHECK(lit > 3000);
        ui_canvas_free(c);
    }

    ac_entries_free(apps);
    {
        char cmd[700];
        snprintf(cmd, sizeof(cmd), "rm -rf %s %s", dir, compat);
        system(cmd);
    }
    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
