/* Aura OS — aura-init: crash records. GPL-3.0-or-later. */
#ifndef AURA_CRASH_H
#define AURA_CRASH_H

#include "config.h"

#include <sys/types.h>

/* Write a .aura-crash record for an abnormal service death.
 *   status  = raw wait status (or -1)
 *   message = human-friendly explanation (already ours, not raw errno) */
void crash_record(const InitConfig *cfg, const Service *sv, int status,
                  const char *message, long long boot_ms);

#endif
