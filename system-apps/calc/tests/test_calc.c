/* Aura OS — aura-calc unit tests. GPL-3.0-or-later. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../calc.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

static int ev(const char *s, double *r)
{
    char err[128];
    int rc = calc_eval(s, r, err, sizeof(err));
    if (rc != 0)
        printf("  eval error: %s\n", err);
    return rc;
}

int main(void)
{
    double r;
    printf("aura-calc tests\n");

    CHECK(ev("2 + 2 * 2", &r) == 0 && r == 6.0);
    CHECK(ev("(2 + 2) * 2", &r) == 0 && r == 8.0);
    CHECK(ev("2 ^ 10", &r) == 0 && r == 1024.0);
    CHECK(ev("10 / 4", &r) == 0 && fabs(r - 2.5) < 1e-9);
    CHECK(ev("-5 + 3", &r) == 0 && r == -2.0);
    CHECK(ev("7 % 3", &r) == 0 && r == 1.0);
    CHECK(ev("2 * (3 + 4) ^ 2", &r) == 0 && r == 98.0);
    CHECK(ev("1.5 * 2", &r) == 0 && fabs(r - 3.0) < 1e-9);
    /* errors */
    {
        char err[128];
        CHECK(calc_eval("1 / 0", &r, err, sizeof(err)) != 0);
        CHECK(calc_eval("(1 + 2", &r, err, sizeof(err)) != 0);
        CHECK(calc_eval("1 +", &r, err, sizeof(err)) != 0);
        CHECK(calc_eval("1 $ 2", &r, err, sizeof(err)) != 0);
    }
    /* whitespace tolerance */
    CHECK(ev("  3  +   4 ", &r) == 0 && r == 7.0);

    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
