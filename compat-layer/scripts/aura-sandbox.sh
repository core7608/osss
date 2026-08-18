#!/bin/sh
# Aura OS -- compat layer sandbox setup script
# GPL-3.0-or-later.
#
# Called by aura-exec before launching Wine. Sets up the namespace
# sandbox: new PID, mount, network, and UTS namespaces, with a
# minimal filesystem tree bind-mounted from the host.
#
# Usage: aura-sandbox.sh <app-id> <wine-binary> [args...]

set -e

APP_ID="${1:?Usage: aura-sandbox.sh <app-id> <wine> [args...]}"
shift

WINE="$1"
shift

COMPAT_ROOT="/usr/lib/aura/.compat"
PREFIX_DIR="${COMPAT_ROOT}/prefixes/${APP_ID}"
TMP_DIR="/tmp/aura-sandbox-${APP_ID}"

# Create sandbox directories
mkdir -p "${PREFIX_DIR}" "${TMP_DIR}"

# Unshare namespaces (requires root or CAP_SYS_ADMIN)
if [ "$(id -u)" = "0" ]; then
    unshare --mount --pid --net --uts --fork \
        --mount-proc="${TMP_DIR}/proc" \
        /bin/sh -c "
            hostname aura-sandbox
            mount --bind \"${PREFIX_DIR}\" \"${PREFIX_DIR}\"
            mount --make- private \"${PREFIX_DIR}\"
            mount -t tmpfs tmpfs \"${TMP_DIR}/tmp\"
            export TMPDIR=\"${TMP_DIR}/tmp\"
            export WINEPREFIX=\"${PREFIX_DIR}\"
            exec \"\$@\"
        " /bin/sh "${WINE}" "$@"
else
    # No sandboxing if not root (degraded mode)
    export WINEPREFIX="${PREFIX_DIR}"
    exec "${WINE}" "$@"
fi