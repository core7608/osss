/* Aura OS — aura-assistant: offline intent engine. GPL-3.0-or-later. */
#define _GNU_SOURCE
#include "assistant.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysinfo.h>
#include <time.h>

#include "../aura-ui/l10n.h"
#include "../calc/calc.h"

static void reply(AsstReply *r, const char *text, const char *action,
                  const char *lang)
{
    snprintf(r->text, sizeof(r->text), "%s", text);
    snprintf(r->action, sizeof(r->action), "%s", action ? action : "");
    snprintf(r->voice, sizeof(r->voice), "%s",
             lang ? l10n_voice(lang) : "");
}

static char *lower(char *s)
{
    char *p;
    for (p = s; *p; p++)
        *p = (char)tolower((unsigned char)*p);
    return s;
}

static int starts(const char *s, const char *prefix)
{
    return strncmp(s, prefix, strlen(prefix)) == 0;
}

static int contains(const char *s, const char *needle)
{
    return strstr(s, needle) != NULL;
}

/* app name -> launch action */
static const char *app_command(const char *name, char *buf, size_t bufsz)
{
    struct { const char *k; const char *v; } map[] = {
        { "files", "aura-files" },
        { "settings", "aura-settings" },
        { "activity", "aura-activity" },
        { "app center", "aura-appcenter" },
        { "update", "aura-update" },
        { "about", "aura-about" },
        { "firewall", "aura-firewall" },
        { "vault", "aura-vault" },
        { "widgets", "aura-widgets" },
        { "notepad++", "aura-exec --yes notepad++.exe" },
        { "chrome", "aura-exec --yes chrome.exe" },
        { "calculator", "aura-calc" },
        { "terminal", "aura-devconsole" },
        { NULL, NULL },
    };
    int i;
    for (i = 0; map[i].k; i++) {
        if (contains(name, map[i].k)) {
            snprintf(buf, bufsz, "%s", map[i].v);
            return buf;
        }
    }
    return NULL;
}

int asst_parse(const char *input, const char *lang, AsstReply *r)
{
    char buf[1024], cmd[256];
    char *s;
    time_t now = time(NULL);
    struct tm tm;

    memset(r, 0, sizeof(*r));
    if (!input || !*input)
        return -1;
    snprintf(buf, sizeof(buf), "%s", input);
    s = lower(buf);
    while (*s == ' ' || *s == '\t')
        s++;
    localtime_r(&now, &tm);

    /* greetings — Arabic and English both */
    if (!strcmp(s, "hello") || !strcmp(s, "hi") || !strcmp(s, "hey") ||
        starts(s, "مرحبا") || starts(s, "اهلا") || !strcmp(s, "salam") ||
        starts(s, "السلام")) {
        reply(r, tr("hello")[0] == 'H' || !strncmp(s, "مر", 2) ||
                      !strncmp(s, "اه", 2) || !strncmp(s, "ال", 2)
                  ? (strncmp(s, "ال", 2) == 0 || strncmp(s, "مر", 2) == 0 ||
                     strncmp(s, "اه", 2) == 0
                         ? "مرحبًا! أنا أورا، مساعدك الشخصي — أعمل بدون اتصال بالكامل."
                         : "Hello! I am Aura, your personal assistant — fully offline.")
                  : "Hello! I am Aura, your personal assistant.",
              NULL, lang);
        return 0;
    }

    /* identity */
    if (contains(s, "who are you") || contains(s, "من انت") ||
        contains(s, "من أنت")) {
        reply(r, "I am Aura, the offline personal assistant of Aura OS — "
                 "fully offline. I can tell the time, calculate, open apps, "
                 "change settings, take notes, and report system status.",
              NULL, lang);
        return 0;
    }

    /* help */
    if (!strcmp(s, "help") || contains(s, "what can you do") ||
        contains(s, "ماذا تستطيع")) {
        reply(r, "Try: time · date · calculate 2+2 · open files · "
                 "status · set appearance dark · note buy milk · search "
                 "report",
              NULL, lang);
        return 0;
    }

    /* time / date */
    if (!strcmp(s, "time") || contains(s, "what time") ||
        contains(s, "الساعة") || contains(s, "الوقت")) {
        char t[64];
        strftime(t, sizeof(t), "%H:%M", &tm);
        snprintf(buf, sizeof(buf), "The time is %s", t);
        reply(r, buf, NULL, lang);
        return 0;
    }
    if (!strcmp(s, "date") || contains(s, "what day") ||
        contains(s, "اليوم") || contains(s, "التاريخ")) {
        char d[64];
        strftime(d, sizeof(d), "%A, %B %d %Y", &tm);
        snprintf(buf, sizeof(buf), "Today is %s", d);
        reply(r, buf, NULL, lang);
        return 0;
    }

    /* system status */
    if (!strcmp(s, "status") || contains(s, "system status") ||
        contains(s, "حالة النظام")) {
        struct sysinfo si;
        if (sysinfo(&si) == 0) {
            snprintf(buf, sizeof(buf),
                     "Aura OS is healthy: %lu GB memory installed, "
                     "uptime %ld minutes.",
                     si.totalram * (unsigned long)si.mem_unit /
                         (1024UL * 1024 * 1024),
                     si.uptime / 60);
        } else {
            snprintf(buf, sizeof(buf), "Aura OS is running.");
        }
        reply(r, buf, NULL, lang);
        return 0;
    }

    /* notes */
    if (starts(s, "note ") || starts(s, "ملاحظة ") ||
        starts(s, "اكتب ")) {
        const char *body = strchr(input, ' ');
        body = body ? body + 1 : input;
        while (*body == ' ')
            body++;
        snprintf(cmd, sizeof(cmd), "aura-widgets note %s", body);
        snprintf(buf, sizeof(buf), "Noted: %s", body);
        reply(r, buf, cmd, lang);
        return 0;
    }

    /* open an app */
    if (starts(s, "open ") || starts(s, "launch ") ||
        starts(s, "افتح ") || starts(s, "شغل ")) {
        if (app_command(s, cmd, sizeof(cmd))) {
            snprintf(buf, sizeof(buf), "Opening it now.");
            reply(r, buf, cmd, lang);
            return 0;
        }
        reply(r, "I could not find that application.", NULL, lang);
        return 0;
    }

    /* settings change */
    if (starts(s, "set ") || contains(s, "appearance")) {
        if (contains(s, "dark")) {
            snprintf(cmd, sizeof(cmd),
                     "aura-settings set appearance.mode Dark");
            reply(r, "Switching to dark appearance.", cmd, lang);
            return 0;
        }
        if (contains(s, "light")) {
            snprintf(cmd, sizeof(cmd),
                     "aura-settings set appearance.mode Light");
            reply(r, "Switching to light appearance.", cmd, lang);
            return 0;
        }
    }

    /* search */
    if (starts(s, "search ") || starts(s, "find ") ||
        starts(s, "ابحث ")) {
        const char *q = strchr(input, ' ');
        q = q ? q + 1 : input;
        snprintf(cmd, sizeof(cmd), "aura-files list Documents");
        snprintf(buf, sizeof(buf), "Searching for \"%s\" in your folders.",
                 q);
        reply(r, buf, cmd, lang);
        return 0;
    }

    /* calculation: expressions with an operator get evaluated */
    if (strpbrk(s, "+-*/^%") && strspn(s, "0123456789.+-*/^% ()") ==
                                     strlen(s)) {
        double result = 0;
        char err[128];
        if (calc_eval(input, &result, err, sizeof(err)) == 0) {
            snprintf(buf, sizeof(buf), "That is %g", result);
            reply(r, buf, NULL, lang);
        } else {
            reply(r, err, NULL, lang);
        }
        return 0;
    }

    /* fallback */
    reply(r, "I did not understand that. Say \"help\" to see what I can "
             "do offline.",
          NULL, lang);
    return 0;
}
