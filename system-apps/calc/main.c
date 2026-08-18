/* Aura OS — aura-calc CLI. GPL-3.0-or-later. */
#include <stdio.h>
#include <string.h>

#include "calc.h"

int main(int argc, char **argv)
{
    char err[128] = "";
    double result = 0;

    if (argc < 2) {
        fprintf(stderr, "usage: aura-calc EXPRESSION\n");
        return 2;
    }
    {
        /* join argv[1..] so "2 + 2" works unquoted */
        char expr[512] = "";
        int i;
        for (i = 1; i < argc; i++) {
            if (i > 1)
                strncat(expr, " ", sizeof(expr) - strlen(expr) - 1);
            strncat(expr, argv[i], sizeof(expr) - strlen(expr) - 1);
        }
        if (calc_eval(expr, &result, err, sizeof(err)) != 0) {
            fprintf(stderr, "aura-calc: %s\n", err);
            return 1;
        }
    }
    if (result == (long long)result)
        printf("%lld\n", (long long)result);
    else
        printf("%g\n", result);
    return 0;
}
