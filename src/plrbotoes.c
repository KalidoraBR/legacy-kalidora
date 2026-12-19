// BOTOES DO PLAYER (R7, lista 6). Ver plrbotoes.h.
#include "plrbotoes.h"
#include "dados.h"
#include "idioma.h"
#include "gfx.h"
#include "text.h"
#include "plrui.h"
#include "anim.h"
#include "layout.h"
#define NV_ESCALA_TELA   // o editor mede pela tela virtual (escala.h), como o registro
#include "escala.h"
#include "ponteiro.h"
#include <stdio.h>
#include <string.h>

static const char *const CHAVE[PB_N] = {
  "proximo", "reiniciar", "legendas", "audio", "proporcao", "fontes",
  "capitulos", "marcar", "episodios", "neste" };
static const char *const NOME[PB_N] = {
  "Pr\xc3\xb3ximo epis\xc3\xb3""dio", "Assistir do come\xc3\xa7o", "Legendas", "\xc3\x81udio",
  "Propor\xc3\xa7\xc3\xa3o", "Fontes", "Cap\xc3\xadtulos", "Marcar minutagem",
  "Epis\xc3\xb3""dios", "Neste epis\xc3\xb3""dio" };
static const char *const ICONE[PB_N] = {
  "pl_chevron-right", "pl_rotate-ccw", "pl_captions", "pl_audio-lines", "pl_ratio", "pl_layers",
  "pl_bookmark", "pl_timer", "pl_list-video", "pl_users" };

static int ordem[PB_N], oculto[PB_N], lido;

static void padrao(void) {
  for (int i = 0; i < PB_N; i++) { ordem[i] = i; oculto[i] = 0; }
}
static int chaveId(const char *s, size_t n) {
  for (int i = 0; i < PB_N; i++)
    if (strlen(CHAVE[i]) == n && !strncmp(CHAVE[i], s, n)) return i;
  return -1;
}
void plrbotoes_carregar(void) {
  char cam[512], linha[512];
  FILE *f;
  int visto[PB_N] = { 0 }, n = 0, i;
  if (lido) return;
  lido = 1;
  padrao();
  if (!dados_caminho(cam, sizeof cam, "botoes-player.txt") || !(f = fopen(cam, "r"))) return;
  if (fgets(linha, sizeof linha, f)) {
    const char *p = linha;
    while (*p && n < PB_N) {
      const char *q = p;
      int esc = 0, id;
      if (*q == '-') { esc = 1; q++; }
      p = q; while (*p && *p != ',' && *p != '\n' && *p != '\r') p++;
      id = chaveId(q, (size_t)(p - q));
      if (id >= 0 && !visto[id]) { visto[id] = 1; ordem[n++] = id; oculto[id] = esc; }
      if (*p == ',') p++; else break;
    }
    // Botao novo (de uma versao futura) ou linha cortada: entra no fim, visivel.
    for (i = 0; i < PB_N && n < PB_N; i++) if (!visto[i]) { ordem[n++] = i; oculto[i] = 0; }
  }
  fclose(f);
}
static void gravar(void) {
  char cam[512];
  FILE *f;
  if (!dados_caminho(cam, sizeof cam, "botoes-player.txt") || !(f = fopen(cam, "w"))) return;
  for (int i = 0; i < PB_N; i++)
    fprintf(f, "%s%s%s", i ? "," : "", oculto[ordem[i]] ? "-" : "", CHAVE[ordem[i]]);
  fputc('\n', f);
  fclose(f);
}
int plrbotoes_ordem(int pos) { plrbotoes_carregar(); return pos >= 0 && pos < PB_N ? ordem[pos] : -1; }
int plrbotoes_oculto(int pb) { plrbotoes_carregar(); return pb >= 0 && pb < PB_N && oculto[pb]; }
int plrbotoes_padrao(void) {
  plrbotoes_carregar();
  for (int i = 0; i < PB_N; i++) if (ordem[i] != i || oculto[i]) return 0;
  return 1;
}
const char *plrbotoes_nome(int pb) { return pb >= 0 && pb < PB_N ? NOME[pb] : ""; }
const char *plrbotoes_icone(int pb) { return pb >= 0 && pb < PB_N ? ICONE[pb] : ""; }
void plrbotoes_alternar(int pb) {
  plrbotoes_carregar();
  if (pb < 0 || pb >= PB_N) return;
  oculto[pb] = !oculto[pb];
  gravar();
}
void plrbotoes_mover(int pos, int dir) {
  int alvo = pos + dir, t;
  plrbotoes_carregar();
  if (pos < 0 || pos >= PB_N || alvo < 0 || alvo >= PB_N) return;
  t = ordem[pos]; ordem[pos] = ordem[alvo]; ordem[alvo] = t;
  gravar();
}
void plrbotoes_restaurar(void) { plrbotoes_carregar(); padrao(); gravar(); }
const char *plrbotoes_resumo(void) {
  static char s[64];
  int n = 0, mudou = 0;
  plrbotoes_carregar();
  for (int i = 0; i < PB_N; i++) { n += oculto[i]; mudou |= ordem[i] != i; }
  if (!n && !mudou) return i18n("Padr\xc3\xa3o");
  if (n == 1) snprintf(s, sizeof s, "%s", i18n("1 oculto"));
  else if (n > 1) snprintf(s, sizeof s, i18n("%d ocultos"), n);
  else snprintf(s, sizeof s, "%s", i18n("Ordem mudada"));
  return s;
}

// --- O EDITOR -----------------------------------------------------------------
// Uma folha no meio da tela, no material dos modais do app: em cima a PREVIA da
// fileira como vai ficar no player (os botoes visiveis e o ⋯ quando ha
// escondidos); embaixo uma linha por botao, na ordem. OK mostra/esconde,
// Esquerda/Direita mudam a posicao (o foco vai junto), e a ultima linha
// restaura o padrao. Cada mudanca ja grava.
#define PE_W      880.0f
#define PE_LIN_H   58.0f
#define PE_PREV_H  92.0f
static int aberto, foco;
static float anima, focoA[PB_N + 1];
static Uint32 ant;

void plrbotoes_editor_abrir(void) { plrbotoes_carregar(); aberto = 1; foco = 0; }
int  plrbotoes_editor_aberto(void) { return aberto || anima > 0.01f; }

int plrbotoes_editor_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberto) return 0;
  if (e->type == SDL_KEYUP) return 1;
  if (e->type != SDL_KEYDOWN) return e->type == SDL_TEXTINPUT;
  k = e->key.keysym.sym;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || e->key.keysym.scancode == NV_SCANCODE_BACK) {
    aberto = 0; return 1;
  }
  if (k == SDLK_UP) { if (foco > 0) foco--; return 1; }
  if (k == SDLK_DOWN) { if (foco < PB_N) foco++; return 1; }
  if (foco < PB_N && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
    int d = k == SDLK_LEFT ? -1 : 1;
    if (foco + d >= 0 && foco + d < PB_N) { plrbotoes_mover(foco, d); foco += d; }
    return 1;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (foco < PB_N) plrbotoes_alternar(ordem[foco]);
    else { plrbotoes_restaurar(); foco = 0; }
    return 1;
  }
  return 1;   // modal: nada vaza para os Ajustes embaixo
}

static void prevBotao(float x, float y, const char *icone, float a) {
  GfxRect c = { x, y, 52.0f, 52.0f };
  plrui_disco_osd(c, a);
  gfx_icone((GfxRect){ x + 14.0f, y + 14.0f, 24.0f, 24.0f }, icone, 0.95f, 0.95f, 0.94f, a);
}

static void desenharCorpo(void);
void plrbotoes_editor_desenhar(void) {
  Uint32 agora = SDL_GetTicks();
  float dt = ant ? (agora - ant) / 1000.0f : 0.016f;
  ant = agora;
  if (dt > 0.1f) dt = 0.1f;
  anima = anim_mola(anima, aberto ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
  for (int i = 0; i <= PB_N; i++)
    focoA[i] = anim_mola(focoA[i], i == foco ? 1.0f : 0.0f, dt, i == foco ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  if (anima < 0.01f) return;
  ESCALA_INI();
  desenharCorpo();
  ESCALA_FIM();
}
static void desenharCorpo(void) {
  float a = anima, h = 30.0f + 40.0f + 18.0f + PE_PREV_H + 18.0f + PE_LIN_H * (PB_N + 1) + 24.0f + 40.0f;
  GfxRect r = { (NV_TELA_W - PE_W) * 0.5f, (NV_TELA_H - h) * 0.5f + (1.0f - a) * 24.0f, PE_W, h };
  float x = r.x + 36.0f, w = r.w - 72.0f, y = r.y + 30.0f;
  int i, nOc = 0;
  gfx_sem_recorte();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);   // anteparo
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 0, 0, 0.55f * a);
  plrui_material(r, 36.0f, 1, a);
  { TxtLinha t = txt_linha(TXT_ILHA_SECAO, i18n("Bot\xc3\xb5""es do player"), 243, 242, 239, 255);
    txt_desenhar_alpha(t, x, y, a); }
  y += 40.0f + 18.0f;
  // PREVIA: a fileira como fica no player (Play sempre na frente).
  gfx_cor((GfxRect){ x, y, w, PE_PREV_H }, 22.0f / PE_PREV_H, 1, 1, 1, 0.04f * a);
  { float bx = x + 20.0f, by = y + (PE_PREV_H - 52.0f) * 0.5f;
    GfxRect p = { bx, by, 52.0f, 52.0f };
    plrui_pilula_foco(p, a);
    { int ti = plrui_tinta(); float kt = ti / 255.0f;
      gfx_icone((GfxRect){ bx + 14.0f, by + 14.0f, 24.0f, 24.0f }, "pl_play-f", kt, kt, kt, a); }
    bx += 52.0f + 12.0f;
    for (i = 0; i < PB_N; i++) {
      int pb = ordem[i];
      if (oculto[pb]) { nOc++; continue; }
      if (bx + 52.0f > x + w - 20.0f) break;
      prevBotao(bx, by, ICONE[pb], a);
      bx += 52.0f + 12.0f;
    }
    if (nOc && bx + 52.0f <= x + w - 20.0f) prevBotao(bx, by, "aj_ellipsis", a);
  }
  y += PE_PREV_H + 18.0f;
  // As linhas, na ordem da fileira.
  for (i = 0; i <= PB_N; i++) {
    GfxRect l = { x, y + 3.0f, w, PE_LIN_H - 6.0f };
    float f = focoA[i];
    int tinta = f > 0.5f ? plrui_tinta() : 243;
    float kt = tinta / 255.0f;
    if (f > 0.01f) plrui_pilula_foco(l, f * a);   // o foco das listas do player: pilula cheia
    if (i < PB_N) {
      int pb = ordem[i], esc = oculto[pb];
      char num[8];
      snprintf(num, sizeof num, "%d", i + 1);
      { TxtLinha ln = txt_linha(TXT_ILHA_APOIO, num, tinta, tinta, tinta, 120);
        txt_desenhar_alpha(ln, l.x + 18.0f, l.y + (l.h - ln.h) * 0.5f, a); }
      gfx_icone((GfxRect){ l.x + 54.0f, l.y + (l.h - 24.0f) * 0.5f, 24.0f, 24.0f }, ICONE[pb],
                kt, kt, kt, a * (esc ? 0.45f : 1.0f));
      { char nome[96];
        if (f > 0.5f) snprintf(nome, sizeof nome, "\xe2\x80\xb9  %s  \xe2\x80\xba", i18n(NOME[pb]));   // ‹ nome ›: muda de lugar
        else snprintf(nome, sizeof nome, "%s", i18n(NOME[pb]));
        TxtLinha tn = txt_linha(TXT_ILHA_TEXTO, nome, tinta, tinta, tinta, esc ? 130 : 255);
        txt_desenhar_alpha(tn, l.x + 94.0f, l.y + (l.h - tn.h) * 0.5f, a); }
      { const char *st = esc ? i18n("Em Mais op\xc3\xa7\xc3\xb5""es") : i18n("Na barra");
        TxtLinha ts = txt_linha(TXT_ILHA_APOIO, st, tinta, tinta, tinta, esc ? 150 : 200);
        float ix = l.x + l.w - 18.0f - ts.w;
        txt_desenhar_alpha(ts, ix, l.y + (l.h - ts.h) * 0.5f, a);
        gfx_icone((GfxRect){ ix - 32.0f, l.y + (l.h - 22.0f) * 0.5f, 22.0f, 22.0f }, esc ? "pl_eye-off" : "pl_eye",
                  kt, kt, kt, a * (esc ? 0.6f : 0.85f)); }
    } else {
      gfx_icone((GfxRect){ l.x + 54.0f, l.y + (l.h - 24.0f) * 0.5f, 24.0f, 24.0f }, "pl_rotate-ccw", kt, kt, kt, a);
      { TxtLinha tn = txt_linha(TXT_ILHA_TEXTO, i18n("Restaurar o padr\xc3\xa3o"), tinta, tinta, tinta, 255);
        txt_desenhar_alpha(tn, l.x + 94.0f, l.y + (l.h - tn.h) * 0.5f, a); }
    }
    y += PE_LIN_H;
  }
  y += 24.0f;
  if (foco < PB_N) {
    const char *k[3] = { "OK", "\xe2\x86\x90 \xe2\x86\x92", "Voltar" };
    const char *t[3] = { oculto[ordem[foco]] ? "Mostrar" : "Esconder", "Mudar a posi\xc3\xa7\xc3\xa3o", "Fechar" };
    plrui_dicas(k, t, 3, x + w, y + 14.0f, 1, a);
  } else {
    const char *k[2] = { "OK", "Voltar" }, *t[2] = { "Restaurar", "Fechar" };
    plrui_dicas(k, t, 2, x + w, y + 14.0f, 1, a);
  }
}

#ifdef NV_SHOT_HOOKS
void plrbotoes_shot(int focoEm) { plrbotoes_carregar(); aberto = 1; foco = focoEm; anima = 1.0f;
  for (int i = 0; i <= PB_N; i++) focoA[i] = i == foco; }
#endif
