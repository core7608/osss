/* Aura OS — aura-firewall: the simple GUI firewall. GPL-3.0-or-later. */
#ifndef AURA_FIREWALL_H
#define AURA_FIREWALL_H

#include "ui.h"

typedef struct {
    char *app;    /* "" = the base policy rule */
    int allow;    /* 1 = allow, 0 = deny */
    int inbound;  /* 1 = inbound direction, 0 = outbound */
} FwRule;

/* Generate the nftables script implementing the policy. The caller frees
 * the returned string. Default: deny inbound, allow outbound. */
char *fw_generate_nft(FwRule *rules, int n,
                      int default_in_allow, int default_out_allow);

/* Serialize the same policy as Aura's own human-readable summary. */
void fw_summary(FwRule *rules, int n, char *out, size_t outsz);

void firewall_render(AuraCanvas *c, int x, int y, int w, int h,
                     FwRule *rules, int n, int selected);

#endif
