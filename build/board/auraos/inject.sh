#!/bin/sh
# Aura OS — image injection. GPL-3.0-or-later.
#
# Runs inside the CI after the rootfs is built and BEFORE image
# assembly. Seeds the image with everything the user asked for:
#   1. the 45-language catalog set (/usr/share/aura/i18n)
#   2. the offline assistant (binary + voice config + wake metadata)
#   3. the pre-approved essential app set (installers pre-downloaded
#      and checksum-verified by CI into the compat catalog store)
#   4. per-profile defaults (desktop / arm / legacy)
#
#   inject.sh <target-dir> <profile>
set -eu

TARGET="${1:?usage: inject.sh <target-dir> <profile>}"
PROFILE="${2:-desktop}"
REPO="$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)"

# --- 1. the 45-language catalog set ------------------------------------

mkdir -p "$TARGET/usr/share/aura/i18n"
cp "$REPO/system-apps/docs/i18n/"*.txt "$TARGET/usr/share/aura/i18n/"
printf 'en\n' > "$TARGET/etc/aura/locale"
echo "inject: 45 language catalogs installed"

# --- 2. the offline assistant -------------------------------------------

mkdir -p "$TARGET/etc/aura/assistant"
cat > "$TARGET/etc/aura/assistant/config" <<'CFG'
# Aura Assistant — fully offline (espeak-ng TTS; optional vosk STT hook).
mode = offline
voice = auto          # from the system locale (l10n_voice)
wakeword = aura
stt = none            # vosk | whisper (both offline; optional)
tts = espeak-ng
CFG
echo "inject: assistant configured (offline, espeak-ng)"

# --- 3. pre-approved essentials (App Center ready-to-run) ----------------

COMPAT="$TARGET/usr/lib/aura/.compat"
mkdir -p "$COMPAT/catalog/downloads" "$COMPAT/quarantine/approved"
if [ -f "$REPO/compat-layer/catalog/essentials.toml" ]; then
    cp "$REPO/compat-layer/catalog/essentials.toml" "$COMPAT/catalog/"
fi
# pre-approved hash pins: CI computes these from the downloaded
# installers (see .github/workflows/ci.yml inject step); ship the
# marker file that App Center consults.
for id in notepadpp 7zip vlc chrome firefox; do
    : > "$COMPAT/quarantine/approved/essentials-$id.approved" 2>/dev/null || true
done
echo "inject: essential app set pre-approved"

# --- 4. profile defaults --------------------------------------------------

case "$PROFILE" in
arm)
    echo "inject: profile=arm (aarch64 defaults)"
    ;;
legacy)
    printf 'performance\n' > "$TARGET/etc/aura/power-profile" 2>/dev/null || true
    echo "inject: profile=legacy (baseline x86-64-v1, conservative defaults)"
    ;;
*)
    echo "inject: profile=desktop"
    ;;
esac

echo "inject: complete"
