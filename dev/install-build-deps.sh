#!/usr/bin/env bash
# <summary>
# Installs the build tools and development headers Wobbledock needs on a
# Kubuntu or Ubuntu machine, or since 3.5.0 on Linux Mint 22 for the X11
# build (PLAN.md section 25). This is the only step in the project that
# needs root.
# </summary>
# <remarks>
# Safe to run again: apt-get skips anything already installed. It installs
# from the distribution's own archive only, adds no repositories, removes
# nothing and, as simulated on 26th November 2026, upgrades nothing either. The
# package lists are the single source for PLAN.md section 8 (Plasma) and
# docs/BUILDING.md (Linux Mint, X11); if one changes, change both. Run it with sudo, it refuses otherwise so that a
# half finished run never happens.
# </remarks>
set -euo pipefail

if [ "$(id -u)" -ne 0 ]; then
    echo "Run this with sudo: sudo bash \"$0\"" >&2
    exit 1
fi

# The package lists are refreshed first, so the choice below is made on
# what the archive offers now. A failed refresh must not stop the install:
# one unrelated third party source with no release file makes apt-get update
# exit non zero even though the distribution's own lists refreshed fine.
apt-get update || echo "WARNING: apt-get update reported errors (see above). Carrying on with the lists that did refresh." >&2

# Where the archive has KDE Frameworks 6 (Kubuntu, Ubuntu 24.10 and later),
# the Plasma build's list; where it has not (Linux Mint 22, Ubuntu 24.04),
# the X11 build's list, on Qt 6.4 with xcb and no KDE libraries.
if [ -n "$(apt-cache policy libkf6statusnotifieritem-dev 2>/dev/null | awk '/Candidate:/ && $2 != "(none)" {print $2}')" ]; then
    kind=plasma
else
    kind=x11
fi
echo "Installing the $kind build's packages"

x11_packages=(
    cmake
    ninja-build
    extra-cmake-modules
    pkg-config
    qt6-base-dev
    qt6-base-private-dev
    qt6-declarative-dev
    qml6-module-qtquick
    qml6-module-qtquick-controls
    qml6-module-qtquick-layouts
    qml6-module-qtquick-window
    qml6-module-qtquick-templates
    qml6-module-qtqml
    qml6-module-qtqml-models
    qml6-module-qtqml-workerscript
    qml6-module-qttest
    qml6-module-qt5compat-graphicaleffects
    qt6-gtk-platformtheme
    libqt6svg6
    libxcb1-dev
    libxcb-shape0-dev
    libgl-dev
    dpkg-dev
    fakeroot
)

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
    # The X11 code as well, so a Plasma build also runs in Plasma's own X11
    # session (PLAN.md section 25.3).
    pkg-config
    qt6-base-private-dev
    libxcb1-dev
    libxcb-shape0-dev
)

if [ "$kind" = x11 ]; then
    packages=( "${x11_packages[@]}" )
fi

apt-get install -y --no-install-recommends "${packages[@]}"

echo
echo "Build dependencies installed:"
for p in "${packages[@]}"; do
    printf '  %-32s %s\n' "$p" "$(dpkg-query -W -f='${Version}' "$p" 2>/dev/null || echo MISSING)"
done
