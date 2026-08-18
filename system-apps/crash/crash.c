/* Aura OS — aura-crash: crash reporter. GPL-3.0-or-later.
 *
 * Reads the system's .aura-crash records (written by aura-init and
 * aura-exec) and presents them with friendly summaries — never raw core
 * dumps, never kernel jargon.
 */
#define _GNU_SOURCE
#include "crash.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tokens.h"

static int json_str(const char *text, const char *key, char *out,
                    size_t outsz)
{
    char needle[64];
    const char *p, *q, *end;
    size_t n;
    snprintf(needle, sizeof(needle), "\"%s\": \"", key);
    p = strstr(text, needle);
    if (!p)
        return -1;
    q = p + strlen(needle);
    end = q;
    while (*end && *end != '"') {
        if (*end == '\\' && end[1])
            end++;
        end++;
    }
    n = (size_t)(end - q);
    if (n >= outsz)
        n = outsz - 1;
    memcpy(out, q, n);
    out[n] = '\0';
    return 0;
}

static long long json_num(const char *text, const char *key)
{
    char needle[64], buf[64];
    const char *p;
    snprintf(needle, sizeof(needle), "\"%s\": ", key);
    p = strstr(text, needle);
    if (!p)
        return 0;
    p += strlen(needle);
    if (!strncmp(p, "null", 4))
        return 0;
    snprintf(buf, sizeof(buf), "%s", p);
    return atoll(buf);
}

int crash_parse(const char *text, CrashRec *r)
{
    char buf[512];
    memset(r, 0, sizeof(*r));
    if (json_str(text, "format", buf, sizeof(buf)) != 0 ||
        strcmp(buf, "aura-crash-1") != 0)
        return -1;
    json_str(text, "name", buf, sizeof(buf));
    r->name = strdup(buf);
    json_str(text, "message", buf, sizeof(buf));
    r->message = strdup(buf);
    json_str(text, "file", buf, sizeof(buf));
    r->file = strdup(*buf ? buf : "");
    r->timestamp = json_num(text, "timestamp");
    if (strstr(text, "\"signal\": null") == NULL)
        r->signal = (int)json_num(text, "signal");
    if (strstr(text, "\"exit_status\": null") == NULL)
        r->exit_status = (int)json_num(text, "exit_status");
    return 0;
}

void crash_rec_free(CrashRec *r)
{
    free(r->name);
    free(r->message);
    free(r->file);
}

static int cmp_recs(const void *a, const void *b)
{
    const CrashRec *x = *(const CrashRec *const *)a;
    const CrashRec *y = *(const CrashRec *const *)b;
    return (y->timestamp > x->timestamp) - (y->timestamp < x->timestamp);
}

int crash_scan(const char *dir, CrashRec ***out)
{
    DIR *d = opendir(dir);
    struct dirent *de;
    CrashRec **list = NULL;
    int n = 0, cap = 0;

    if (!d)
        return -1;
    while ((de = readdir(d))) {
        char path[600], *text;
        FILE *f;
        long len;
        CrashRec *r;

        if (!strstr(de->d_name, ".aura-crash"))
            continue;
        snprintf(path, sizeof(path), "%s/%s", dir, de->d_name);
        f = fopen(path, "r");
        if (!f)
            continue;
        fseek(f, 0, SEEK_END);
        len = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (len > 2048)
            len = 2048;
        text = malloc((size_t)len + 1);
        {
            size_t got = fread(text, 1, (size_t)len, f);
            text[got] = '\0';
        }
        fclose(f);
        r = calloc(1, sizeof(*r));
        if (crash_parse(text, r) != 0) {
            free(r);
            free(text);
            continue;
        }
        free(text);
        if (n == cap) {
            cap = cap ? cap * 2 : 16;
            list = realloc(list, (size_t)cap * sizeof(*list));
        }
        list[n++] = r;
    }
    closedir(d);
    if (n == 0) {
        *out = calloc(1, sizeof(**out));
        return 0;
    }
    qsort(list, (size_t)n, sizeof(*list), cmp_recs);
    list = realloc(list, ((size_t)n + 1) * sizeof(*list));
    list[n] = NULL;
    *out = list;
    return n;
}

void crash_recs_free(CrashRec **rs)
{
    int i;
    if (!rs)
        return;
    for (i = 0; rs[i]; i++) {
        crash_rec_free(rs[i]);
        free(rs[i]);
    }
    free(rs);
}

void crash_render(AuraCanvas *c, int x, int y, int w, int h,
                  CrashRec **rs, int n, int selected)
{
    int i;
    ui_window(c, x, y, w, h, "Crash Reports", true);
    for (i = 0; i < n && i < 10; i++) {
        ui_row(c, x + 20, y + AURA_WINDOW_TITLEBAR_HEIGHT + 12 + i * 30,
               w - 40, rs[i]->name, rs[i]->message, i == selected);
    }
    if (n == 0)
        draw_text(c->pix, c->w, c->h, x + 30, y + 70,
                  "No crash reports", 2,
                  ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_SECONDARY
                          : (AuraColor)AURA_COLOR_LIGHT_TEXT_SECONDARY);
}
