/* Aura OS — aura-init: logging. GPL-3.0-or-later. */
#include "log.h"

#include <stdarg.h>
#include <stdint.h>
#include <time.h>

static FILE *log_file;
static long long boot_start_ms;

static long long now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

int log_open(const char *path)
{
    log_file = fopen(path, "w");
    if (!log_file) {
        perror("aura-init: cannot open boot log");
        return -1;
    }
    setvbuf(log_file, NULL, _IOLBF, 0);
    boot_start_ms = now_ms();
    return 0;
}

void log_line(const char *level, const char *fmt, ...)
{
    va_list ap;
    char buf[512];
    int n;
    long long ts = now_ms() - boot_start_ms;

    va_start(ap, fmt);
    n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    fprintf(stdout, "[%6lld.%03lld] %-5s ", ts / 1000, ts % 1000, level);
    fwrite(buf, 1, n < (int)sizeof(buf) ? (size_t)n : sizeof(buf) - 1, stdout);
    fputc('\n', stdout);
    fflush(stdout);

    if (log_file) {
        fprintf(log_file, "[%6lld.%03lld] %-5s ", ts / 1000, ts % 1000, level);
        fwrite(buf, 1, n < (int)sizeof(buf) ? (size_t)n : sizeof(buf) - 1,
               log_file);
        fputc('\n', log_file);
        fflush(log_file);
    }
}

void log_close(void)
{
    if (log_file)
        fclose(log_file);
    log_file = NULL;
}
