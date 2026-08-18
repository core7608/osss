/* Aura OS — aura-widgets unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../widgets.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

int main(void)
{
    char **notes = NULL;
    int n = 0, i;
    char path[256];

    printf("aura-widgets tests\n");

    /* calendar math */
    CHECK(cal_days_in_month(2024, 2) == 29); /* leap */
    CHECK(cal_days_in_month(2025, 2) == 28);
    CHECK(cal_days_in_month(2026, 8) == 31);
    CHECK(cal_days_in_month(2026, 9) == 30);
    CHECK(cal_weekday(2026, 8, 1) == 6);  /* Saturday */
    CHECK(cal_weekday(2026, 8, 19) == 3); /* Wednesday */
    CHECK(cal_weekday(2000, 1, 1) == 6);  /* known: Saturday */
    CHECK(cal_weekday(2024, 1, 1) == 1);  /* known: Monday */

    /* notes roundtrip */
    snprintf(path, sizeof(path), "/tmp/aura-notes-%d", (int)getpid());
    CHECK(notes_add(&notes, &n, "buy milk") == 0);
    CHECK(notes_add(&notes, &n, "call plumber") == 0);
    CHECK(n == 2);
    CHECK(notes_save(notes, n, path) == 0);
    for (i = 0; i < n; i++)
        free(notes[i]);
    free(notes);
    notes = NULL;
    n = 0;
    CHECK(notes_load(&notes, &n, path) == 0);
    CHECK(n == 2);
    CHECK(!strcmp(notes[0], "buy milk"));
    for (i = 0; i < n; i++)
        free(notes[i]);
    free(notes);
    unlink(path);

    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
