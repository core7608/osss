/* Aura OS — aura-shell: seats and input. GPL-3.0-or-later. */
#ifndef AURA_SEAT_H
#define AURA_SEAT_H

#include <wlr/types/wlr_keyboard.h>

struct aura_server;

void seat_init(struct aura_server *server);
void seat_add_keyboard(struct aura_server *server, struct wlr_keyboard *kb);

#endif
