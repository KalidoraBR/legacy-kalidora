// KALIDORA (06/12): CAIXA DO LOGO POR AREA. Com altura fixa e largura
// limitada, logo largo ("THE X-FILES" em uma linha) saia baixinho e logo alto
// ou quadrado enchia a caixa: uns muito pequenos, outros enormes (dono, 06/12).
// Aqui todos ganham a MESMA AREA (60% da caixa), limitada pela altura e por
// 1,3x a largura; o ajuste "Tamanho dos logos" multiplica tudo.
#ifndef NV_LOGOCAIXA_H
#define NV_LOGOCAIXA_H
#include <math.h>
#include "ajustes.h"
static inline void logo_caixa(float ap, float maxW, float maxH, float *w, float *h) {
  float s = ajustes_logo_escala(), a, lw, lh;
  if (ap <= 0.01f) ap = 2.5f;
  maxW *= s; maxH *= s;
  a = maxW * maxH * 0.6f;
  lw = sqrtf(a * ap); lh = lw / ap;
  if (lh > maxH) { lh = maxH; lw = lh * ap; }
  if (lw > maxW * 1.3f) { lw = maxW * 1.3f; lh = lw / ap; }
  *w = lw; *h = lh;
}
#endif
