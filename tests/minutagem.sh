#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Marcar minutagem no player (KALIDORA, 19/12): as marcas por episodio e o
# endereco que vai ao App da Web do Banco de Minutagens. Sem SDL e sem rede:
# -DMINUTAGEM_TESTE tira o fio de rede e o arquivo de dados.
#   bash tests/minutagem.sh
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc ${flags[@]+"${flags[@]}"} -DMINUTAGEM_TESTE src/minutagem.c tests/minutagem.c \
  -Isrc -o ${TMPDIR:-/tmp}/nuvio-minutagem-tests -O1 -g -lm -lpthread \
  -Wall -Wno-deprecated-declarations
${TMPDIR:-/tmp}/nuvio-minutagem-tests
