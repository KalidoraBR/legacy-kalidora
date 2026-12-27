// Rever um episodio antigo nao esconde a pausa de quem esta mais adiante, e a
// pausa velha de quem ja passou dela sai (continuarLocal, src/descoberta.c).
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/catalogo.h"
#include "../src/progresso.h"
#include "../src/cwfrente.h"
static ProgRegistro disco[8]; static int nDisco, trakt;
static ProgRegistro contRegs[PROG_MAX];
static int ler(ProgRegistro *v, int max) { (void)max; memcpy(v, disco, sizeof *v * (size_t)nDisco); return nDisco; }
#define prog_ler ler
#define prog_inicio_continuar(r, m) ((r)->posSeg / (r)->durSeg * 100.0 >= (m))
#define ajustes_cw_minimo() 1
#define ajustes_cw_concluido() 90
#define trakt_ativo() trakt
#define cat_copiar_por_id(id, tipo, d) ((void)0)
static int trakt_serie_no_fim(const char *id, int t, int e) { (void)id; (void)t; (void)e; return 0; }
static const char *i18n(const char *s) { return s; }
static int descEnfeitar(CatItem *v, int n) { (void)v; return n; }
#include <stdlib.h>
#include "cw_revisto.inc"
static void grava(int k, int t, int e, double pct, long long quando) {
  memset(&disco[k], 0, sizeof disco[k]);
  snprintf(disco[k].contentId, sizeof disco[k].contentId, "tt606");
  disco[k].temporada = t; disco[k].episodio = e; disco[k].durSeg = 3000;
  disco[k].posSeg = 30 * pct; disco[k].lastWatchedMs = quando;
  if (k >= nDisco) nDisco = k + 1;
}
int main(void) {
  static CatItem v[4]; int n;
  for (trakt = 0; trakt < 2; trakt++) {
    nDisco = 0;                       // do mais novo para o mais velho, como prog_ler
    grava(0, 10, 21, 98, 2000); grava(1, 10, 23, 40, 1000);
    n = continuarLocal(v, 4);
    assert(n == 1 && v[0].temporada == 10 && v[0].episodio == 23);
    nDisco = 0;                       // temporada anterior revista
    grava(0, 9, 24, 98, 2000); grava(1, 10, 2, 40, 1000);
    n = continuarLocal(v, 4);
    assert(n == 1 && v[0].episodio == 2);
  }
  trakt = 1; nDisco = 0;              // Arquivo X: passou da pausa, sai
  grava(0, 11, 10, 99, 2000); grava(1, 11, 8, 40, 1000);
  assert(continuarLocal(v, 4) == 0);
  puts("cw_revisto: PASS");
  return 0;
}
