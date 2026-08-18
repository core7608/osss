/* Aura OS — aura-guard unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <string.h>

#include "tokens.h"
#include "../guard.h"
#include "../../aura-ui/ui.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

int main(void)
{
    printf("aura-guard tests\n");

    CHECK(guard_decision("yes") == 1);
    CHECK(guard_decision("Y") == 1);
    CHECK(guard_decision("open") == 1);
    CHECK(guard_decision("no") == 0);
    CHECK(guard_decision("cancel") == 0);
    CHECK(guard_decision("maybe") == -1);
    CHECK(guard_decision(NULL) == -1);

    /* the dialog dims the window and draws a centered surface */
    {
        AuraCanvas *c = ui_canvas(760, 480, (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        int i, center_lit = 0, dimmed = 0;
        guard_render(c, 10, 10, 740, 460, "photo.exe", "https://x/dl");
        for (i = 0; i < c->w * c->h; i++) {
            int cx = i % c->w, cy = i / c->w;
            if (cx > c->w / 2 - 100 && cx < c->w / 2 + 100 &&
                cy > c->h / 2 - 40 && cy < c->h / 2 + 40)
                center_lit += c->pix[i].r > 200 && c->pix[i].g > 200;
            /* corners outside the dialog are dimmed (darker than 245) */
            if (cx < 60 && cy < 60 && c->pix[i].r < 240)
                dimmed++;
        }
        CHECK(center_lit > 1000);
        CHECK(dimmed > 300);
        ui_canvas_free(c);
    }

    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
