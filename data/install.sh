#!/usr/bin/env bash
# <summary>
# Installs Wobbledock for the current user from an unpacked release zip. No
# root, and nothing outside the user's own folders is touched.
#   ./install.sh
# </summary>
# <remarks>
# Copies the program and its icon to the user's data folder and writes a
# launcher entry that names the program's real path. That entry is what lets
# the desktop show the dock which windows are open; without it the dock
# shows launchers only.
# Safe to run again: it replaces the program and the entry with the same
# ones. It removes nothing. It does not start the dock at login by itself:
# the dock does that on its first run, and the "startWithSession" setting
# switches it off.
# </remarks>
set -euo pipefail

if [ "$(id -u)" -eq 0 ]; then
    echo "Run this as yourself, not as root: it installs for one user." >&2
    exit 1
fi

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
data="${XDG_DATA_HOME:-$HOME/.local/share}"
bindir="$data/wobbledock/bin"
entry="$data/applications/wobbledock.desktop"
template="$here/share/wobbledock/wobbledock.desktop.in"
icon="$here/share/icons/hicolor/scalable/apps/wobbledock.svg"
icondir="$data/icons/hicolor/scalable/apps"

[ -x "$here/bin/wobbledock" ] || { echo "ERROR: bin/wobbledock not found beside this script" >&2; exit 1; }
[ -f "$template" ] || { echo "ERROR: $template not found" >&2; exit 1; }
[ -f "$icon" ] || { echo "ERROR: $icon not found" >&2; exit 1; }

mkdir -p "$bindir" "$(dirname "$entry")" "$icondir"
install -m 755 "$here/bin/wobbledock" "$bindir/wobbledock"
# The launcher entry names its icon "wobbledock"; this is where the desktop
# looks for that name among the user's own icons.
install -m 644 "$icon" "$icondir/wobbledock.svg"
binary="$(readlink -f "$bindir/wobbledock")"

# The entry must name the real path of the program, with no link in between.
grep -v '^#' "$template" | sed "s|@WOBBLEDOCK_EXEC@|$binary|" > "$entry"
command -v kbuildsycoca6 >/dev/null && kbuildsycoca6 >/dev/null 2>&1 || true

echo "Wobbledock is installed for this user."
echo "Start it with: $binary"
