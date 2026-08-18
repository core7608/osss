# Aura OS — i18n catalogs (45 languages)

Format: key=value per line (UTF-8). The l10n framework
(aura-ui/l10n.c) loads <lang>.txt with English fallback, selects the
espeak-ng voice, and right-aligns RTL languages (ar/ur/fa/he).

These are machine-generated starting points from the tools/gen-i18n.py
translation table — native speakers should review and extend each file
(community contribution path). Full script glyph rendering (Arabic,
CJK, Indic, Ethiopic, ...) lands with the embedded-font upgrade
(proposal #22); the catalogs already carry the correct strings.

Regenerate:  python3 tools/gen-i18n.py
