#!/bin/bash
# Canal ao vivo que cai com erro reabre a mesma fonte (vigia real de app.c).
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-canalerro.XXXXXX")
trap 'rm -rf "$dir"' EXIT
{ echo 'static void vigia(void) {'
  awk '/^  if \(canalFonteIdx >= 0 && \(player_aberto/{p=1} p{print} p&&/fora de canal \/ fonte em troca/{exit}' src/app.c
  echo '  }'; echo '}'; } > "$dir/vigia.inc"
cc -O1 -g -w -DNV_LINUX_DESKTOP -Isrc -I"$dir" -ffunction-sections -fdata-sections $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf) \
  tests/canal_erro_reabre.c -no-pie -Wl,--gc-sections -Wl,--unresolved-symbols=ignore-all -lm -lpthread -o "$dir/teste"
"$dir/teste"
