/* Aura OS — aura-shell: entry point. GPL-3.0-or-later.
 *
 * The Aura OS Wayland compositor. Started directly by aura-init as the
 * "session" service; it renders the login screen itself — there is no
 * display manager anywhere in the stack.
 */
#include "server.h"

#include <signal.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include <wlr/util/log.h>

static struct aura_server server;

static void handle_signal(int sig)
{
    (void)sig;
    wl_display_terminate(server.display);
}

int main(int argc, char **argv)
{
    bool show_login = true;
    int i;

    wlr_log_init(WLR_ERROR, NULL);

    /* --skip-login: automated tests (nested compositor screenshots) run
     * without the login screen; the real session always shows it. */
    for (i = 1; i < argc; i++)
        if (!strcmp(argv[i], "--skip-login"))
            show_login = false;

    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    if (!server_init(&server, show_login)) {
        server_fini(&server);
        return 1;
    }

    server_run(&server);
    server_fini(&server);
    return 0;
}
