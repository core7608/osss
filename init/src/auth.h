/* Aura OS -- aura-auth header. GPL-3.0-or-later. */
#ifndef AURA_AUTH_H
#define AURA_AUTH_H

/* Authenticate a user with PAM. Returns 1 on success, 0 on failure,
 * -1 on system error. */
int aura_auth_user(const char *username, const char *password);

/* Check if a PAM user exists. Returns 1 if yes, 0 if no. */
int aura_auth_check(const char *username);

#endif
