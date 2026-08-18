/* Aura OS — aura-files unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "tokens.h"
#include "../files.h"
#include "../../aura-ui/ui.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

int main(void)
{
    char home[256], err[256], real[512];
    char path[512];
    FsEntry **entries = NULL;
    int n, i, found_secret = 0, found_visible = 0;

    printf("aura-files tests\n");

    /* fixture home */
    snprintf(home, sizeof(home), "/tmp/aura-fs-test-%d", (int)getpid());
    mkdir(home, 0755);
    snprintf(path, sizeof(path), "%s/Documents", home);
    mkdir(path, 0755);
    snprintf(path, sizeof(path), "%s/test", home);
    mkdir(path, 0755);
    snprintf(path, sizeof(path), "%s/test/Desktop", home);
    mkdir(path, 0755);
    setenv("HOME", home, 1);

    /* visible file + hidden dotfile + shell config */
    snprintf(path, sizeof(path), "%s/Documents/notes.txt", home);
    { FILE *f = fopen(path, "w"); if (f) { fputs("hi", f); fclose(f); } }
    snprintf(path, sizeof(path), "%s/Documents/.secret", home);
    { FILE *f = fopen(path, "w"); if (f) { fputs("x", f); fclose(f); } }
    snprintf(path, sizeof(path), "%s/Documents/.bashrc", home);
    { FILE *f = fopen(path, "w"); if (f) { fputs("x", f); fclose(f); } }
    snprintf(path, sizeof(path), "%s/Documents/app.exe", home);
    { FILE *f = fopen(path, "w"); if (f) { fputs("MZ", f); fclose(f); } }

    /* alias resolution */
    CHECK(fs_resolve("/Users/test/Desktop", real, sizeof(real), err,
                     sizeof(err)) == 0);
    CHECK(strstr(real, "/Desktop") != NULL);
    CHECK(fs_resolve("Documents", real, sizeof(real), err, sizeof(err)) == 0);

    /* system paths are unreachable */
    CHECK(fs_resolve("/etc/passwd", real, sizeof(real), err,
                     sizeof(err)) != 0);
    CHECK(strstr(err, "outside") != NULL || strstr(err, "system") != NULL);

    /* escape attempts are unreachable: resolving outside the whitelist
     * must fail with the friendly message (the path resolves to an
     * existing system file, but it is outside the user's folders) */
    CHECK(fs_resolve("../../etc/passwd", real, sizeof(real), err,
                     sizeof(err)) != 0);
    CHECK(strstr(err, "outside") != NULL || strstr(err, "system") != NULL);

    /* the virtual Applications folder resolves to the compat store */
    {
        char apps[512], rec[600];
        snprintf(apps, sizeof(apps), "/tmp/aura-apps-test-%d", (int)getpid());
        mkdir(apps, 0755);
        setenv("AURA_COMPAT_ROOT", apps, 1);
        snprintf(rec, sizeof(rec), "%s/install", apps);
        mkdir(rec, 0755);
        snprintf(rec, sizeof(rec), "%s/install/x.toml", apps);
        { FILE *f = fopen(rec, "w");
          if (f) { fputs("name = \"Notepad++\"\n", f); fclose(f); } }
        CHECK(fs_resolve("/Applications", real, sizeof(real), err,
                         sizeof(err)) == 0);
        CHECK(strstr(real, "install") != NULL);
        n = fs_list(real, &entries);
        CHECK(n == 1 && entries[0] && !strcmp(entries[0]->name, "Notepad++"));
        fs_entries_free(entries);
        entries = NULL;
    }

    /* listing hides dotfiles and shell configs */
    CHECK(fs_resolve("Documents", real, sizeof(real), err, sizeof(err)) == 0);
    n = fs_list(real, &entries);
    CHECK(n == 2); /* notes.txt + app.exe only */
    for (i = 0; entries && entries[i]; i++) {
        if (!strcmp(entries[i]->name, ".secret") ||
            !strcmp(entries[i]->name, ".bashrc"))
            found_secret = 1;
        if (!strcmp(entries[i]->name, "notes.txt"))
            found_visible = 1;
    }
    CHECK(!found_secret && found_visible);
    fs_entries_free(entries);

    /* render: window pixels differ from background */
    {
        AuraCanvas *c = ui_canvas(900, 560, (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        int lit = 0;
        CHECK(c != NULL);
        files_render(c, 20, 20, 860, 520, NULL, 0, 0);
        for (i = 0; i < c->w * c->h; i++)
            if (c->pix[i].r > 240 && c->pix[i].g > 240 && c->pix[i].b > 240)
                lit++;
        CHECK(lit > 5000);
        ui_canvas_free(c);
    }

    snprintf(path, sizeof(path), "rm -rf %s", home);
    system(path);
    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
