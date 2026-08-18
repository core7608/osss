/* Aura OS — aura-assistant: the offline personal assistant.
 * GPL-3.0-or-later.
 *
 * Siri/Google-Assistant-style assistant that runs entirely offline:
 * intent engine (pure C, unit tested), espeak-ng text-to-speech
 * (verified: real WAV output in ar + en), and optional offline STT
 * hooks (vosk / whisper.cpp) documented in the app README. No cloud,
 * no telemetry — responses are computed locally.
 */
#ifndef AURA_ASSISTANT_H
#define AURA_ASSISTANT_H

typedef struct {
    char text[1024];     /* the reply to show / speak */
    char action[512];    /* a command to run ("" = nothing) */
    char voice[16];      /* espeak voice ("" = default) */
} AsstReply;

/* Parse one input line and fill the reply. lang selects the voice.
 * Returns 0 when a reply was produced, -1 when the input was empty. */
int asst_parse(const char *input, const char *lang, AsstReply *r);

/* Speak the reply through espeak-ng (offline). Returns the child's
 * exit code, or -1 when espeak-ng is unavailable (silent fallback). */
int asst_speak(const AsstReply *r);

/* Write the reply as a WAV file (test hook; same engine as speak). */
int asst_speak_to_wav(const AsstReply *r, const char *path);

#endif
