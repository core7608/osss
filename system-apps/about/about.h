/* Aura OS — aura-about: About This Aura. GPL-3.0-or-later. */
#ifndef AURA_ABOUT_H
#define AURA_ABOUT_H

#include "ui.h"

/* The main panel text — branding only. Never mentions the kernel
 * foundation; that lives on the Legal & Acknowledgements page. */
const char *about_main_text(void);

/* The buried Legal & Acknowledgements page (kernel/GPL disclosure —
 * a legal requirement, see LEGAL.md). */
const char *about_legal_text(void);

typedef struct { char *key; char *value; } Fact;
int about_facts(Fact **out); /* chip, memory, disk, version */
void about_facts_free(Fact *f);

void about_render(AuraCanvas *c, int x, int y, int w, int h,
                  int legal_page, Fact *facts);

#endif
