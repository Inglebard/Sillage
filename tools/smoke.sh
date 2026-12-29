#!/bin/sh
# Check that a packaged binary starts, draws and leaves cleanly: smoke.sh BINARY [RUNNER]
# Meant for a bare Debian container of the target architecture (see .github/workflows/build.yml).
set -eu
binary=$(realpath "$1")
runner=${2:-}
set -- "$binary"
if [ -n "$runner" ]; then set -- "$runner" "$binary"; fi
dir=$(mktemp -d)
lang=$(realpath "$(dirname "$0")/../lang")
cp "$lang"/lang-*.txt "$dir/"
cd "$dir"
export SILLAGE_WINDOW=1 SILLAGE_CONF=conf SDL_AUDIODRIVER=dummy SDL_OPENGL_ES_DRIVER=1

# SIGTERM must make the game save and return 0. "timeout" then reports the game's own status.
xvfb-run -a -s "-screen 0 640x480x24" timeout --preserve-status -k 10 20 "$@" > log.txt 2>&1 || {
  status=$?
  cat log.txt
  echo "FAIL: exit status $status"
  exit 1
}
cat log.txt
grep -q 'OpenGL ES' log.txt
grep -q 'language: lang-en.txt' log.txt || { echo 'FAIL: language files not found'; exit 1; }
if grep -qE 'missing function|shader:|framebuffer .* refused|cannot (link|save)' log.txt; then echo "FAIL: graphics error"; exit 1; fi
echo "OK: $(basename "$binary")"
