/* Aura OS — aura-assistant: TTS + UI. GPL-3.0-or-later. */
#define _GNU_SOURCE
#include "assistant.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../aura-ui/ui.h"
#include "../aura-ui/l10n.h"
#include "../theming/tokens.h" /* NOLINT */

int asst_speak(const AsstReply *r)
{
    pid_t pid;
    int status;

    pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0) {
        int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) {
            dup2(devnull, 2);
            close(devnull);
        }
        if (r->voice && *r->voice)
            execlp("espeak-ng", "espeak-ng", "-v", r->voice, r->text,
                   (char *)NULL);
        execlp("espeak-ng", "espeak-ng", r->text, (char *)NULL);
        /* the buildroot image ships classic espeak; same interface */
        if (r->voice && *r->voice)
            execlp("espeak", "espeak", "-v", r->voice, r->text,
                   (char *)NULL);
        execlp("espeak", "espeak", r->text, (char *)NULL);
        _exit(127);
    }
    if (waitpid(pid, &status, 0) < 0)
        return -1;
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

int asst_speak_to_wav(const AsstReply *r, const char *path)
{
    pid_t pid;
    int status;

    pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0) {
        if (r->voice && *r->voice)
            execlp("espeak-ng", "espeak-ng", "-v", r->voice, "-w", path,
                   r->text, (char *)NULL);
        execlp("espeak-ng", "espeak-ng", "-w", path, r->text, (char *)NULL);
        if (r->voice && *r->voice)
            execlp("espeak", "espeak", "-v", r->voice, "-w", path,
                   r->text, (char *)NULL);
        execlp("espeak", "espeak", "-w", path, r->text, (char *)NULL);
        _exit(127);
    }
    if (waitpid(pid, &status, 0) < 0)
        return -1;
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

/* --- UI: the assistant orb + reply bubble ------------------------------ */

static void render_assistant(AuraCanvas *c, int x, int y, int w, int h,
                             const char *query, const char *answer)
{
    int cx = x + w / 2, cy = y + 100;
    AuraColor accent = ui_dark ? (AuraColor)AURA_COLOR_DARK_ACCENT
                               : (AuraColor)AURA_COLOR_LIGHT_ACCENT;
    AuraColor txt = ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_PRIMARY
                            : (AuraColor)AURA_COLOR_LIGHT_TEXT_PRIMARY;
    AuraColor txt2 = ui_dark ? (AuraColor)AURA_COLOR_DARK_TEXT_SECONDARY
                             : (AuraColor)AURA_COLOR_LIGHT_TEXT_SECONDARY;
    AuraColor surface = ui_dark ? (AuraColor)AURA_COLOR_DARK_SURFACE
                                : (AuraColor)AURA_COLOR_LIGHT_SURFACE;
    int i;

    ui_window(c, x, y, w, h, "Aura Assistant", true);

    /* orb: layered rings (Siri-style, our own drawing) */
    for (i = 0; i < 4; i++) {
        AuraColor ring = accent;
        ring.a = (uint8_t)(90 - i * 18);
        draw_ring(c->pix, c->w, c->h, cx, cy, 26 + i * 8, 3, ring);
    }
    draw_circle(c->pix, c->w, c->h, cx, cy, 20, accent);

    draw_text(c->pix, c->w, c->h, x + 30, y + 170, query, 2, txt);
    draw_rounded_rect(c->pix, c->w, c->h, x + 30, y + 210, w - 60, 90, 14,
                      surface);
    draw_text(c->pix, c->w, c->h, x + 46, y + 226, answer, 1, txt);
    draw_text(c->pix, c->w, c->h, x + 46, y + 262,
              "offline · no cloud · speaks with espeak-ng", 1, txt2);
}

/* --- CLI ---------------------------------------------------------------- */

static void usage(const char *prog)
{
    fprintf(stderr,
            "aura-assistant — the Aura OS offline personal assistant\n"
            "usage: %s QUERY                    ask (text reply)\n"
            "       %s --speak QUERY            ask and speak (espeak-ng)\n"
            "       %s --wav QUERY OUT.wav      synthesize to a file\n"
            "       %s --render OUT.ppm [query] screenshot\n",
            prog, prog, prog, prog);
}

int main(int argc, char **argv)
{
    const char *lang = getenv("AURA_LANG");
    AsstReply r;

    if (!lang || !*lang)
        lang = "en";

    if (argc >= 3 && !strcmp(argv[1], "--speak")) {
        if (asst_parse(argv[2], lang, &r) != 0)
            return 1;
        printf("%s\n", r.text);
        return asst_speak(&r) == 0 ? 0 : 1;
    }
    if (argc >= 4 && !strcmp(argv[1], "--wav")) {
        if (asst_parse(argv[2], lang, &r) != 0)
            return 1;
        printf("%s\n", r.text);
        return asst_speak_to_wav(&r, argv[3]) == 0 ? 0 : 1;
    }
    if (argc >= 3 && !strcmp(argv[1], "--render")) {
        const char *query = argc >= 4 ? argv[3] : "What can you do?";
        AuraCanvas *c = ui_canvas(640, 420,
                                  ui_dark ? (AuraColor)AURA_COLOR_DARK_BACKGROUND
                                          : (AuraColor)AURA_COLOR_LIGHT_BACKGROUND);
        char answer[512];
        if (!c)
            return 1;
        if (asst_parse(query, lang, &r) == 0)
            snprintf(answer, sizeof(answer), "%s", r.text);
        else
            snprintf(answer, sizeof(answer), "%s", "Say \"help\" to start.");
        render_assistant(c, 10, 10, 620, 400, query, answer);
        ui_save_ppm(c, argv[2]);
        ui_canvas_free(c);
        return 0;
    }
    if (argc >= 2) {
        if (asst_parse(argv[1], lang, &r) != 0)
            return 1;
        printf("%s\n", r.text);
        if (*r.action)
            printf("[action] %s\n", r.action);
        return 0;
    }
    usage(argv[0]);
    return 2;
}
