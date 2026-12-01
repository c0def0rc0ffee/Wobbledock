#!/usr/bin/env bash
# <summary>
# Runs a demo dock for recording the README's screenshots and GIFs, pinned
# with well known applications and kept apart from your own dock's settings.
#   dev/demo-dock.sh            start the demo dock
#   dev/demo-dock.sh --fresh    start again from dev/demo/wobbledockrc
# </summary>
# <remarks>
# The dock reads WOBBLEDOCK_SETTINGS_FILE in place of the usual settings file,
# so this runs on a working copy of dev/demo/wobbledockrc kept outside the
# project. Changes made in Settings while recording go to that copy and are
# kept between runs. --fresh moves the old copy aside with the date and time
# in its name, rather than deleting it, and starts from the template again.
#
# Only one dock runs per session, so your own dock has to be quit first
# (right click it, Quit Wobbledock). This script never stops it for you.
# Start your own again afterwards from the application menu or dev/run.sh.
#
# The template pins fourteen well known applications and sets showRunning to
# false, so nothing you happen to have open appears on the dock. It carries
# no comments because the settings reader does not treat # as a comment: a
# commented line with an = in it is read as a setting and written back.
#
# Uses the binary dev/run.sh installs, and sets the same two guards as
# dev/run.sh: no autostart entry, and no power actions from the menu.
# See docs/SCREENSHOTS.md for what to record.
# </remarks>
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
data="${XDG_DATA_HOME:-$HOME/.local/share}/wobbledock-dev"
binary="$data/bin/wobbledock"
template="$root/dev/demo/wobbledockrc"
copy="$data/demo/wobbledockrc"

# <summary>Prints a message to stderr and stops with a failure code.</summary>
# <param name="1">The message.</param>
die() {
    echo "ERROR: $1" >&2
    exit 1
}

case "${1:-}" in
    "")      fresh=no ;;
    --fresh) fresh=yes ;;
    -h|--help) sed -n '3,6p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
    *)       die "unknown option $1 (try --help)" ;;
esac

[ -x "$binary" ] || die "no dock built yet: run dev/run.sh once, quit that dock, then run this again"
[ -f "$template" ] || die "template missing: $template"

if pgrep -x wobbledock >/dev/null; then
    die "a dock is already running. Quit it first (right click it, Quit Wobbledock), then run this again"
fi

mkdir -p "$(dirname "$copy")"
if [ "$fresh" = yes ] && [ -e "$copy" ]; then
    aside="$copy.$(date +%Y-%m-%dT%H%M%S)"
    mv "$copy" "$aside"
    echo "Old demo settings moved aside to $aside"
fi
[ -e "$copy" ] || cp "$template" "$copy"

if ! [ -e /usr/share/applications/emacs.desktop ] && ! [ -e "${XDG_DATA_HOME:-$HOME/.local/share}/applications/emacs.desktop" ]; then
    echo "Note: Emacs is not installed, so its launcher will not show. sudo apt install emacs"
fi

echo "Demo dock running on $copy"
echo "Quit it from its right click menu when you are done, then start your own dock again."

export WOBBLEDOCK_SETTINGS_FILE="$copy"
export WOBBLEDOCK_NO_AUTOSTART=1
export WOBBLEDOCK_NO_POWER=1
export QT_FORCE_STDERR_LOGGING=1
exec "$binary"
