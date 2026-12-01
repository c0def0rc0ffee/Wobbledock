#!/usr/bin/env bash
# <summary>
# Turns screen recordings of the dock into looping GIFs for the README, one
# GIF per recording, and reports the size of each.
# </summary>
# <remarks>
# Takes recordings (webm, mp4, mkv, mov) or folders holding them. Each GIF is
# named after its recording and written to docs/media unless --out says
# otherwise. Uses ffmpeg only, in one pass per clip: a palette is built from
# the clip itself and frames are dithered against it, which keeps the dock's
# gradients clean. stats_mode=diff weights the palette towards the pixels that
# move, which suits a dock where most of the frame is still.
#
# An existing GIF is never written over without --replace. Each GIF is written
# to a .part file first and only renamed once ffmpeg succeeds, so a failed run
# never leaves a half written GIF under the real name; a failed .part file is
# left where it is and named in the output. Nothing is deleted; the only file
# ever replaced is a GIF of the same name, and only when --replace is given.
#
# See docs/SCREENSHOTS.md for the shot list and how to record.
# </remarks>
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
out="$root/docs/media"
width=720
fps=30
start=0
length=""
replace=no
warn_bytes=$((5 * 1024 * 1024))

# <summary>Prints how to call the script.</summary>
usage() {
    cat <<'EOF'
Usage: dev/make-gifs.sh [options] RECORDING_OR_FOLDER...

  --out DIR     where the GIFs go (default docs/media)
  --width N     width in pixels, height follows (default 720)
  --fps N       frames per second (default 30)
  --start S     seconds to skip at the start of each clip (default 0)
  --length S    seconds to keep after that (default the whole clip)
  --replace     write over a GIF that already exists
EOF
}

# <summary>Prints a message to stderr and stops with a failure code.</summary>
# <param name="1">The message.</param>
die() {
    echo "ERROR: $1" >&2
    exit 1
}

# <summary>Checks that a value is a positive whole number or decimal.</summary>
# <param name="1">The option name, for the error message.</param>
# <param name="2">The value given.</param>
# <remarks>Stops the script through die if the value is not a number.</remarks>
need_number() {
    [[ "$2" =~ ^[0-9]+([.][0-9]+)?$ ]] || die "$1 needs a number, got '$2'"
}

# <summary>Checks that a number is greater than zero.</summary>
# <param name="1">The option name, for the error message.</param>
# <param name="2">The value given, already checked by need_number.</param>
# <remarks>
# Width and frame rate of zero get past ffmpeg's own checks and either make
# an unusable GIF or crash it, so they are refused here instead.
# </remarks>
need_above_zero() {
    awk -v v="$2" 'BEGIN { exit !(v > 0) }' || die "$1 must be more than 0, got '$2'"
}

# <summary>Formats a byte count as megabytes to two places.</summary>
# <param name="1">The size in bytes.</param>
# <returns>The size as text, such as 2.41 MB.</returns>
megabytes() {
    awk -v b="$1" 'BEGIN { printf "%.2f MB", b / 1048576 }'
}

# <summary>Converts one recording to a GIF in the output folder.</summary>
# <param name="1">Path of the recording.</param>
# <returns>
# 0 when the GIF was written or skipped on purpose, 1 when ffmpeg failed.
# </returns>
convert_one() {
    local src="$1" name dst part filter trim=() size
    name="$(basename "${src%.*}")"
    dst="$out/$name.gif"
    part="$dst.part"

    if [ -e "$dst" ] && [ "$replace" != yes ]; then
        echo "SKIP  $name.gif already exists (use --replace to write over it)"
        return 0
    fi
    [ -e "$part" ] && die "$part is left from an earlier failed run. Look at it, move it aside and run again."

    [ "$start" != 0 ] && trim+=(-ss "$start")
    [ -n "$length" ] && trim+=(-t "$length")

    filter="fps=$fps,scale=$width:-2:flags=lanczos,split[a][b];[a]palettegen=stats_mode=diff[p];[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle"

    if ! ffmpeg -hide_banner -loglevel error -nostdin "${trim[@]}" -i "$src" \
            -vf "$filter" -loop 0 -f gif "$part"; then
        if [ -e "$part" ]; then
            echo "FAIL  $name.gif: ffmpeg failed, partial output left at $part" >&2
        else
            echo "FAIL  $name.gif: ffmpeg failed, nothing was written" >&2
        fi
        return 1
    fi
    mv -f "$part" "$dst"

    size="$(stat -c %s "$dst")"
    if [ "$size" -gt "$warn_bytes" ]; then
        echo "BIG   $name.gif  $(megabytes "$size")  over 5 MB: shorten the clip or lower --width or --fps"
    else
        echo "OK    $name.gif  $(megabytes "$size")"
    fi
}

inputs=()
while [ $# -gt 0 ]; do
    case "$1" in
        --out)     [ $# -ge 2 ] || die "--out needs a folder"; out="$2"; shift 2 ;;
        --width)   [ $# -ge 2 ] || die "--width needs a number"; need_number --width "$2"; need_above_zero --width "$2"; width="$2"; shift 2 ;;
        --fps)     [ $# -ge 2 ] || die "--fps needs a number"; need_number --fps "$2"; need_above_zero --fps "$2"; fps="$2"; shift 2 ;;
        --start)   [ $# -ge 2 ] || die "--start needs a number"; need_number --start "$2"; start="$2"; shift 2 ;;
        --length)  [ $# -ge 2 ] || die "--length needs a number"; need_number --length "$2"; length="$2"; shift 2 ;;
        --replace) replace=yes; shift ;;
        -h|--help) usage; exit 0 ;;
        -*)        usage >&2; die "unknown option $1" ;;
        *)         inputs+=("$1"); shift ;;
    esac
done

[ ${#inputs[@]} -gt 0 ] || { usage >&2; exit 1; }
command -v ffmpeg >/dev/null || die "ffmpeg not found: sudo apt install ffmpeg"

clips=()
for item in "${inputs[@]}"; do
    if [ -d "$item" ]; then
        while IFS= read -r -d '' f; do clips+=("$f"); done < <(
            find "$item" -maxdepth 1 -type f \( -iname '*.webm' -o -iname '*.mp4' -o -iname '*.mkv' -o -iname '*.mov' \) -print0 | sort -z)
    elif [ -f "$item" ]; then
        clips+=("$item")
    else
        die "not a file or folder: $item"
    fi
done
[ ${#clips[@]} -gt 0 ] || die "no recordings found (looked for webm, mp4, mkv and mov)"

# Two recordings with the same name would make the same GIF, and the second
# would either be skipped unseen or write over the first. Refuse up front.
dupes="$(for c in "${clips[@]}"; do b="$(basename "$c")"; echo "${b%.*}"; done | sort | uniq -d)"
[ -z "$dupes" ] || die "more than one recording would make the same GIF: $(echo "$dupes" | tr '\n' ' ')"

mkdir -p "$out"
failed=0
for clip in "${clips[@]}"; do
    convert_one "$clip" || failed=$((failed + 1))
done

echo
echo "${#clips[@]} recording(s), $failed failed. GIFs are in $out"
[ "$failed" -eq 0 ]
