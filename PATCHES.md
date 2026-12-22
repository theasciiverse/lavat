# Changes from upstream

This is the Asciiverse packaging of Angel Jumbo's lavat
(github.com/AngelJumbo/lavat, the `upstream` remote), a lava lamp of
metaballs drawn in half blocks on termbox2. Its history is kept whole, up
to upstream's commit `b354ec8`, the v3.0.0 release (2026-01-27); everything
after it is ours, on branch `asciiverse`. MIT License (`LICENSE`), like the
original; the vendored `termbox.h` is termbox2 under its own MIT notice
(nsf and Adam Saponara).

## Fixes in `lavat.c`

- **SIGTERM, SIGHUP, SIGQUIT and an outside SIGINT put the terminal back.**
  Upstream installed no handler for them, so a `kill` left the alternate
  screen up, the cursor hidden and the tty raw. They now end the program
  the way q does, then exit with the signal's status (143 for SIGTERM).
  q, Esc and Ctrl+C already quit cleanly upstream and are unchanged.
- **A resize no longer flips the speed.** `init_params()`, which runs on
  every resize, turned the `-s` value into a frame delay by computing
  `11 - speed` in place, so each resize swapped fast and slow (with `-s 10`
  the delay went from 17 ms to 167 ms and back, measured with strace). The
  conversion now happens once, before the first `init_params()`.
- **Gradient mode with a black or white base no longer breaks.**
  `set_pallete()` divided by the base colour's average and by 255 minus it:
  `-g` alone (base 000000, the default) made 0/0 and drew garbage colours
  (UBSan: shift of a negative value), and `-g -c FFFFFF` died of SIGFPE.
  Both edges are now handled as the formula means them.
- **Gradient mode falls back to 256 colours.** `-g` sends 24-bit colour
  when `COLORTERM` says `truecolor` or `24bit` (or `TERM` ends in
  `direct`, or Windows Terminal), and otherwise the nearest colours of the
  xterm 256, so the lamp keeps its glow in terminals without 24-bit colour.
- **A window narrower than the margins** (`-C` with a big radius) could make
  `rand() % 0` when placing the balls; the span is kept at one cell or more.
- `tb_init()` failing (no terminal) now prints a message and exits 1
  instead of spinning in the draw loop.

## Windows (`termbox_win.h`)

termbox2 is POSIX only (termios, ioctl, select, SIGWINCH), so on Windows
`lavat.c` includes `termbox_win.h` instead: the dozen termbox calls lavat
makes, written for the Windows console. It draws with VT escape sequences
from a cell buffer and sends only changed cells, reads keys and notices
resizes through the console input API, and puts the console's modes, code
page and screen back on exit; Ctrl+C arrives as a key as on Unix, and
Ctrl+Break ends it like SIGTERM. Not run here: Windows is built and
checked by the release workflow only. Built by the release
workflow with MinGW (and compile-checked here with `-Wall -Wextra`); it
needs Windows 10 or later for VT sequences.

## Packaging

- `asciiverse/build.sh` builds `out/lavat` for every target from the
  environment's compiler and flags; `asciiverse/package.sh` packs one
  target for av (binary at the top, README, LICENSE, this file).
- `.github/workflows/release.yml` builds on our tags (`*-av.*`): static
  musl Linux (x86-64 and ARM64, in Alpine), macOS (`macos-15-intel` and
  `macos-15`), Windows (MinGW), plus SHA256SUMS.
- `asciiverse/record-preview.sh` records `asciiverse/lavat.cast`, the
  catalog preview: 32 seconds at 100x30 the way av starts it, each frame's
  output chunks joined into one event by `asciiverse/cast-join-frames.py`
  so no frame is sampled half drawn, then re-encoded at 12 fps by
  `asciiverse/cast-cap-fps.py` (from demos/calm).
- `.gitignore` also ignores `out/`, `stage/` and `dist/`.
- README.md opens with a short note on playing it through av; the original
  text follows unchanged.

av starts it as `lavat -g -c FF2000 -k FFEE00 -R 2 -G -s 6`: gradient
from deep red at the rim to a yellow-hot core, a rim of 2, gravity and
buoyancy, ten blobs, a touch faster than the default.

## Checked

- Linux, native (glibc) and static (Alpine 3.22, musl): in tmux at 100x30,
  q, Esc and Ctrl+C exit 0, SIGTERM 143 and SIGHUP 129, each time with the
  tty settings identical to before, the alternate screen off and the
  cursor shown (upstream left both up on SIGTERM and SIGHUP).
- Resizes through 20x6, 3x2, 1x1, 2x1, 160x45 and back to 100x30, with the
  runtime keys pressed afterwards, under ASan and UBSan with five option
  sets (`-g` gradient with gravity, `-C -r 10 -b 20`, `-p3` with a rim,
  `-F` custom characters, `-g` alone): clean, and the lamp filled the new
  width each time.
- Gradient output checked in both modes: `38;2` colours with
  `COLORTERM=truecolor`, `38;5` colours without it.
- macOS and Windows: built by the release workflow only.

- Windows ARM64 (aarch64-pc-windows-gnu, v3.0.0-av.2): the same Windows build,
  cross-compiled on Linux with llvm-mingw 20261202 (pinned by sha256) beside
  the x64 MinGW build. No source change.
- macOS archives in v3.0.0-av.2 are carried over unchanged from v3.0.0-av.1 (Mac
  runners oversubscribed; no Mac-side change).
