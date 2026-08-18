/* Aura OS — aura-settings: unified settings app. GPL-3.0-or-later. */
#ifndef AURA_SETTINGS_H
#define AURA_SETTINGS_H

#include "ui.h"

typedef enum {
    S_TOGGLE,
    S_CHOICE,
    S_SLIDER,
} SKind;

typedef struct {
    char *id;
    char *label;
    SKind kind;
    char *value;
    const char **choices; /* NULL-terminated; S_CHOICE */
    int min, max;        /* S_SLIDER */
} SItem;

typedef struct {
    char *id;
    char *label;
    SItem **items;
    int n;
} SSection;

/* The built-in registry: Appearance, Wallpaper, Dock, Network, Bluetooth,
 * Printers, Sound, Notifications, Power, Users, Privacy & Security,
 * Aura Vault, Software Update, Developer Mode, About This Aura. */
SSection **settings_registry(int *count);

const char *settings_get(SSection **secs, const char *id);
int settings_set(SSection **secs, const char *id, const char *value);

/* persistence: ~/.config/aura/settings.conf (a hidden path, never shown). */
int settings_save(SSection **secs, const char *path);
int settings_load(SSection **secs, const char *path);
const char *settings_config_path(void);

/* Developer Mode gates the hidden Dev Console (cmd-shift-T). */
int settings_developer_mode(SSection **secs);
int settings_developer_unlock(SSection **secs);

void settings_render(AuraCanvas *c, int x, int y, int w, int h,
                     SSection **secs, int section_sel);

#endif
