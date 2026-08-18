/* Aura OS — aura-ui: lightweight localization (45 languages).
 * GPL-3.0-or-later.
 *
 * Catalog format: one "key=value" per line (UTF-8, '#' comments),
 * shipped under /usr/share/aura/i18n/<lang>.txt. English is the
 * fallback. The framework is dependency-free; full script glyph
 * rendering (Arabic, CJK, ...) lands with the embedded-font upgrade
 * (proposal #22) — catalogs already carry the correct text.
 */
#ifndef AURA_L10N_H
#define AURA_L10N_H

/* Load a catalog; returns 0 on success (falls back to English data). */
int l10n_load(const char *lang, const char *dir);

/* Translate a key; returns the key itself when unknown. */
const char *tr(const char *key);

/* The current language code (e.g. "ar", "en"). */
const char *l10n_current(void);

/* 1 when the language is right-to-left (ar, ur, fa, he, ...). */
int l10n_rtl(void);

/* Count catalogs in dir; lists their codes in *out (caller frees). */
int l10n_langs(const char *dir, char ***out);

/* espeak-ng voice for the language ("" = platform default). */
const char *l10n_voice(const char *lang);

#endif
