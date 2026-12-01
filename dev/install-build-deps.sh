#!/usr/bin/env bash
# <summary>
# Installs the build tools and development headers Wobbledock needs on a
# Kubuntu or Ubuntu machine. This is the only step in the project that
# needs root.
# </summary>
# <remarks>
# Safe to run again: apt-get skips anything already installed. It installs
# from the distribution's own archive only, adds no repositories, removes
# nothing and, as simulated on 26th November 2026, upgrades nothing either. The
# package list is the single source for PLAN.md section 8; if
# one changes, change both. Run it with sudo, it refuses otherwise so that a
# half finished run never happens.
# </remarks>
set -euo pipefail

if [ "$(id -u)" -ne 0 ]; then
    echo "Run this with sudo: sudo bash \"$0\"" >&2
    exit 1
fi

packages=(
    cmake
    ninja-build
    extra-cmake-modules
    qt6-declarative-dev
    qt6-wayland-dev
    liblayershellqtinterface-dev
    qml6-module-qttest
    plasma-wayland-protocols
    libkf6statusnotifieritem-dev
)

# A failed refresh must not stop the install: one unrelated third party
# source with no release file makes apt-get update exit non zero even though
# the distribution's own lists refreshed fine.
apt-get update || echo "WARNING: apt-get update reported errors (see above). Carrying on with the lists that did refresh." >&2
apt-get install -y --no-install-recommends "${packages[@]}"

echo
echo "Build dependencies installed:"
for p in "${packages[@]}"; do
    printf '  %-32s %s\n' "$p" "$(dpkg-query -W -f='${Version}' "$p" 2>/dev/null || echo MISSING)"
done
