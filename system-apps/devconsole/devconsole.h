/* Aura OS — aura-devconsole: the hidden developer console.
 * GPL-3.0-or-later.
 *
 * No Terminal entry exists anywhere in the UI. Developers unlock
 * Developer Mode in Settings (About → Legal & Acknowledgements), then
 * Cmd+Shift+T reveals this console. Every developer tool carries an
 * Aura-specific name — generic Linux tool names are not part of the
 * product surface.
 */
#ifndef AURA_DEVCONSOLE_H
#define AURA_DEVCONSOLE_H

/* Execute one console line. developer=0 → refused with the gate message.
 * Returns the command's exit code. */
int dev_console_run(int developer, const char *line);

/* The tool registry, for --list and tests. */
void dev_console_list(void);

#endif
