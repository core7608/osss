/* Aura OS — l10n framework unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../aura-ui/l10n.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

int main(void)
{
    char **langs = NULL;
    int n, i;

    printf("aura-l10n tests\n");

    /* the catalog set: 45 languages */
    n = l10n_langs("docs/i18n", &langs);
    CHECK(n == 45);
    {
        int has_ar = 0, has_en = 0, has_am = 0, has_sw = 0;
        for (i = 0; langs && langs[i]; i++) {
            if (!strcmp(langs[i], "ar")) has_ar = 1;
            if (!strcmp(langs[i], "en")) has_en = 1;
            if (!strcmp(langs[i], "am")) has_am = 1;
            if (!strcmp(langs[i], "sw")) has_sw = 1;
        }
        CHECK(has_ar && has_en && has_am && has_sw);
        for (i = 0; langs && langs[i]; i++)
            free(langs[i]);
        free(langs);
    }

    /* loading + translation + fallback */
    CHECK(l10n_load("ar", "docs/i18n") == 0);
    CHECK(!strcmp(l10n_current(), "ar"));
    CHECK(l10n_rtl() == 1);
    CHECK(!strcmp(tr("yes"), "نعم"));
    CHECK(!strcmp(tr("settings"), "الإعدادات"));
    /* fallback: English covers keys absent from ar */
    CHECK(!strcmp(tr("name"), "أورا أو إس"));

    CHECK(l10n_load("en", "docs/i18n") == 0);
    CHECK(l10n_rtl() == 0);
    CHECK(!strcmp(tr("yes"), "Yes"));

    CHECK(l10n_load("he", "docs/i18n") == 0);
    CHECK(l10n_rtl() == 1);

    /* unknown key returns the key */
    CHECK(!strcmp(tr("no-such-key"), "no-such-key"));

    /* voices */
    CHECK(!strcmp(l10n_voice("ar"), "ar"));
    CHECK(!strcmp(l10n_voice("en"), "en"));
    CHECK(!strcmp(l10n_voice("zh"), "cmn"));
    CHECK(!strcmp(l10n_voice("xx"), ""));

    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
