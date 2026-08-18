/* Aura OS — aura-settings unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "tokens.h"
#include "../settings.h"
#include "../../aura-ui/ui.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

int main(void)
{
    int n = 0, i;
    SSection **secs = settings_registry(&n);
    char path[256];

    printf("aura-settings tests\n");

    /* every section has at least one item; ids are unique */
    {
        int total = 0, j, k, dup = 0;
        for (i = 0; secs[i]; i++) {
            CHECK(secs[i]->n >= 1);
            total += secs[i]->n;
            for (j = 0; j < secs[i]->n; j++)
                for (k = j + 1; k < secs[i]->n; k++)
                    if (!strcmp(secs[i]->items[j]->id,
                                secs[i]->items[k]->id))
                        dup = 1;
        }
        CHECK(!dup);
        CHECK(i == 15); /* the full essential registry */
        CHECK(total >= 20);
    }

    /* get/set roundtrip */
    CHECK(!strcmp(settings_get(secs, "dock.magnify"), "1"));
    CHECK(settings_set(secs, "dock.magnify", "0") == 0);
    CHECK(!strcmp(settings_get(secs, "dock.magnify"), "0"));
    CHECK(settings_set(secs, "nope.x", "1") != 0);

    /* persistence roundtrip */
    snprintf(path, sizeof(path), "/tmp/aura-set-test-%d.conf",
             (int)getpid());
    settings_set(secs, "sound.volume", "42");
    CHECK(settings_save(secs, path) == 0);
    CHECK(settings_set(secs, "sound.volume", "1") == 0);
    CHECK(settings_load(secs, path) == 0);
    CHECK(!strcmp(settings_get(secs, "sound.volume"), "42"));
    unlink(path);

    /* developer mode gates the hidden Dev Console */
    CHECK(settings_developer_mode(secs) == 0);
    CHECK(settings_developer_unlock(secs) == 0);
    CHECK(settings_developer_mode(secs) == 1);
    CHECK(settings_set(secs, "developer.mode", "0") == 0);
    CHECK(settings_developer_mode(secs) == 0);

    /* render check: toggle ON vs OFF must differ in pixels */
    {
        AuraCanvas *a = ui_canvas(960, 600, (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        AuraCanvas *b = ui_canvas(960, 600, (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        int diff = 0;
        settings_set(secs, "bluetooth.on", "1");
        settings_render(a, 10, 10, 940, 580, secs, 4);
        settings_set(secs, "bluetooth.on", "0");
        settings_render(b, 10, 10, 940, 580, secs, 4);
        for (i = 0; i < a->w * a->h; i++)
            if (a->pix[i].b != b->pix[i].b || a->pix[i].r != b->pix[i].r)
                diff++;
        CHECK(diff > 100); /* the switch visibly changed state */
        ui_canvas_free(a);
        ui_canvas_free(b);
    }

    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
