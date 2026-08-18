/* Aura OS — aura-init: service model and configuration. GPL-3.0-or-later. */
#ifndef AURA_CONFIG_H
#define AURA_CONFIG_H

#include <stddef.h>
#include <sys/types.h>

typedef enum {
    SV_SIMPLE,  /* up once the process is alive */
    SV_FORKING, /* up once the original process exits cleanly (daemonized) */
    SV_NOTIFY   /* up once the process writes READY=1 on fd 3 */
} SvcType;

typedef enum {
    RS_NO,         /* never restart */
    RS_ON_FAILURE, /* restart only after abnormal death */
    RS_ALWAYS      /* restart after any death */
} RestartPolicy;

typedef enum {
    SVC_IDLE = 0,
    SVC_PENDING,
    SVC_UP,
    SVC_FAILED,
    SVC_SKIPPED
} SvcState;

typedef struct Service Service;
struct Service {
    char *name;
    char *command;
    char **args;        size_t nargs;
    char **after;       size_t nafter;   /* ordering only */
    char **requires;    size_t nrequires; /* must be UP first */
    char **before;      size_t nbefore;  /* reverse ordering */
    SvcType type;
    RestartPolicy restart;
    int optional;       /* failure does not degrade the boot target */
    /* runtime */
    pid_t pid;
    SvcState state;
    int failures;               /* consecutive abnormal deaths */
    long long next_restart_ms;  /* backoff deadline, 0 = none */
    long long up_since_ms;      /* boot-relative uptime, -1 = never */
};

typedef struct {
    char *log_dir;
    char *crash_dir;
    char *services_dir;
} InitConfig;

int init_config_load(const char *path, InitConfig *cfg);
void init_config_free(InitConfig *cfg);

/* Parse one service file; returns NULL on failure (message via log). */
Service *service_parse_file(const char *path);

/* Parse every *.service file in dir into a NULL-terminated array. */
Service **service_parse_dir(const char *dir, size_t *count);

void service_free(Service *sv);
void service_free_all(Service **svcs);

#endif
