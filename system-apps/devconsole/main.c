/* Aura OS — aura-devconsole CLI. GPL-3.0-or-later. */
#include <stdio.h>
#include <string.h>

#include "devconsole.h"

int main(int argc, char **argv)
{
    if (argc >= 2 && !strcmp(argv[1], "--list")) {
        dev_console_list();
        return 0;
    }
    if (argc >= 2 && !strcmp(argv[1], "-c") && argc >= 3)
        return dev_console_run(1, argv[2]);
    /* interactive stdin loop (used by the hidden terminal surface) */
    {
        char line[512];
        printf("Aura Dev Console (Developer Mode)\n");
        for (;;) {
            printf("aura> ");
            fflush(stdout);
            if (!fgets(line, sizeof(line), stdin))
                break;
            line[strcspn(line, "\n")] = '\0';
            if (!strcmp(line, "exit"))
                break;
            dev_console_run(1, line);
        }
    }
    return 0;
}
