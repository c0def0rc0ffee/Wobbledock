#!/usr/bin/env bash
# <summary>
# Builds the phase 0 proof, installs it for the current user where KWin can
# match it to a launcher entry, and runs it.
#   dev/run-phase0.sh [--no-entry] [arguments for wobbledock-phase0]
# </summary>
# <param name="--no-entry">
# Run without installing the launcher entry, to show the refused case.
# </param>
# <remarks>
# Nothing is built inside the project folder: the build tree goes under the
# cache directory and the binary is copied to one stable path under the
# user's data directory, because KWin matches a program to its launcher
# entry by the binary's real path and a path that moved would lose the
# permission. The entry is written at run time from the real path, so no
# machine path is stored in the repository. Needs no root. It writes two
# things outside the project: the binary under the data directory and one
# hidden launcher entry, both named wobbledock-phase0 and both safe to leave.
# </remarks>
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build="${XDG_CACHE_HOME:-$HOME/.cache}/wobbledock/build"
data="${XDG_DATA_HOME:-$HOME/.local/share}"
bindir="$data/wobbledock-dev/bin"
entry="$data/applications/wobbledock-phase0.desktop"

install_entry=1
if [ "${1:-}" = "--no-entry" ]; then
    install_entry=0
    shift
fi

for tool in cmake ninja; do
    command -v "$tool" >/dev/null || { echo "ERROR: $tool is not installed. Run dev/install-build-deps.sh with sudo first." >&2; exit 1; }
done

cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DWOBBLEDOCK_BUILD_PHASE0=ON >/dev/null
cmake --build "$build" --target wobbledock-phase0

mkdir -p "$bindir"
install -m 755 "$build/dev/phase0/wobbledock-phase0" "$bindir/wobbledock-phase0"
binary="$(readlink -f "$bindir/wobbledock-phase0")"

if [ "$install_entry" -eq 1 ]; then
    mkdir -p "$(dirname "$entry")"
    cat > "$entry" <<ENTRY
[Desktop Entry]
Type=Application
Name=Wobbledock phase 0 proof
Exec=$binary
NoDisplay=true
X-KDE-Wayland-Interfaces=org_kde_plasma_window_management,org_kde_plasma_activation_feedback
ENTRY
    command -v kbuildsycoca6 >/dev/null && kbuildsycoca6 >/dev/null 2>&1 || true
    echo "PHASE0 entry=installed"
else
    if [ -e "$entry" ]; then
        echo "PHASE0 entry=already-present (left in place; --no-entry cannot show the refused case)"
    else
        echo "PHASE0 entry=absent"
    fi
fi

export QT_FORCE_STDERR_LOGGING=1
exec "$binary" "$@"
