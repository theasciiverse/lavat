# lavat (Asciiverse packaging)

Angel Jumbo's lava lamp of metaballs (one C file, `lavat.c`, on the
vendored single-header termbox2 `termbox.h`), MIT, packaged for the
Asciiverse catalog as a demo (kind `art`, id `lavat`). Not our code: keep
changes small, list every one in `PATCHES.md`, and offer fixes upstream.

- Remotes: `upstream` is github.com/AngelJumbo/lavat (branch `main`),
  `origin` is github.com/theasciiverse/lavat.
- Branch `asciiverse` = upstream plus our commits; merge new upstream
  releases in (the branch is published, so no rebasing).
- Windows: termbox2 is POSIX only; `termbox_win.h` is our console version
  of the calls lavat makes. A new termbox call in `lavat.c` needs adding
  there too.
- Release: tag `v<upstream version>-av.<n>` (first `v3.0.0-av.1`), push
  only that tag; the workflow runs on `*-av.*` tags.
- av starts it as `lavat -g -c FF2000 -k FFEE00 -R 2 -G -s 6`; q, Esc and
  Ctrl+C quit.
- Local build: `asciiverse/build.sh` (out/lavat). Static: in Alpine with
  `LDFLAGS="-static -s" asciiverse/build.sh`, best in a copy of the tree,
  since the container writes root-owned files.
- Preview: `asciiverse/record-preview.sh out/lavat asciiverse/lavat.cast`
  (asciinema 3 and uv); lavat seeds from the clock, so each take differs.
- Tests and recordings under `systemd-run --user --scope -p MemoryMax=4G`.
