// Tutorial de configuracao. Ver tutorial.h.
#include "tutorial.h"
#include "addons.h"
#include "ajustes.h"
#include "anim.h"
#include "dados.h"
#include "gfx.h"
#include "idioma.h"
#include "iptvfontes.h"
#include "jellyfin.h"
#include "layout.h"
#include "legia.h"
#include "minutagem.h"
#include "nlui.h"
#include "nuviosync.h"
#include "plugins.h"
#include "ponteiro.h"
#include "sessao.h"
#include "simklauth.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include "text.h"
#include "traktauth.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TUT_ARQ "tutorial.txt"
#define T_X      120.0f
#define T_LISTA_X 760.0f
#define T_LISTA_W 1040.0f
#define T_LISTA_Y  76.0f
#define T_LIN_H    96.0f
#define T_PASSO   104.0f
#define T_ESQ_W   540.0f

typedef struct { const char *nome, *apoio; int opcional; } Item;
static const Item ITEM[TUT_N] = {
  { "Conta e perfil",           "Traz a biblioteca, o histórico e os add-ons", 0 },
  { "Add-ons e plugins",        "De onde vêm os filmes e as séries", 0 },
  { "Trakt ou Simkl",           "Marca o que você viu e monta a agenda", 0 },
  { "Planilha de minutagem",    "Cole o link para pular abertura e créditos", 0 },
  { "TV ao vivo",               "Lista M3U, Xtream ou Stalker", 0 },
  { "Aparência",                "Tema, tamanho do destaque e layout", 0 },
  { "Chave da tradução por IA", "Traduz legendas que não têm português", 1 },
  { "Nuvio oficial",            "Mantém add-ons e plugins iguais aos de lá", 1 },
  { "Jellyfin",                 "Seus arquivos, se você tem um servidor em casa", 1 },
};

static char fundo[600];
static int aberto, pagina, foco, focoBv, volta, pedido = -1, lido, novo, meio, adiado, viuAparencia;
static int ultimo;                 // item de onde a pessoa saiu: o foco volta nele
static float entrada, anF[TUT_N + 1];
static int pronto[TUT_N];
static Uint32 leituraEm;

static void ler(void) {
  char *s;
  if (lido) return;
  lido = 1;
  s = dados_ler(TUT_ARQ);
  if (s) { novo = s[0] == 'n'; meio = s[0] == 'p'; viuAparencia = strchr(s, 'a') != NULL; }
  free(s);
}
static void gravar(void) {
  char t[8];
  snprintf(t, sizeof t, "%c%s\n", novo ? 'n' : meio ? 'p' : 'f', viuAparencia ? "a" : "");
  dados_gravar(TUT_ARQ, t);
}
static int existe(const char *arq) { char *s = dados_ler(arq); int r = s != NULL; free(s); return r; }

void tutorial_dir(const char *dirArte) {
  snprintf(fundo, sizeof fundo, "%s/marcas/fundo-marca.jpg", dirArte && dirArte[0] ? dirArte : ".");
}

void tutorial_instalacao(void) {
  // INSTALACAO NOVA = nem o tutorial, nem os ajustes, nem os perfis deixaram
  // arquivo. Decide uma vez e grava: do login em diante esses arquivos existem.
  // Quem so atualizou o app ja os tem e nao recebe tela nenhuma.
  if (existe(TUT_ARQ)) return;
  lido = 1;
  novo = !existe("ajustes.txt") && !existe("perfis.txt");
  printf("[tutorial] %s\n", novo ? "instalacao nova" : "app ja em uso: so pelos Ajustes"); fflush(stdout);
  gravar();
}

static int temAddonDeVerdade(void) {
  // O Cinemeta vem de fabrica e so tem ficha: sozinho ele nao toca nada.
  int i, n = addons_n();
  for (i = 0; i < n; i++) {
    const char *b = addons_base(i);
    if (b && b[0] && !strstr(b, "cinemeta")) return 1;
  }
  return plugins_n_repos() > 0;
}

int tutorial_pronto(int i) {
  switch (i) {
    case TUT_CONTA:     return sessao_logada();
    case TUT_ADDONS:    return temAddonDeVerdade();
    case TUT_TRAKT:     return traktauth_estado() == TRA_LIGADO || simklauth_estado() == SMK_LIGADO;
    case TUT_PLANILHA:  return minutagem_url()[0] != 0;
    case TUT_TV:        return iptv_contas(NULL, 0) > 0;
    case TUT_APARENCIA: ler(); return viuAparencia;
    case TUT_IA:        return legia_tem_chave(LEGIA_GEMINI) || legia_tem_chave(LEGIA_GROQ);
    case TUT_NUVIO:     return nuviosync_ativo();
    case TUT_JELLYFIN:  return jellyfin_conectado();
    default:            return 0;
  }
}
static void reler(void) { int i; for (i = 0; i < TUT_N; i++) pronto[i] = tutorial_pronto(i) ? 1 : 0; }
static int contar(int *total) {
  int i, n = 0, t = 0;
  for (i = 0; i < TUT_N; i++) if (!ITEM[i].opcional) { t++; n += pronto[i]; }
  if (total) *total = t;
  return n;
}
// Primeiro que falta (os obrigatorios antes): e onde o foco nasce.
static int primeiroQueFalta(void) {
  int i;
  for (i = 0; i < TUT_N; i++) if (!pronto[i] && !ITEM[i].opcional) return i;
  return 0;
}

static void abrirEm(int pg, int f) {
  legia_carregar();   // as chaves da IA so eram lidas na primeira vez que o player precisava
  reler();
  aberto = 1; pagina = pg; focoBv = 0; volta = 0; pedido = -1;
  foco = f >= 0 ? f : primeiroQueFalta();
  memset(anF, 0, sizeof anF);
  leituraEm = SDL_GetTicks();
}
static void fechar(int acabou) {
  aberto = 0;
  if (acabou) { ler(); meio = 0; gravar(); }
}

void tutorial_abrir(void)       { ler(); abrirEm(1, -1); }

int tutorial_na_home(void) {
  if (aberto) return 0;
  ler();
  if (volta) { abrirEm(1, ultimo); return 1; }
  if (novo)  { novo = 0; meio = 1; gravar(); abrirEm(0, -1); return 1; }
  if (meio && !adiado) { abrirEm(1, -1); return 1; }
  return 0;
}
void tutorial_desistir_volta(void) { if (volta) { volta = 0; adiado = 1; } }
int tutorial_aberto(void) { return aberto; }
int tutorial_pediu(void) { int p = pedido; pedido = -1; return p; }
int tutorial_foco(void) { return foco; }

static void escolher(int i) {
  if (i < 0) { fechar(1); return; }
  if (i == TUT_APARENCIA) { ler(); viuAparencia = 1; gravar(); }
  ultimo = i; pedido = i; volta = 1; aberto = 0;
}

void tutorial_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok;
  if (!aberto || !e || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e->key.repeat;
  if (pagina == 0) {
    if (k == SDLK_LEFT) focoBv = 0;
    else if (k == SDLK_RIGHT) focoBv = 1;
    else if (ok) { if (focoBv) fechar(1); else { pagina = 1; entrada = ajustes_animacoes_reduzidas() ? 1.0f : 0.0f; } }
    else if (nv_tecla_voltar(e)) fechar(1);
    return;
  }
  if (nv_tecla_voltar(e)) { fechar(1); return; }
  if (foco < 0) {
    if (k == SDLK_RIGHT || k == SDLK_DOWN || k == SDLK_UP) foco = ultimo;
    else if (ok) escolher(-1);
    return;
  }
  if (k == SDLK_UP) { if (foco > 0) foco--; }
  else if (k == SDLK_DOWN) { if (foco < TUT_N - 1) foco++; }
  else if (k == SDLK_LEFT) { ultimo = foco; foco = -1; }
  else if (ok) escolher(foco);
}

void tutorial_atualizar(float dt, Uint32 agora) {
  int i, seco = ajustes_animacoes_reduzidas();
  if (!aberto) { entrada = 0.0f; return; }
  entrada = seco ? 1.0f : anim_rampa(entrada, 1.0f, dt, 260.0f);
  for (i = 0; i <= TUT_N; i++) {
    float alvo = (pagina == 0 ? i == focoBv : i == (foco < 0 ? TUT_N : foco)) ? 1.0f : 0.0f;
    anF[i] = seco ? alvo : anim_mola(anF[i], alvo, dt, alvo > anF[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  }
  // A conta sincroniza enquanto a lista esta na tela: os selos acompanham.
  if (agora - leituraEm > 1000u) { leituraEm = agora; reler(); }
}

static void ptBv(int i, int b) { (void)b; if (aberto && pagina == 0) focoBv = i; }
static void ptItem(int i, int b) { (void)b; if (aberto && pagina == 1) foco = i; }

static float botao(float x, float y, const char *txt, float f, float a, int id, void (*fn)(int, int)) {
  TxtLinha l = txt_linha(TXT_V2_ROT, i18n(txt), f > 0.5f ? 18 : 240, f > 0.5f ? 18 : 240, f > 0.5f ? 18 : 240, 255);
  GfxRect r = { x, y, (float)l.w + 80.0f, 76.0f };
  if (entrada > 0.99f) ponteiro_alvo(r.x, r.y, r.w, r.h, fn, NULL, id, 0);
  gfx_cor(r, NLUI_RAIO / r.h, 0.20f, 0.20f, 0.21f, a);
  nlui_foco(r, f * a);
  txt_desenhar_alpha(l, r.x + 40.0f, r.y + (r.h - (float)l.h) * 0.5f, a);
  return r.w;
}

static void linha(int i, float x, float y, float a) {
  GfxRect r = { x, y, T_LISTA_W, T_LIN_H };
  float f = anF[i];
  int escuro = f > 0.5f, c1 = escuro ? NLUI_TINTA : NLUI_TXT, c2 = escuro ? NLUI_TINTA2 : NLUI_TXT2;
  const char *est = pronto[i] ? "Pronto" : i == TUT_APARENCIA ? "Conferir" : ITEM[i].opcional ? "Opcional" : "Falta";
  if (entrada > 0.99f) ponteiro_alvo(r.x, r.y, r.w, r.h, ptItem, NULL, i, 0);
  gfx_cor(r, NLUI_RAIO / r.h, 0.098f, 0.098f, 0.106f, 0.94f * a);
  nlui_foco(r, f * a);
  { GfxRect o = { x + 30.0f, y + 31.0f, 34.0f, 34.0f };
    if (pronto[i]) {
      gfx_cor(o, 0.5f, 0.22f, 0.66f, 0.40f, a);
      gfx_icone((GfxRect){ o.x + 7.0f, o.y + 7.0f, 20.0f, 20.0f }, "aj_check", 1, 1, 1, a);
    } else {
      float t = escuro ? 0.20f : 0.46f;
      gfx_rect(o, 0, GFX_ANEL, 0, 3.0f / o.w, 0, 0.5f, t, t, t, a);
    } }
  { TxtLinha n = txt_linha(TXT_V2_ROT, i18n(ITEM[i].nome), c1, c1, c1, 255);
    TxtLinha s = txt_linha_corta(TXT_V2_24, i18n(ITEM[i].apoio), c2, c2, c2, 255, T_LISTA_W - 330.0f);
    float h = (float)(n.h + s.h) + 2.0f, ty = y + (T_LIN_H - h) * 0.5f;
    txt_desenhar_alpha(n, x + 96.0f, ty, a);
    txt_desenhar_alpha(s, x + 96.0f, ty + (float)n.h + 2.0f, a); }
  { int vr = pronto[i] ? (escuro ? 22 : 110) : c2, vg = pronto[i] ? (escuro ? 112 : 214) : c2, vb = pronto[i] ? (escuro ? 58 : 146) : c2;
    TxtLinha e = txt_linha(TXT_V2_CHIP, i18n(est), vr, vg, vb, 255);
    txt_desenhar_alpha(e, x + T_LISTA_W - 30.0f - (float)e.w, y + (T_LIN_H - (float)e.h) * 0.5f, a); }
}

void tutorial_desenhar(Uint32 agora) {
  float a, dx;
  GLuint t;
  int i;
  (void)agora;
  if (!aberto) return;
  a = anim_suave(entrada);
  dx = (1.0f - a) * 28.0f;
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0.043f, 0.043f, 0.047f, 1.0f);
  t = fundo[0] ? tex_obter_larg(fundo, NV_TELA_W * 0.5f) : 0;
  if (t) {
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, t, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, 1.0f);
  }
  if (pagina == 0) {
    float y = 348.0f, x = T_X + dx;
    { TxtLinha l = txt_linha(TXT_V2_GRUPO, "KALIDORA LEGACY", 229, 9, 20, 255); txt_desenhar_alpha(l, x, y, a); y += 62.0f; }
    { TxtLinha l = txt_linha(TXT_V2_TIT, i18n("Deixe o app do seu jeito"), 255, 255, 255, 255); txt_desenhar_alpha(l, x, y, a); y += 84.0f; }
    y += txt_bloco(TXT_V2_28, i18n("O passo a passo mostra o que falta preencher: add-ons, Trakt, planilha de minutagem, TV ao vivo e chaves. Dá para pular e voltar depois em Ajustes, Sobre e ajuda."),
                   201, 201, 204, x, y, 960.0f, 40.0f, a, 4) + 48.0f;
    x += botao(x, y, "Começar", anF[0], a, 0, ptBv) + 20.0f;
    botao(x, y, "Agora não", anF[1], a, 1, ptBv);
    return;
  }
  { float x = T_X, y = 300.0f, pct;
    int tot, n = contar(&tot);
    char b[64];
    y += txt_bloco(TXT_V2_TIT, i18n(n == tot ? "Tudo configurado" : "O que falta configurar"), 255, 255, 255, x, y, T_ESQ_W, 62.0f, a, 2) + 22.0f;
    y += txt_bloco(TXT_V2_28, i18n("Escolha um item para preencher. Tudo é salvo na hora, e links e chaves podem ser colados pelo celular."),
                   201, 201, 204, x, y, T_ESQ_W, 38.0f, a, 5) + 34.0f;
    pct = tot > 0 ? (float)n / (float)tot : 0.0f;
    gfx_cor((GfxRect){ x, y, T_ESQ_W, 8.0f }, 0, 0.22f, 0.22f, 0.23f, a);
    if (pct > 0) gfx_cor((GfxRect){ x, y, T_ESQ_W * pct, 8.0f }, 0, NLUI_BARRA_R, NLUI_BARRA_G, NLUI_BARRA_B, a);
    y += 24.0f;
    snprintf(b, sizeof b, i18n("%d de %d prontos"), n, tot);
    { TxtLinha l = txt_linha(TXT_V2_28, b, 201, 201, 204, 255); txt_desenhar_alpha(l, x, y, a); y += 78.0f; }
    botao(x, y, n == tot ? "Concluir" : "Terminar depois", anF[TUT_N], a, -1, ptItem); }
  for (i = 0; i < TUT_N; i++) linha(i, T_LISTA_X + dx, T_LISTA_Y + (float)i * T_PASSO, a);
}
