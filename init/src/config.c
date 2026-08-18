/* Aura OS — aura-init: service model and configuration. GPL-3.0-or-later.
 *
 * Service file grammar (one `key = value` per line, '#' comments):
 *
 *   name     = device
 *   command  = /sbin/mdev
 *   args     = -df
 *   after    = mount           (ordering only)
 *   requires = device          (dependency must be UP)
 *   before   = session
 *   type     = simple | forking | notify
 *   restart  = no | on-failure | always
 *   optional = yes | no
 */
#include "config.h"
#include "log.h"
#include "util.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int set_words(char ***dst, size_t *n, const char *value)
{
    free_words(*dst);
    *dst = split_words(value, n);
    return 0;
}

static int parse_bool(const char *v)
{
    return strcmp(v, "yes") == 0 || strcmp(v, "true") == 0 ||
           strcmp(v, "1") == 0;
}

Service *service_parse_file(const char *path)
{
    FILE *f = fopen(path, "r");
    char *line = NULL;
    size_t cap = 0;
    ssize_t len;
    Service *sv;

    if (!f) {
        log_line("error", "cannot read service file %s", path);
        return NULL;
    }

    sv = xmalloc(sizeof(*sv));
    memset(sv, 0, sizeof(*sv));
    sv->type = SV_SIMPLE;
    sv->restart = RS_ON_FAILURE;
    sv->state = SVC_IDLE;
    sv->pid = -1;
    sv->up_since_ms = -1;

    /* Default name: file name without .service */
    {
        const char *base = strrchr(path, '/');
        const char *dot;
        base = base ? base + 1 : path;
        dot = strrchr(base, '.');
        sv->name = xstrndup(base, dot ? (size_t)(dot - base) : strlen(base));
    }

    while ((len = getline(&line, &cap, f)) != -1) {
        char *p = line;
        char *eq, *key, *val;
        char *comment = strchr(p, '#');
        if (comment)
            *comment = '\0';
        p = trim(p);
        if (!*p)
            continue;
        eq = strchr(p, '=');
        if (!eq) {
            log_line("warn", "%s: line without '=' ignored: %s", path, p);
            continue;
        }
        *eq = '\0';
        key = trim(p);
        val = trim(eq + 1);

        if (!strcmp(key, "name"))
            { free(sv->name); sv->name = xstrdup(val); }
        else if (!strcmp(key, "command"))
            { free(sv->command); sv->command = xstrdup(val); }
        else if (!strcmp(key, "args"))
            set_words(&sv->args, &sv->nargs, val);
        else if (!strcmp(key, "after"))
            set_words(&sv->after, &sv->nafter, val);
        else if (!strcmp(key, "requires"))
            set_words(&sv->requires, &sv->nrequires, val);
        else if (!strcmp(key, "before"))
            set_words(&sv->before, &sv->nbefore, val);
        else if (!strcmp(key, "type")) {
            if (!strcmp(val, "forking")) sv->type = SV_FORKING;
            else if (!strcmp(val, "notify")) sv->type = SV_NOTIFY;
            else sv->type = SV_SIMPLE;
        }
        else if (!strcmp(key, "restart")) {
            if (!strcmp(val, "always")) sv->restart = RS_ALWAYS;
            else if (!strcmp(val, "no")) sv->restart = RS_NO;
            else sv->restart = RS_ON_FAILURE;
        }
        else if (!strcmp(key, "optional"))
            sv->optional = parse_bool(val);
        else
            log_line("warn", "%s: unknown key '%s' ignored", path, key);
    }
    free(line);
    fclose(f);

    if (!sv->command || !*sv->command) {
        log_line("error", "%s: missing command", path);
        service_free(sv);
        return NULL;
    }
    return sv;
}

Service **service_parse_dir(const char *dir, size_t *count)
{
    DIR *d = opendir(dir);
    struct dirent *ent;
    Service **list = NULL;
    size_t n = 0, cap = 0;

    if (!d) {
        log_line("error", "cannot open services directory %s", dir);
        return NULL;
    }
    while ((ent = readdir(d))) {
        Service *sv;
        char *path;
        size_t len = strlen(ent->d_name);
        if (len < 9 || strcmp(ent->d_name + len - 8, ".service") != 0)
            continue;
        path = xmalloc(strlen(dir) + len + 2);
        sprintf(path, "%s/%s", dir, ent->d_name);
        sv = service_parse_file(path);
        free(path);
        if (!sv)
            continue;
        if (n == cap) {
            cap = cap ? cap * 2 : 8;
            list = xrealloc(list, cap * sizeof(*list));
        }
        list[n++] = sv;
    }
    closedir(d);
    if (n == cap)
        list = xrealloc(list, (cap + 1) * sizeof(*list));
    list[n] = NULL;
    if (count)
        *count = n;
    return list;
}

void service_free(Service *sv)
{
    if (!sv)
        return;
    free(sv->name);
    free(sv->command);
    free_words(sv->args);
    free_words(sv->after);
    free_words(sv->requires);
    free_words(sv->before);
    free(sv);
}

/* Free every service in the NULL-terminated array. The array itself is the
 * caller's to free (callers may pass stack-allocated arrays). */
void service_free_all(Service **svcs)
{
    size_t i;
    if (!svcs)
        return;
    for (i = 0; svcs[i]; i++)
        service_free(svcs[i]);
}

int init_config_load(const char *path, InitConfig *cfg)
{
    char *data = read_file(path);
    char *save = NULL;
    char *line;

    cfg->log_dir = xstrdup("/run/aura/log");
    cfg->crash_dir = xstrdup("/run/aura/crash");
    cfg->services_dir = xstrdup("/etc/aura/services");

    if (!data)
        return -1; /* defaults apply */

    for (line = strtok_r(data, "\n", &save); line;
         line = strtok_r(NULL, "\n", &save)) {
        char *eq, *key, *val;
        char *comment = strchr(line, '#');
        if (comment)
            *comment = '\0';
        line = trim(line);
        if (!*line)
            continue;
        eq = strchr(line, '=');
        if (!eq)
            continue;
        *eq = '\0';
        key = trim(line);
        val = trim(eq + 1);
        if (!strcmp(key, "log-dir"))
            { free(cfg->log_dir); cfg->log_dir = xstrdup(val); }
        else if (!strcmp(key, "crash-dir"))
            { free(cfg->crash_dir); cfg->crash_dir = xstrdup(val); }
        else if (!strcmp(key, "services-dir"))
            { free(cfg->services_dir); cfg->services_dir = xstrdup(val); }
    }
    free(data);
    return 0;
}

void init_config_free(InitConfig *cfg)
{
    free(cfg->log_dir);
    free(cfg->crash_dir);
    free(cfg->services_dir);
}
