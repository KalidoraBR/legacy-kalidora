#!/bin/bash
# Episodio antigo revisto x pausa mais adiante no Continuar assistindo.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-cwrevisto.XXXXXX")
trap 'rm -rf "$dir"' EXIT
awk '/^static int continuarLocal\(/{p=1} p{print} p&&/^}/{exit}' src/descoberta.c > "$dir/cw_revisto.inc"
cc -O1 -g -Isrc -I"$dir" $(sdl2-config --cflags 2>/dev/null) tests/cw_revisto.c -o "$dir/teste"
"$dir/teste"
