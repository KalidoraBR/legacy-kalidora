#!/bin/bash
# Serie encerrada com episodios pulados sai do Continuar assistindo.
#   bash tests/cw_serie_fim.sh
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-traktcw.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc src/trakt.c src/metaep.c tests/stub_fichameta.c src/js.c src/metaprov.c tests/cw_serie_fim.c \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -o "$dir/teste" -O1 -g -Wall -Wextra -ffunction-sections -fdata-sections $(uname | grep -q Darwin && echo -Wl,-dead_strip || echo -Wl,--gc-sections) $(sdl2-config --cflags 2>/dev/null) -lpthread
"$dir/teste" | grep -E "PASS|pausa velha"
