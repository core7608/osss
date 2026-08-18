/* Aura OS — aura-guard: the App Guard dialog. GPL-3.0-or-later. */
#define _GNU_SOURCE
#include "guard.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tokens.h"

void guard_render(AuraCanvas *c, int x, int y, int w, int h,
                  const char *name, const char *origin)
{
    char body[256];

    ui_window(c, x, y, w, h, "App Guard", true);
    snprintf(body, sizeof(body), "\"%s\" was downloaded from the internet (%s).\n"
                                 "Are you sure you want to open it?",
             name, origin && *origin ? origin : "unknown source");
    ui_dialog(c, "App Guard", body, "Cancel", "Open");
}

int guard_decision(const char *input)
{
    if (!input)
        return -1;
    if (!strcasecmp(input, "y") || !strcasecmp(input, "yes") ||
        !strcasecmp(input, "open"))
        return 1;
    if (!strcasecmp(input, "n") || !strcasecmp(input, "no") ||
        !strcasecmp(input, "cancel"))
        return 0;
    return -1;
}
