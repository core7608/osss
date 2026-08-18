/* Aura OS -- Core Shield: system integrity protection. GPL-3.0-or-later.
 *
 * Aura OS Core Shield is the equivalent of macOS System Integrity
 * Protection (SIP). It verifies system integrity at boot and protects
 * the system volume from unauthorized modification.
 */
#include "shield.h"
#include "log.h"
#include "crash.h"
#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>

#define SHIELD_CHECK_FILE "/etc/aura/shield.sha256"

int shield_activate(void)
{
    log_line("shield", "Core Shield activating...");

    /* Try to remount / as read-only */
    if (mount("/dev/root", "/", "ext4",
              MS_REMOUNT | MS_RDONLY, NULL) != 0) {
        log_line("shield", "note: could not remount / ro: %s",
                 strerror(errno));
    }

    /* Protect critical directories with rbind-mount */
    const char *ro_dirs[] = {"/usr", "/bin", "/sbin", "/lib", NULL};
    for (int i = 0; ro_dirs[i]; i++) {
        struct stat s;
        if (stat(ro_dirs[i], &s) != 0 || !S_ISDIR(s.st_mode))
            continue;
        (void)mount(ro_dirs[i], ro_dirs[i], NULL,
                     MS_BIND | MS_RDONLY | MS_REMOUNT, NULL);
    }

    log_line("shield", "Core Shield active");
    return 0;
}

int shield_verify(void)
{
    if (access(SHIELD_CHECK_FILE, F_OK) != 0) {
        log_line("shield", "no integrity baseline -- skipping");
        return 0;
    }

    log_line("shield", "verifying system integrity...");
    FILE *f = fopen(SHIELD_CHECK_FILE, "r");
    if (!f) return 0;

    char *line = NULL;
    size_t cap = 0;
    ssize_t n;
    int failures = 0;

    while ((n = getline(&line, &cap, f)) != -1) {
        char *hash_end = strchr(line, ' ');
        if (!hash_end) continue;
        *hash_end = '\0';
        char *path = line;
        char *expected = hash_end + 1;
        while (*expected == ' ' || *expected == '\t')
            expected++;
        char *nl = strchr(expected, '\n');
        if (nl) *nl = '\0';
        if (access(path, F_OK) != 0) continue;

        char cmd[1024];
        snprintf(cmd, sizeof(cmd),
                 "sha256sum \"%s\" 2>/dev/null", path);
        FILE *fp = popen(cmd, "r");
        if (!fp) continue;
        char result[128];
        if (fgets(result, sizeof(result), fp)) {
            char *sp = strchr(result, ' ');
            if (sp) *sp = '\0';
            if (strcmp(result, expected) != 0) {
                log_line("shield",
                         "FAIL: %s hash mismatch", path);
                failures++;
            }
        }
        pclose(fp);
    }

    free(line);
    fclose(f);

    if (failures > 0) {
        log_line("shield", "%d integrity failure(s)", failures);
        return -1;
    }

    log_line("shield", "system integrity OK");
    return 0;
}

void shield_disable(void)
{
    log_line("shield", "Core Shield disabled");
    mount("/dev/root", "/", "ext4", MS_REMOUNT, NULL);
    
    const char *ro_dirs[] = {"/usr", "/bin", "/sbin", "/lib", NULL};
    for (int i = 0; ro_dirs[i]; i++) {
        umount2(ro_dirs[i], MNT_DETACH);
    }
}
