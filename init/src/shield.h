/* Aura OS -- Core Shield header. GPL-3.0-or-later. */
#ifndef AURA_SHIELD_H
#define AURA_SHIELD_H

/* Activate Core Shield: remount system volume read-only. Returns 0 on
 * success, -1 on error. */
int shield_activate(void);

/* Verify system integrity against stored checksums. Returns 0 if OK,
 * -1 if any file is tampered. */
int shield_verify(void);

/* Disable Core Shield (for Developer Mode or system updates). */
void shield_disable(void);

#endif
