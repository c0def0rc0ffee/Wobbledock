#!/usr/bin/env bash
# <summary>
# Builds Wobbledock, runs the unit tests, copies the binary to one stable path
# for the current user, installs its launcher entry and icon there too and
# starts it.
#   dev/run.sh [arguments for wobbledock]
# </summary>
# <remarks>
# The stable path matters from phase 2 on: KWin matches a program to its
# launcher entry by the binary's real path (PLAN.md section 5.5), so the
# binary must not move between builds. Nothing is built or installed inside
# the project folder, and no root is needed. WOBBLEDOCK_NO_AUTOSTART is set
# so that a development build never registers itself to start at login. A
# red test run stops here and nothing is started.
# </remarks>
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
bindir="${XDG_DATA_HOME:-$HOME/.local/share}/wobbledock-dev/bin"

build="$("$root/dev/build.sh" | tail -n 1)"

mkdir -p "$bindir"
install -m 755 "$build/src/wobbledock" "$bindir/wobbledock"

# The launcher entry is written from the template with the binary's real
# path, so no machine path is stored in the repository. It is installed for
# the current user only, which phase 0 showed is enough for KWin.
binary="$(readlink -f "$bindir/wobbledock")"
entry="${XDG_DATA_HOME:-$HOME/.local/share}/applications/wobbledock.desktop"
icondir="${XDG_DATA_HOME:-$HOME/.local/share}/icons/hicolor/scalable/apps"
mkdir -p "$(dirname "$entry")" "$icondir"
install -m 644 "$root/data/icons/wobbledock.svg" "$icondir/wobbledock.svg"
command grep -v '^#' "$root/data/wobbledock.desktop.in" | sed "s|@WOBBLEDOCK_EXEC@|$binary|" > "$entry"
command -v kbuildsycoca6 >/dev/null && kbuildsycoca6 >/dev/null 2>&1 || true

export QT_FORCE_STDERR_LOGGING=1
# A development build must not register itself to start at login.
export WOBBLEDOCK_NO_AUTOSTART=1
# A development run can never ask the desktop for its restart or shut down
# screen: the menu's two power buttons only write a line to the log.
export WOBBLEDOCK_NO_POWER=1
exec "$bindir/wobbledock" "$@"
