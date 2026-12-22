#!/bin/bash
# As marcas guardadas em disco e a fila de envio (KALIDORA, 22/12).
#   bash tests/minutagem_guarda.sh
set -eu
cd "$(dirname "$0")/.."
B="${TMPDIR:-/tmp}/nuvio-minutagem-guarda"
cc -fsanitize=address,undefined src/minutagem.c tests/minutagem_guarda.c -Isrc -o "$B" -O1 -g -lm -lpthread -Wall
GUARDA="$B.txt" "$B" >"$B.log" && tail -1 "$B.log"
"$B" 2 <"$B.txt" >"$B.log" && tail -1 "$B.log"
