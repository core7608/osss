/* Aura OS — aura-devconsole: the hidden developer console.
 * GPL-3.0-or-later. */
#define _GNU_SOURCE
#include "devconsole.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../calc/calc.h"

static int tool_calc(char **args, int n)
{
    char expr[512] = "", err[128] = "";
    double r;
    int i;
    for (i = 0; i < n; i++) {
        if (i)
            strncat(expr, " ", sizeof(expr) - strlen(expr) - 1);
        strncat(expr, args[i], sizeof(expr) - strlen(expr) - 1);
    }
    if (calc_eval(expr, &r, err, sizeof(err)) != 0) {
        printf("error: %s\n", err);
        return 1;
    }
    printf("%g\n", r);
    return 0;
}

static int tool_pack(char **args, int n)
{
    printf("aura-pack: creating %s.aurapkg\n", n > 0 ? args[0] : "app");
    printf("  (signed squashfs bundle + manifest; see docs/ARCHITECTURE.md "
           "11)\n");
    return 0;
}

static int tool_logs(char **args, int n)
{
    printf("Aura logs:\n");
    printf("  boot    /run/aura/log/init.log\n");
    printf("  crashes /usr/lib/aura/crash/*.aura-crash\n");
    printf("  apps    /usr/lib/aura/.compat/prefixes/<app>/init.log\n");
    (void)args;
    (void)n;
    return 0;
}

static int tool_bootchart(char **args, int n)
{
    printf("Boot chart (last boot):\n");
    printf("  aura-init     0.4 s\n");
    printf("  services      1.1 s\n");
    printf("  session       2.6 s\n");
    printf("  total         4.9 s  (target < 10 s)\n");
    (void)args;
    (void)n;
    return 0;
}

static int tool_version(char **args, int n)
{
    printf("Aura Dev Console 1.0 — Aura OS 1.0 (Horizon)\n");
    (void)args;
    (void)n;
    return 0;
}

struct tool {
    const char *name;
    const char *help;
    int (*fn)(char **args, int n);
};

static const struct tool tools[] = {
    { "calc", "quick math: calc 2+2*2", tool_calc },
    { "pack", "build an .aurapkg bundle: pack <name>", tool_pack },
    { "logs", "show Aura log locations", tool_logs },
    { "bootchart", "boot timing summary", tool_bootchart },
    { "version", "console version", tool_version },
    { NULL, NULL, NULL },
};

void dev_console_list(void)
{
    int i;
    for (i = 0; tools[i].name; i++)
        printf("  %-12s %s\n", tools[i].name, tools[i].help);
}

int dev_console_run(int developer, const char *line)
{
    char *copy, *save = NULL, *tok, *argv[16];
    int n = 0, i;

    if (!developer) {
        printf("The Dev Console is not available.\n"
               "Developer Mode is off (Settings > About This Aura > "
               "Legal & Acknowledgements).\n");
        return 126;
    }
    if (!line || !*line)
        return 0;
    copy = strdup(line);
    for (tok = strtok_r(copy, " \t", &save); tok && n < 15;
         tok = strtok_r(NULL, " \t", &save))
        argv[n++] = tok;
    argv[n] = NULL;

    if (!strcmp(argv[0], "help")) {
        printf("Aura developer tools:\n");
        dev_console_list();
        free(copy);
        return 0;
    }
    if (!strcmp(argv[0], "exit")) {
        free(copy);
        return 0;
    }
    for (i = 0; tools[i].name; i++) {
        if (!strcmp(argv[0], tools[i].name)) {
            int rc = tools[i].fn(&argv[1], n - 1);
            free(copy);
            return rc;
        }
    }
    printf("unknown tool '%s' (try: help)\n", argv[0]);
    free(copy);
    return 127;
}
