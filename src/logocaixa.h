// KALIDORA (06/12): CAIXA DO LOGO POR AREA. Com altura fixa e largura
// limitada, logo largo ("THE X-FILES" em uma linha) saia baixinho e logo alto
// ou quadrado enchia a caixa: uns muito pequenos, outros enormes (dono, 06/12).
// Aqui todos ganham a MESMA AREA (60% da caixa), limitada pela altura e por
// 1,3x a largura. O tamanho vem do titulo (Trocar arte > Tamanho do logo) ou,
// sem escolha, do ajuste geral da tela (logotam.h).
#ifndef NV_LOGOCAIXA_H
#define NV_LOGOCAIXA_H
#include <math.h>
#include "logotam.h"
#include "catalogo.h"
#include <stdio.h>
#include <string.h>
static inline void logo_caixa_s(float ap, float maxW, float maxH, float s, float *w, float *h) {
  float a, lw, lh;
  if (ap <= 0.01f) ap = 2.5f;
  maxW *= s; maxH *= s;
  a = maxW * maxH * 0.6f;
  lw = sqrtf(a * ap); lh = lw / ap;
  if (lh > maxH) { lh = maxH; lw = lh * ap; }
  if (lw > maxW * 1.3f) { lw = maxW * 1.3f; lh = lw / ap; }
  *w = lw; *h = lh;
}
// KALIDORA (13/12, dono: "o tamanho do logo nao segue no primeiro play"): a
// tela Trocar arte grava o tamanho pelo IMDb ou, sem ele, por "tmdb:m123"
// (artehero_id_escolha), mas quem DESENHA so procurava pelo IMDb. Titulo que
// chega sem IMDb (ou que so o ganha depois do enriquecimento) caia no tamanho
// geral. Aqui procura pelas duas chaves, IMDb primeiro.
static inline float logo_fator_item(const CatItem *c, int tela) {
  int p = 0;
  if (!c) return logotam_fator(NULL, tela);
  if (c->imdb[0]) p = logotam_obter(c->imdb, tela);
  if (!p && c->tmdb > 0) {
    char k[40];
    snprintf(k, sizeof k, "tmdb:%c%ld", !strcmp(c->tipo, "series") ? 't' : 'm', (long)c->tmdb);
    p = logotam_obter(k, tela);
  }
  return p ? (float)p / 100.0f : logotam_fator(NULL, tela);
}
static inline void logo_caixa_item(const CatItem *c, int tela, float ap, float maxW, float maxH, float *w, float *h) {
  logo_caixa_s(ap, maxW, maxH, logo_fator_item(c, tela), w, h);
}
static inline void logo_caixa(const char *id, int tela, float ap, float maxW, float maxH, float *w, float *h) {
  logo_caixa_s(ap, maxW, maxH, logotam_fator(id, tela), w, h);
}
#endif
