// Design system do layout novo — ver nlui.h.
#include "nlui.h"
#include "ajustes.h"
#include "text.h"

static float raio(GfxRect r, float px) {
  float m = r.w < r.h ? r.w : r.h;
  if (m <= 0.0f || r.h <= 0.0f) return 0.0f;
  if (gfx_canto_livre) px = NLUI_RAIO_SOLTO;
  if (px > m * 0.5f) px = m * 0.5f;
  return px / r.h;
}
int nlui_ativo(void) { return ajustes_layout_novo(); }
int nlui_cinza(int solto, int focado, float f) { return f > 0.5f ? focado : solto; }
void nlui_foco(GfxRect r, float a) {
  if (a > 0.002f) gfx_cor(r, raio(r, NLUI_RAIO), 1.0f, 1.0f, 1.0f, a);
}
void nlui_escolhido(GfxRect r, float a) {
  if (a > 0.002f) gfx_cor(r, raio(r, NLUI_RAIO), 0.17f, 0.17f, 0.17f, a);
}
void nlui_caixa(GfxRect r, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_rect((GfxRect){ r.x - 24.0f, r.y - 8.0f, r.w + 48.0f, r.h + 48.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, 0, 0, 0, 0.55f * a);
  gfx_cor(r, raio(r, NLUI_RAIO_CAIXA), 0.094f, 0.094f, 0.094f, a);
}
void nlui_barra(GfxRect r, float pct, float sobreFoco, float a) {
  float t = 0.36f + 0.36f * (sobreFoco < 0.0f ? 0.0f : sobreFoco > 1.0f ? 1.0f : sobreFoco);
  if (pct < 0.0f) pct = 0.0f;
  if (pct > 100.0f) pct = 100.0f;
  gfx_cor(r, 0.5f, t, t, t, a);
  r.w *= pct / 100.0f;
  if (r.w > 1.0f) gfx_cor(r, 0.5f, NLUI_BARRA_R, NLUI_BARRA_G, NLUI_BARRA_B, a);
}
void nlui_linha(GfxRect r, const char *rotulo, const char *icone, float f, float a) {
  float k = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f, x = r.x + 20.0f;
  int c = nlui_cinza(215, NLUI_TINTA, k);
  nlui_foco(r, k * a);
  if (icone && icone[0]) {
    gfx_icone((GfxRect){ x, r.y + (r.h - 24.0f) * 0.5f, 24.0f, 24.0f }, icone,
              (float)c / 255.0f, (float)c / 255.0f, (float)c / 255.0f, a);
    x += 24.0f + 18.0f;
  }
  { TxtLinha t = txt_linha_corta(k > 0.5f ? TXT_G23B : TXT_PG_ROTULO, rotulo, c, c, c, 255,
                                 r.x + r.w - 20.0f - x);
    txt_desenhar_alpha(t, x, r.y + (r.h - t.h) * 0.5f, a); }
}
void nlui_sublinha(float x, float y, float w, float a) {
  if (a > 0.002f) gfx_cor((GfxRect){ x, y, w, 4.0f }, 0.0f, NLUI_BARRA_R, NLUI_BARRA_G, NLUI_BARRA_B, a);
}
void nlui_sombra_esq(float cheio, float fim, float h, float forca, float a) {
  float x = cheio, p = 16.0f;
  int i, n = (int)((fim - cheio) / p);
  if (a <= 0.002f || n < 1) return;
  gfx_cor((GfxRect){ 0, 0, cheio, h }, 0.0f, 0, 0, 0, forca * a);
  for (i = 1; i <= n; i++, x += p) {
    float t = 1.0f - (float)i / (float)(n + 1);
    gfx_cor((GfxRect){ x, 0, p, h }, 0.0f, 0, 0, 0, forca * a * t * t * (3.0f - 2.0f * t));
  }
}
float nlui_selo(float x, float y, float h, const char *txt, float a) {
  TxtLinha t = txt_linha(TXT_V2_KBD18, txt, 200, 200, 200, 255);
  float w = (float)t.w + 18.0f;
  gfx_anel((GfxRect){ x, y, w, h }, 3.0f / h, 1.5f, 0.467f, 0.467f, 0.467f, a);
  txt_desenhar_alpha(t, x + 9.0f, y + (h - (float)t.h) * 0.5f, a);
  return w;
}
