/* Aura OS — aura-about unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <string.h>

#include "tokens.h"
#include "../about.h"
#include "../../aura-ui/ui.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

int main(void)
{
    Fact *facts = NULL;
    int n, i;

    printf("aura-about tests\n");

    /* product identity: the main panel carries ONLY Aura branding */
    CHECK(strstr(about_main_text(), "Aura OS") != NULL);
    CHECK(strstr(about_main_text(), "Linux") == NULL);
    CHECK(strstr(about_main_text(), "GNU") == NULL);
    CHECK(strstr(about_main_text(), "systemd") == NULL);

    /* the buried legal page carries the GPL disclosure (required) */
    CHECK(strstr(about_legal_text(), "Linux kernel") != NULL);
    CHECK(strstr(about_legal_text(), "GPL-2.0") != NULL);
    CHECK(strstr(about_legal_text(), "Wine") != NULL);

    n = about_facts(&facts);
    CHECK(n == 4);
    CHECK(!strcmp(facts[3].key, "Version"));
    CHECK(!strcmp(facts[3].value, "1.0 (Horizon)"));
    for (i = 0; i < n; i++)
        CHECK(facts[i].value != NULL && *facts[i].value);

    /* render: legal page shows more text rows than the main page */
    {
        AuraCanvas *a = ui_canvas(720, 460, (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        AuraCanvas *b = ui_canvas(720, 460, (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        int dark_a = 0, dark_b = 0;
        about_render(a, 20, 20, 680, 420, 0, facts);
        about_render(b, 20, 20, 680, 420, 1, facts);
        for (i = 0; i < a->w * a->h; i++) {
            if (a->pix[i].r < 120 && a->pix[i].g < 120 && a->pix[i].b < 120)
                dark_a++;
            if (b->pix[i].r < 120 && b->pix[i].g < 120 && b->pix[i].b < 120)
                dark_b++;
        }
        CHECK(dark_a > 100);   /* title + facts glyphs */
        CHECK(dark_b > dark_a); /* the legal page is text-heavy */
        ui_canvas_free(a);
        ui_canvas_free(b);
    }

    about_facts_free(facts);
    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
