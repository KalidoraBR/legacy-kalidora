#!/bin/bash
# Nuvio Legacy no PC, "ao vivo": abre o app e, a cada arquivo salvo em src/
# (.c, .h, .inc) ou troca de chaves (build/pc/chaves.mk), recompila so o que
# mudou e reabre a janela sozinho. Feche com Ctrl+C.
cd "$(dirname "$0")/.."
export NUVIO_DADOS="$HOME/.nuvio-pc"; mkdir -p "$NUVIO_DADOS" build/pc
touch build/pc/chaves.mk
pid=""
abrir() {
  [ -n "$pid" ] && kill "$pid" 2>/dev/null && wait "$pid" 2>/dev/null
  echo ">> compilando..."
  if make -s -f tools/pc.mk -j"$(nproc)" 2>&1 | grep -E 'error|undefined reference'; then
    echo "!! erro de compilacao acima; a janela antiga foi fechada. Corrija e salve de novo."
    pid=""; return
  fi
  echo ">> abrindo o app ($(date +%H:%M:%S))"
  ./build/pc/nuvio "$PWD/deploy/app/art" > /tmp/nuvio-pc.log 2>&1 &
  pid=$!
}
trap '[ -n "$pid" ] && kill $pid 2>/dev/null; exit 0' INT TERM
abrir
while inotifywait -q -r -e close_write,moved_to --include '(\.(c|h|inc)|chaves\.mk)$' src build/pc >/dev/null; do
  sleep 0.5; abrir
done
