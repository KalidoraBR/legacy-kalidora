#!/usr/bin/env python3
"""KALIDORA (B5): garante que toda opcao de Ajustes entre na busca.

A busca dos Ajustes (ajustes_buscar, em src/ajustes_ux_dados.inc) indexa
sozinha toda opcao que esta na TELA (src/ajustes_ux_tela.inc): nome, secao,
grupo, ajuda e valores. Entao a regra para uma opcao nova aparecer na busca e:

  1. colocar OPC(AJ_NOVA) na TELA;
  2. dar palavras-chave em uxSinonimos() (src/ajustes_ux_dados.inc).

Este script confere as duas coisas e falha (saida 1) quando alguma opcao
nova ficou de fora. As opcoes antigas que de proposito nao moram na TELA
(ficam em folhas proprias) estao na lista FORA_DA_TELA abaixo.

Uso: python3 tools/checa_busca_ajustes.py
"""
import os
import re
import sys

RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src")

# Opcoes do Nuvio original que vivem em folhas proprias, fora da TELA.
FORA_DA_TELA = {
    "AJ_DESCOBRIR", "AJ_PROF_BORDA", "AJ_PROF_COBERTURA", "AJ_PROF_POSTERS",
    "AJ_PROF_CW", "AJ_PROF_EPS", "AJ_PROF_ELENCO", "AJ_PROF_TRAILERS",
    "AJ_MDB_TRAKT", "AJ_MDB_IMDB", "AJ_MDB_TMDB", "AJ_MDB_LETTER",
    "AJ_MDB_TOMATES", "AJ_MDB_AUDIENCIA", "AJ_MDB_META", "AJ_MDB_MAL",
    "AJ_DET_TRAILER_SOM", "AJ_RELOGIO_POS", "AJ_AVANCADAS",
    "AJ_FALHA_RD_LIMITE", "AJ_FALHA_TB_LIMITE", "AJ_FALHA_PM_LIMITE",
    "AJ_FALHA_AD_LIMITE", "AJ_BAIXAR_REGISTRO", "AJ_FILTROS_FONTES",
    "AJ_FILTRO_TAM_MAX", "AJ_FILTRO_GRUPOS",
}
# Daqui para frente (opcoes do fork), sinonimo tambem e obrigatorio.
PRIMEIRA_DO_FORK = "AJ_SIN_DETALHE_TAM"


def ler(nome):
    with open(os.path.join(RAIZ, nome), encoding="utf-8") as f:
        return f.read()


def main():
    ajustes = ler("ajustes.c")
    m = re.search(r"typedef enum \{(.*?)\} OpcaoId;", ajustes, re.S)
    corpo = re.sub(r"//.*", "", m.group(1))
    corpo = re.sub(r"/\*.*?\*/", "", corpo, flags=re.S)
    corpo = re.sub(r"#\w+.*", "", corpo)
    ops = [x.strip().split("=")[0].strip() for x in corpo.split(",")]
    ops = [o for o in ops if o.startswith("AJ_") and o != "AJ_N"]

    tela = set(re.findall(r"\b(AJ_[A-Z0-9_]+)\b", ler("ajustes_ux_tela.inc")))
    dados = ler("ajustes_ux_dados.inc")
    ini = dados.index("static const char *uxSinonimos(int op)")
    sinon = dados[ini:dados.index("\n}\n", ini)]
    com_sinonimo = set()
    for bloco in re.findall(r"((?:case AJ_[A-Z0-9_]+:\s*)+)return \"[^\"]+\"", sinon):
        com_sinonimo.update(re.findall(r"AJ_[A-Z0-9_]+", bloco))

    erros = []
    for o in ops:
        if o not in tela and o not in FORA_DA_TELA:
            erros.append(f"{o}: nao esta na TELA (ajustes_ux_tela.inc), a busca nao acha")
    fork = ops[ops.index(PRIMEIRA_DO_FORK):] if PRIMEIRA_DO_FORK in ops else []
    for o in fork:
        if o not in com_sinonimo:
            erros.append(f"{o}: sem palavras-chave em uxSinonimos (ajustes_ux_dados.inc)")
    if erros:
        print("[busca dos ajustes] faltando:")
        for e in erros:
            print("  - " + e)
        return 1
    print(f"[busca dos ajustes] ok: {len(ops)} opcoes conferidas")
    return 0


if __name__ == "__main__":
    sys.exit(main())
