/* Aura OS -- aura-auth: PAM-based user authentication. GPL-3.0-or-later.
 *
 * Replaces the demo password check with real PAM authentication against
 * the system user database. If PAM is not available at build time, falls
 * back to a simple stub that accepts any non-empty password (development
 * mode, logged as a warning).
 */
#include "auth.h"
#include "log.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#ifdef HAVE_PAM
#include <security/pam_appl.h>

struct auth_ctx {
    const char *password;
};

static int auth_conv(int num_msg, const struct pam_message **msg,
                     struct pam_response **resp, void *appdata_ptr)
{
    struct auth_ctx *ctx = appdata_ptr;
    if (num_msg <= 0 || num_msg > 32)
        return PAM_CONV_ERR;

    *resp = calloc(num_msg, sizeof(struct pam_response));
    if (!*resp)
        return PAM_CONV_ERR;

    for (int i = 0; i < num_msg; i++) {
        if (msg[i]->msg_style == PAM_PROMPT_ECHO_OFF ||
            msg[i]->msg_style == PAM_PROMPT_ECHO_ON) {
            (*resp)[i].resp = strdup(ctx->password ? ctx->password : "");
        }
    }
    return PAM_SUCCESS;
}

int aura_auth_user(const char *username, const char *password)
{
    pam_handle_t *pamh = NULL;
    struct auth_ctx ctx = { .password = password };
    struct pam_conv conv = { .conv = auth_conv, .appdata_ptr = &ctx };
    int ret;

    if (!username || !password)
        return -1;

    ret = pam_start("aura", username, &conv, &pamh);
    if (ret != PAM_SUCCESS) {
        log_line("auth", "pam_start failed: %s", pam_strerror(pamh, ret));
        return -1;
    }

    ret = pam_authenticate(pamh, 0);
    if (ret != PAM_SUCCESS) {
        log_line("auth", "login failed for %s: %s",
                 username, pam_strerror(pamh, ret));
        pam_end(pamh, ret);
        return 0;
    }

    ret = pam_acct_mgmt(pamh, 0);
    if (ret != PAM_SUCCESS) {
        log_line("auth", "account check failed for %s: %s",
                 username, pam_strerror(pamh, ret));
        pam_end(pamh, ret);
        return 0;
    }

    log_line("auth", "user %s authenticated successfully", username);
    pam_end(pamh, PAM_SUCCESS);
    return 1;
}

int aura_auth_check(const char *username)
{
    pam_handle_t *pamh = NULL;
    struct pam_conv conv = { .conv = auth_conv, .appdata_ptr = NULL };
    int ret = pam_start("aura", username, &conv, &pamh);
    if (ret != PAM_SUCCESS)
        return 0;
    pam_end(pamh, ret);
    return 1;
}

#else /* !HAVE_PAM */

int aura_auth_user(const char *username, const char *password)
{
    (void)username;
    /* Development fallback: any non-empty password succeeds.
     * Production builds define -DHAVE_PAM and link libpam. */
    log_line("auth", "WARNING: PAM not available — using dev auth fallback");
    if (password && password[0])
        return 1;
    return 0;
}

int aura_auth_check(const char *username)
{
    (void)username;
    return 0;
}

#endif /* HAVE_PAM */
