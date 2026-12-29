#!/bin/bash
# Run the scripted playthrough in French, then in English: run_tests.sh PROGRAM [RUNNER...]
# RUNNER is an optional emulator, such as qemu-aarch64-static.
# Set SHORT=1 to skip most of the random-input stress test. Screenshots go to build/test/<language>/shots.
set -euo pipefail
cd "$(dirname "$0")/.."

program=$(realpath "$1"); shift
display=()
if [ -z "${DISPLAY:-}" ]; then display=(xvfb-run -a -s "-screen 0 720x480x24"); fi

export SILLAGE_WINDOW=1 SILLAGE_CONF=conf SDL_AUDIODRIVER=dummy SDL_OPENGL_ES_DRIVER=1
export ASAN_OPTIONS=detect_leaks=0 # graphics drivers leak on exit

for language in french english; do
  dir=build/test/$language
  rm -rf "$dir"
  mkdir -p "$dir/conf"
  cp lang/lang-*.txt tests/lang-xx.txt "$dir/"
  echo "== playthrough in $language"
  (
    cd "$dir"
    if [ "$language" = english ]; then export ENGLISH=1; fi
    "${display[@]}" "$@" "$program" > log.txt 2>&1 || { iconv -f latin1 -t utf8 log.txt | grep -vE '^ok' | tail -40; exit 1; }
    tail -1 log.txt
  )
done
