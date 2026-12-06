// Tamanho do logo por titulo e por tela. Ver logotam.h.
#include "logotam.h"
#include "arteescolha.h"
#include "ajustes.h"
#include "dados.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LT_MAX 200
#define LT_ARQ "logo-tamanho.txt"
typedef struct { char id[40]; short pct[LOGO_TELAS]; } LtLinha;
static LtLinha tab[LT_MAX];
static int nTab, carregado;

static int valido(int p) { return p >= LOGOTAM_MIN && p <= LOGOTAM_MAX; }

static void carregar(void) {
  char *b, *linha, *prox;
  if (carregado) return;
  carregado = 1;
  nTab = 0;
  b = dados_ler(LT_ARQ);
  if (!b) return;
  for (linha = b; linha && *linha && nTab < LT_MAX; linha = prox) {
    char *fim = strchr(linha, '\n'), *c;
    int t, v[LOGO_TELAS] = { 0, 0, 0 };
    prox = fim ? fim + 1 : NULL;
    if (fim) *fim = 0;
    if (!linha[0] || linha[0] == '#') continue;
    c = strchr(linha, '\t');
    if (!c) continue;
    *c++ = 0;
    for (t = 0; t < LOGO_TELAS && c; t++) {
      v[t] = atoi(c);
      c = strchr(c, '\t');
      if (c) c++;
    }
    snprintf(tab[nTab].id, sizeof tab[nTab].id, "%s", linha);
    for (t = 0; t < LOGO_TELAS; t++) tab[nTab].pct[t] = (short)(valido(v[t]) ? v[t] : 0);
    nTab++;
  }
  free(b);
}

static void gravar(void) {
  char *buf = malloc((size_t)LT_MAX * 64 + 64);
  size_t u = 0;
  int i;
  if (!buf) return;
  u += (size_t)sprintf(buf, "# tamanho do logo por titulo: id home titulo player (%%; 0 = geral)\n");
  for (i = 0; i < nTab; i++)
    u += (size_t)sprintf(buf + u, "%s\t%d\t%d\t%d\n", tab[i].id, tab[i].pct[0], tab[i].pct[1], tab[i].pct[2]);
  dados_gravar(LT_ARQ, buf);
  free(buf);
}

static int achar(const char *id, char *ch, size_t n) {
  int i;
  arteesc_chave(id, ch, n);
  if (!ch[0]) return -1;
  carregar();
  for (i = 0; i < nTab; i++) if (!strcmp(tab[i].id, ch)) return i;
  return -1;
}

int logotam_obter(const char *id, int tela) {
  char ch[40];
  int i;
  if (!id || tela < 0 || tela >= LOGO_TELAS) return 0;
  i = achar(id, ch, sizeof ch);
  return i < 0 ? 0 : tab[i].pct[tela];
}

int logotam_definir(const char *id, int tela, int pct) {
  char ch[40];
  int i, t, vazio;
  if (!id || tela < 0 || tela >= LOGO_TELAS) return 0;
  if (!valido(pct)) pct = 0;
  i = achar(id, ch, sizeof ch);
  if (!ch[0]) return 0;
  if (i < 0) {
    if (!pct) return 0;
    if (nTab >= LT_MAX) { memmove(tab, tab + 1, sizeof tab[0] * (LT_MAX - 1)); nTab--; }
    i = nTab++;
    memset(&tab[i], 0, sizeof tab[i]);
    snprintf(tab[i].id, sizeof tab[i].id, "%s", ch);
  }
  if (tab[i].pct[tela] == pct) return 0;
  tab[i].pct[tela] = (short)pct;
  for (vazio = 1, t = 0; t < LOGO_TELAS; t++) if (tab[i].pct[t]) vazio = 0;
  if (vazio) { memmove(tab + i, tab + i + 1, sizeof tab[0] * (size_t)(nTab - i - 1)); nTab--; }
  printf("[logo] tamanho de %s na tela %d: %s%d%%\n", ch, tela, pct ? "" : "geral ", pct ? pct : 0);
  fflush(stdout);
  gravar();
  return 1;
}

float logotam_fator(const char *id, int tela) {
  int p = logotam_obter(id, tela);
  return p ? (float)p / 100.0f : ajustes_logo_escala_tela(tela);
}
