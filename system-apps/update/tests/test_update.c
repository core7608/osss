/* Aura OS — aura-update unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "tokens.h"
#include "../update.h"
#include "../../aura-ui/ui.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

int main(void)
{
    char path[256], slot[256];
    UpdManifest m = { 0 };

    printf("aura-update tests\n");

    /* manifest parse */
    snprintf(path, sizeof(path), "/tmp/aura-man-%d", (int)getpid());
    { FILE *f = fopen(path, "w");
      if (f) fputs("version = \"1.5.0\"\nurl = \"https://updates.aura-os.dev/1.5.0\"\nsha256 = \"abc123\"\n", f);
      if (f) fclose(f); }
    CHECK(upd_manifest_load(path, &m) == 0);
    CHECK(!strcmp(m.version, "1.5.0"));
    CHECK(!strcmp(m.sha256, "abc123"));
    unlink(path);
    CHECK(upd_manifest_load("/nonexistent", &m) != 0);

    /* A/B slot flip A -> B -> A */
    snprintf(slot, sizeof(slot), "/tmp/aura-slot-%d", (int)getpid());
    CHECK(upd_slot_read(slot) == 'A'); /* default when missing */
    CHECK(upd_slot_write(slot, 'A') == 0);
    CHECK(upd_slot_read(slot) == 'A');
    CHECK(upd_slot_next('A') == 'B');
    CHECK(upd_slot_write(slot, upd_slot_next('A')) == 0);
    CHECK(upd_slot_read(slot) == 'B');
    CHECK(upd_slot_next('B') == 'A');
    unlink(slot);

    /* render stages differ: READY shows a restart button (accent px) */
    {
        AuraCanvas *a = ui_canvas(820, 480, (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        AuraCanvas *b = ui_canvas(820, 480, (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        int acc_a = 0, acc_b = 0, i;
        update_render(a, 20, 20, 780, 440, U_IDLE, "1.0", 0);
        update_render(b, 20, 20, 780, 440, U_READY, "1.1", 100);
        for (i = 0; i < a->w * a->h; i++) {
            /* accent blue pixels (button) */
            if (a->pix[i].b > 200 && a->pix[i].r < 60)
                acc_a++;
            if (b->pix[i].b > 200 && b->pix[i].r < 60)
                acc_b++;
        }
        CHECK(acc_a == 0);
        CHECK(acc_b > 1000);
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
