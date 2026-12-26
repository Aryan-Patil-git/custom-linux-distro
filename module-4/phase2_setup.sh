#!/bin/sh
# Module 4 (ss2EQFF50d8): Phase 2 post-reboot system configuration script
set -eu

HOSTNAME="${1:-custom-linux}"
TIMEZONE="${2:-UTC}"

echo "[Phase 2] Configuring hostname: ${HOSTNAME}"
echo "${HOSTNAME}" > /etc/hostname

echo "[Phase 2] Configuring timezone: ${TIMEZONE}"
if [ -f "/usr/share/zoneinfo/${TIMEZONE}" ]; then
    ln -sf "/usr/share/zoneinfo/${TIMEZONE}" /etc/localtime
fi

echo "[Phase 2] Enabling networking & core services..."
ip link set lo up 2>/dev/null || true

echo "[Phase 2] Custom Linux distribution setup complete."
