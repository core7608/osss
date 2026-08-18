/* Aura OS — aura-devconsole unit tests. GPL-3.0-or-later. */
#include <stdio.h>
#include <string.h>

#include "../devconsole.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

int main(void)
{
    printf("aura-devconsole tests\n");

    /* the gate: nothing runs without Developer Mode */
    CHECK(dev_console_run(0, "version") == 126);
    CHECK(dev_console_run(0, "calc 2+2") == 126);

    /* with Developer Mode: tools dispatch */
    CHECK(dev_console_run(1, "version") == 0);
    CHECK(dev_console_run(1, "calc 2+2*2") == 0);
    CHECK(dev_console_run(1, "pack myapp") == 0);
    CHECK(dev_console_run(1, "logs") == 0);
    CHECK(dev_console_run(1, "help") == 0);
    CHECK(dev_console_run(1, "nosuchtool") == 127);
    CHECK(dev_console_run(1, "") == 0);

    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
