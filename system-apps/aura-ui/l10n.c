/* Aura OS — aura-ui: lightweight localization. GPL-3.0-or-later. */
#define _GNU_SOURCE
#include "l10n.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_KEYS 512

static char g_lang[16] = "en";
static char *g_keys[MAX_KEYS];
static char *g_vals[MAX_KEYS];
static int g_n = 0;

static void clear_catalog(void)
{
    int i;
    for (i = 0; i < g_n; i++) {
        free(g_keys[i]);
        free(g_vals[i]);
    }
    g_n = 0;
}

static void put(const char *key, const char *value)
{
    int i;
    for (i = 0; i < g_n; i++) {
        if (!strcmp(g_keys[i], key)) {
            free(g_vals[i]);
            g_vals[i] = strdup(value);
            return;
        }
    }
    if (g_n >= MAX_KEYS)
        return;
    g_keys[g_n] = strdup(key);
    g_vals[g_n] = strdup(value);
    g_n++;
}

static int load_one(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[1024];
    if (!f)
        return -1;
    while (fgets(line, sizeof(line), f)) {
        char *eq, *key, *val, *end;
        if (line[0] == '#' || line[0] == '\n')
            continue;
        eq = strchr(line, '=');
        if (!eq)
            continue;
        *eq = '\0';
        key = line;
        while (*key == ' ' || *key == '\t')
            key++;
        end = key + strlen(key);
        while (end > key && (end[-1] == ' ' || end[-1] == '\t'))
            end--;
        *end = '\0';
        val = eq + 1;
        while (*val == ' ' || *val == '\t')
            val++;
        end = val + strlen(val);
        while (end > val && (end[-1] == '\n' || end[-1] == '\r' ||
                             end[-1] == ' ' || end[-1] == '\t'))
            end--;
        *end = '\0';
        if (*key && *val)
            put(key, val);
    }
    fclose(f);
    return 0;
}

int l10n_load(const char *lang, const char *dir)
{
    char path[512];

    if (!lang || !*lang)
        lang = "en";
    snprintf(g_lang, sizeof(g_lang), "%.15s", lang);

    clear_catalog();
    /* English first as the fallback, then the requested language on
     * top — the locale wins for every key it defines. */
    if (strcmp(lang, "en") != 0) {
        snprintf(path, sizeof(path), "%s/en.txt", dir);
        load_one(path);
    }
    snprintf(path, sizeof(path), "%s/%s.txt", dir, lang);
    load_one(path);
    return g_n > 0 ? 0 : -1;
}

const char *tr(const char *key)
{
    int i;
    for (i = 0; i < g_n; i++)
        if (!strcmp(g_keys[i], key))
            return g_vals[i];
    return key;
}

const char *l10n_current(void)
{
    return g_lang;
}

int l10n_rtl(void)
{
    static const char *rtl[] = { "ar", "ur", "fa", "he", NULL };
    int i;
    for (i = 0; rtl[i]; i++)
        if (!strcmp(g_lang, rtl[i]))
            return 1;
    return 0;
}

int l10n_langs(const char *dir, char ***out)
{
    DIR *d = opendir(dir);
    struct dirent *de;
    char **list = NULL;
    int n = 0, cap = 0;

    if (!d)
        return -1;
    while ((de = readdir(d))) {
        size_t len = strlen(de->d_name);
        if (len != 6 || strcmp(de->d_name + len - 4, ".txt") != 0)
            continue;
        if (n == cap) {
            cap = cap ? cap * 2 : 64;
            list = realloc(list, (size_t)cap * sizeof(*list));
        }
        list[n] = strndup(de->d_name, 2);
        n++;
    }
    closedir(d);
    if (n == 0) {
        *out = calloc(1, sizeof(**out));
        return 0;
    }
    list = realloc(list, ((size_t)n + 1) * sizeof(*list));
    list[n] = NULL;
    *out = list;
    return n;
}

const char *l10n_voice(const char *lang)
{
    /* espeak-ng voices for the supported languages; "" = platform
     * default. The full voice set is far larger than the catalog set. */
    struct { const char *lang; const char *voice; } map[] = {
        { "ar", "ar" },  { "en", "en" },  { "es", "es" },
        { "fr", "fr" },  { "de", "de" },  { "it", "it" },
        { "pt", "pt" },  { "ru", "ru" },  { "zh", "cmn" },
        { "ja", "ja" },  { "ko", "ko" },  { "hi", "hi" },
        { "ur", "ur" },  { "fa", "fa" },  { "tr", "tr" },
        { "nl", "nl" },  { "pl", "pl" },  { "sv", "sv" },
        { "da", "da" },  { "no", "nb" },  { "fi", "fi" },
        { "cs", "cs" },  { "hu", "hu" },  { "ro", "ro" },
        { "el", "el" },  { "he", "he" },  { "th", "th" },
        { "vi", "vi" },  { "id", "id" },  { "ms", "ms" },
        { "uk", "uk" },  { "bg", "bg" },  { "sk", "sk" },
        { "sl", "sl" },  { "hr", "hr" },  { "sr", "sr" },
        { "lt", "lt" },  { "lv", "lv" },  { "et", "et" },
        { "ca", "ca" },  { "eu", "eu" },  { "gl", "gl" },
        { "af", "af" },  { "sw", "sw" },  { "am", "am" },
        { NULL, NULL },
    };
    int i;
    if (!lang)
        return "";
    for (i = 0; map[i].lang; i++)
        if (!strcmp(lang, map[i].lang))
            return map[i].voice;
    return "";
}
