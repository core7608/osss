/* Aura OS — aura-init: logging. GPL-3.0-or-later. */
#ifndef AURA_LOG_H
#define AURA_LOG_H

#include <stdio.h>

/* Open the boot log; also mirrors every line to stdout (which is the
 * serial console during boot — the display stays black, see ARCHITECTURE).
 * Timestamps are milliseconds since aura-init start (CLOCK_MONOTONIC). */
int log_open(const char *path);

/* level: one of "info", "warn", "error". */
void log_line(const char *level, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));

void log_close(void);

#endif
