#!/bin/sh
# Aura OS — CHANGELOG from Conventional Commits.
set -eu
SINCE="${1:-$(git describe --tags --abbrev=0 2>/dev/null || git rev-list --max-parents=0 HEAD)}"
VERSION="${2:-$(date +%Y.%m.%d)}"
TMP="$(mktemp)"; trap 'rm -f "$TMP"' EXIT
git log --format='%s' "$SINCE"..HEAD > "$TMP" 2>/dev/null || { echo "no commits"; exit 0; }
{ echo "# Changelog"; echo; echo "## $VERSION"; echo;
  while read -r l; do echo "- $l"; done < "$TMP"; } > CHANGELOG.md
cat > RELEASES.md <<EOF
# Aura OS releases

## $VERSION
- ISO + disk image signed (Ed25519) and checksummed; SBOM attached.
- Sources: kernel tarball + buildroot legal-info + this repository.

Artifacts: \`auraos.img\`, \`rootfs.iso9660\`, \`SHA256SUMS\`, \`sbom.json\`.
