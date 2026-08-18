/* Aura OS — aura-init: crash records. GPL-3.0-or-later.
 *
 * Aura OS never leaves raw core dumps in user-visible places. Every
 * abnormal service death produces one JSON record with the .aura-crash
 * extension in the crash directory (default /run/aura/crash).
 */
#include "crash.h"
#include "log.h"
#include "util.h"

#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>

/* Minimal JSON string escaping for our own config strings. */
static void json_escape(FILE *f, const char *s)
{
    for (; *s; s++) {
        switch (*s) {
        case '"': fputs("\\\"", f); break;
        case '\\': fputs("\\\\", f); break;
        case '\n': fputs("\\n", f); break;
        case '\t': fputs("\\t", f); break;
        default: fputc(*s, f); break;
        }
    }
}

void crash_record(const InitConfig *cfg, const Service *sv, int status,
                  const char *message, long long boot_ms)
{
    char path[512];
    char stamp[64];
    FILE *f;
    time_t t = time(NULL);
    struct tm tm;

    localtime_r(&t, &tm);
    strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", &tm);
    snprintf(path, sizeof(path), "%s/%s-%s.aura-crash", cfg->crash_dir,
             sv->name, stamp);

    f = fopen(path, "w");
    if (!f) {
        log_line("error", "cannot write crash record %s", path);
        return;
    }

    fprintf(f, "{\n");
    fprintf(f, "  \"format\": \"aura-crash-1\",\n");
    fprintf(f, "  \"name\": \"");
    json_escape(f, sv->name);
    fprintf(f, "\",\n");
    fprintf(f, "  \"kind\": \"service\",\n");
    fprintf(f, "  \"command\": \"");
    json_escape(f, sv->command ? sv->command : "");
    fprintf(f, "\",\n");
    if (status >= 0) {
        if (WIFSIGNALED(status))
            fprintf(f, "  \"signal\": %d,\n", WTERMSIG(status));
        else if (WIFEXITED(status))
            fprintf(f, "  \"exit_status\": %d,\n", WEXITSTATUS(status));
    } else {
        fprintf(f, "  \"exit_status\": null,\n");
    }
    fprintf(f, "  \"message\": \"");
    json_escape(f, message);
    fprintf(f, "\",\n");
    fprintf(f, "  \"uptime_ms\": %lld,\n", boot_ms);
    fprintf(f, "  \"timestamp\": \"%s\"\n", stamp);
    fprintf(f, "}\n");
    fclose(f);

    log_line("error", "%s — crash recorded: %s", message, path);
}
