/* Aura OS — aura-init: common utilities. GPL-3.0-or-later. */
#ifndef AURA_UTIL_H
#define AURA_UTIL_H

#include <stddef.h>

/* Allocates; never returns NULL (aborts on OOM — PID 1 policy). */
void *xmalloc(size_t n);
void *xrealloc(void *p, size_t n);
char *xstrdup(const char *s);
char *xstrndup(const char *s, size_t n);

/* Trim ASCII whitespace from both ends, in place. Returns start pointer. */
char *trim(char *s);

/* Split s on whitespace into freshly allocated strings. Returns a
 * NULL-terminated array (never NULL). *count receives the element count. */
char **split_words(const char *s, size_t *count);
void free_words(char **w);

/* Read a whole file; strips a trailing newline. NULL on failure. */
char *read_file(const char *path);

/* mkdir -p */
int mkdir_p(const char *path, int mode);

#endif
