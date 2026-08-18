/* Aura OS — aura-init: process spawning and readiness. GPL-3.0-or-later. */
#ifndef AURA_PROC_H
#define AURA_PROC_H

#include "config.h"

/* Spawn the service: new session, stdout/stderr to its log file, fd 3 wired
 * to a readiness pipe for notify services. On success returns 0 and stores
 * the child pid in *pid and the parent's readiness fd in *ready_fd (-1 for
 * simple/forking). Logs and returns -1 on spawn failure. */
int proc_spawn(const Service *sv, const char *log_dir, pid_t *pid,
               int *ready_fd);

/* Wait until the service reaches its readiness contract (up to timeout_ms).
 * Returns 1 = UP, 0 = FAILED (with the exit/signal info in *status and the
 * wait status code in *wstatus, or -1 if it never became ready in time). */
int proc_wait_ready(const Service *sv, pid_t pid, int ready_fd, int timeout_ms,
                    int *wstatus);

#endif
