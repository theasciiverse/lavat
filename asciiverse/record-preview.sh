#!/bin/sh
# Records the catalog preview at 100x30 (hub/RECORDING.md) the way av
# starts lavat: the warm gradient lamp with gravity, blobs heating on the
# floor, rising, merging, splitting and sinking again. Ended by SIGTERM,
# then each frame's pieces joined into one event (so no frame is caught
# half drawn) and re-encoded with only the changed cells at 12 fps (lavat
# draws about 11 frames a second at this size and speed). lavat seeds from the clock,
# so every take differs: watch it and take another if the blobs bunch up.
# Needs asciinema 3 and uv (for pyte).
#
#   asciiverse/record-preview.sh out/lavat asciiverse/lavat.cast [seconds]
set -eu
binary=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
case $2 in /*) out=$2 ;; *) out=$(pwd)/$2 ;; esac
seconds=${3:-32}
here=$(cd "$(dirname "$0")" && pwd)
home=$(mktemp -d)
trap 'rm -rf "$home"' EXIT
mkdir "$home/bin" && cp "$binary" "$home/bin/lavat"
cd "$home"  # nothing in the recording names a local path
HOME="$home" PATH="$home/bin:$PATH" TERM=xterm-256color COLORTERM=truecolor LANG=C.UTF-8 \
asciinema rec --headless --overwrite -q \
  --window-size 100x30 --idle-time-limit 2 \
  --capture-env "TERM,COLORTERM,LANG" --title "lavat" \
  --command "timeout --foreground -s TERM $seconds lavat -g -c FF2000 -k FFEE00 -R 2 -G -s 6" \
  "$home/raw.cast"
python3 -I "$here/cast-join-frames.py" "$home/raw.cast" "$home/joined.cast"
uv run -q --with pyte python -I "$here/cast-cap-fps.py" "$home/joined.cast" "$out" 12
ls -l "$out"
