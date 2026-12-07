#!/bin/sh
# Builds lavat into out/. The compiler and flags come from the environment,
# so one script serves every target (see .github/workflows/release.yml):
#
#   asciiverse/build.sh                                       # Linux
#   LDFLAGS="-static -s" asciiverse/build.sh                  # Alpine, static
#   CFLAGS="-O2 -arch arm64" LDFLAGS="-arch arm64" asciiverse/build.sh   # macOS
#   CC=x86_64-w64-mingw32-gcc LDFLAGS="-static -s" EXE=.exe asciiverse/build.sh
#
# lavat.c includes termbox.h (termbox2, POSIX) everywhere but Windows, where
# it includes termbox_win.h, our console version of the calls it makes.
set -eu
cd "$(dirname "$0")/.."
CC="${CC:-cc}"
CFLAGS="${CFLAGS:--O2}"
LDFLAGS="${LDFLAGS:-}"
EXE="${EXE:-}"
mkdir -p out
$CC $CFLAGS lavat.c $LDFLAGS -lm -o "out/lavat$EXE"
echo "built lavat$EXE"
