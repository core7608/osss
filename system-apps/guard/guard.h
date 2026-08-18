/* Aura OS — aura-guard: the App Guard dialog. GPL-3.0-or-later.
 *
 * The visual Gatekeeper-equivalent: warns before a quarantined .exe from
 * the network runs for the first time. The shim (aura-exec) enforces the
 * policy; this app draws the dialog and feeds the decision back.
 */
#ifndef AURA_GUARD_H
#define AURA_GUARD_H

#include "ui.h"

/* Render the warning dialog for a quarantined file. */
void guard_render(AuraCanvas *c, int x, int y, int w, int h,
                  const char *name, const char *origin);

/* Parse a user decision: "y"/"yes"/"open" → 1, "n"/"no"/"cancel" → 0,
 * anything else → -1. */
int guard_decision(const char *input);

#endif
