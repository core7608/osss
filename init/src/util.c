/* Aura OS — aura-init: common utilities. GPL-3.0-or-later. */
#include "util.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) {
        fputs("aura-init: out of memory\n", stderr);
        abort();
    }
    return p;
}

void *xrealloc(void *p, size_t n)
{
    void *q = realloc(p, n ? n : 1);
    if (!q) {
        fputs("aura-init: out of memory\n", stderr);
        abort();
    }
    return q;
}

char *xstrdup(const char *s)
{
    char *p = strdup(s);
    if (!p) {
        fputs("aura-init: out of memory\n", stderr);
        abort();
    }
    return p;
}

char *xstrndup(const char *s, size_t n)
{
    char *p = strndup(s, n);
    if (!p) {
        fputs("aura-init: out of memory\n", stderr);
        abort();
    }
    return p;
}

char *trim(char *s)
{
    char *end;
    while (*s && isspace((unsigned char)*s))
        s++;
    end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1]))
        end--;
    *end = '\0';
    return s;
}

char **split_words(const char *s, size_t *count)
{
    char **out = NULL;
    size_t n = 0, cap = 0;
    const char *p = s;

    while (*p) {
        while (*p && isspace((unsigned char)*p))
            p++;
        if (!*p)
            break;
        const char *start = p;
        while (*p && !isspace((unsigned char)*p))
            p++;
        if (n == cap) {
            cap = cap ? cap * 2 : 4;
            out = xrealloc(out, cap * sizeof(char *));
        }
        out[n++] = xstrndup(start, (size_t)(p - start));
    }
    if (n == cap)
        out = xrealloc(out, (cap + 1) * sizeof(char *));
    out[n] = NULL;
    if (count)
        *count = n;
    return out;
}

void free_words(char **w)
{
    size_t i;
    if (!w)
        return;
    for (i = 0; w[i]; i++)
        free(w[i]);
    free(w);
}

char *read_file(const char *path)
{
    FILE *f = fopen(path, "r");
    char *buf = NULL;
    size_t cap = 0, len = 0;
    int c;

    if (!f)
        return NULL;
    while ((c = fgetc(f)) != EOF) {
        if (len + 2 > cap) {
            cap = cap ? cap * 2 : 256;
            buf = xrealloc(buf, cap);
        }
        buf[len++] = (char)c;
    }
    fclose(f);
    if (!buf)
        buf = xstrdup("");
    if (len > 0 && buf[len - 1] == '\n')
        len--;
    buf[len] = '\0';
    return buf;
}

int mkdir_p(const char *path, int mode)
{
    char *tmp = xstrdup(path);
    char *p;
    int rc = 0;

    for (p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, mode) != 0 && errno != EEXIST) {
                rc = -1;
                goto out;
            }
            *p = '/';
        }
    }
    if (mkdir(tmp, mode) != 0 && errno != EEXIST)
        rc = -1;
out:
    free(tmp);
    return rc;
}
