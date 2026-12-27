// Abertura do app (#213). Ver abertura.h.
#include "abertura.h"
#include "gfx.h"
#include "anim.h"
#include "layout.h"
#include "ajustes.h"
#include "logoapp.h"
#include "tex_cache.h"
#include <SDL2/SDL_image.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// O fundo do splash.png (#0E0F12, lido do arquivo) e o lugar da marca nele:
// 780x247 a partir de (570,416), o centro em (960,540).
#define AB_FUNDO_R (14.0f / 255.0f)
#define AB_FUNDO_G (15.0f / 255.0f)
#define AB_FUNDO_B (18.0f / 255.0f)
#define AB_MARCA_W 780.0f
// A marca do logo Novo (play + nome empilhados, 1200x895) em 1920x1080.
#define AB_NOVO_W 720.0f
#define AB_CENTRO_Y 540.0f
// Nunca segura a home alem disto, com arte chegando ou nao.
#define ABERTURA_TETO_MS 1500u

// OS TRES ESTILOS (Ajustes > Aparencia > "Abertura do app", 2.0 N1). Cada um e so
// um conjunto de numeros para a MESMA conta de saida, usada pela abertura de
// verdade e pela previa dos Ajustes (abertura_previa):
//   Padrao       parada minima de 350 ms ("le como abriu, nao como piscada"),
//                saida de 560 ms, a marca cresce 1,018 -> 1,09 e esmaece;
//   So esmaece   a mesma parada e a mesma saida, sem crescer (e o caminho das
//                animacoes reduzidas);
//   Direto       sem parada minima e saida curta de 220 ms, sem crescer: assim
//                que a home tem as artes do primeiro quadro, ela aparece.
typedef struct { Uint32 minMs; float saidaMs; int zoom; } AbEstilo;
static AbEstilo abEstilo(int e, int reduzida) {
  AbEstilo r = { 350u, 560.0f, 1 };
  if (e == 2) { r.minMs = 0u; r.saidaMs = 220.0f; r.zoom = 0; }
  else if (e == 1 || reduzida) r.zoom = 0;
  return r;
}
// A saida em `p` (0..1): o veu sai com cubica de saida; a marca, mais depressa.
static void abSaida(float p, float *veu, float *alfaMarca) {
  float q = 1.0f - p, pm = p * 1.6f;
  if (pm > 1.0f) pm = 1.0f;
  *veu = q * q * q;
  *alfaMarca = (1.0f - pm) * (1.0f - pm);
}

static GLuint marca;
static float marcaAsp;
// ARTE CHEIA (splash 1.7.2): a mesma imagem do splash.png da LG e do fundo da
// janela no Android, em 1280x720 (decodifica em ~1/2 do tempo da 1920 e some em
// menos de 1,5 s, entao a ampliacao nao chega a ser vista). Com ela, a marca e
// o fundo liso ficam de fora: a arte ja tem os dois.
static int arteCheia;
static int fundoFica;

void abertura_fundo_fica(int sim) { fundoFica = sim; }
static int estado;          // 0 nao iniciou, 1 parada, 2 saindo, 3 acabou
static Uint32 inicio, saidaEm;
// AS TRES FITAS (KALIDORA, 26/12/2026): a abertura propria do app, so no estilo
// Padrao com o logo Novo. Tres fitas se dobram uma na outra e fecham o play, o
// nome corre ao lado, e na saida a marca vem para a frente e abre a home. As
// pecas (art/marcas/abertura-*.png) tem todas o mesmo quadro de 380x400, entao
// empilhadas dao a marca inteira; cada uma aparece por um recorte que cresce.
// O relogio e proprio e anda no maximo 50 ms por quadro: um quadro longo do
// arranque atrasa a animacao em vez de come-la.
enum { FT_1, FT_2, FT_3, FT_PLAY, FT_NOME, FT_MARCA, FT_FUNDO, FT_N };
static GLuint fita[FT_N];
static int comFitas;
static float relogio;
static Uint32 ultimoQuadro;
#define FT_W 380.0f
#define FT_H 400.0f
#define FT_X 422.0f
#define FT_Y 340.0f
#define FT_NOME_W 700.0f
#define FT_NOME_H 220.0f
#define FT_NOME_X 860.0f
#define FT_NOME_Y 442.0f
#define FT_FIM 1.40f            // marca e nome prontos, em segundos
#define FT_PARADA 0.25f         // respiro antes de sair
#define FT_TETO_MS 2600u        // com o arranque engasgado
#define FT_SAIDA_MS 480.0f
static float escala = 1.0f, escalaVel;
static int estiloAb;        // ajustes_abertura() lido no arranque
static float marcaW = AB_MARCA_W;   // largura da marca no 1080p

static GLuint carregarTex(const char *cam) {
  SDL_Surface *s = IMG_Load(cam), *c;
  GLuint t = 0;
  if (!s) return 0;
  c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0);
  SDL_FreeSurface(s);
  if (!c) return 0;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, c->w, c->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, c->pixels);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);
  SDL_FreeSurface(c);
  return t;
}
static void soltarFitas(void) {
  int i;
  for (i = 0; i < FT_N; i++) if (fita[i]) { gfx_tex_esquecer(fita[i]); glDeleteTextures(1, &fita[i]); fita[i] = 0; }
}
// 1 com todas as pecas em pe. Faltou uma, solta tudo e vale a marca parada.
static int carregarFitas(const char *dir) {
  static const char *ARQ[FT_N] = { "abertura-fita1.png", "abertura-fita2.png", "abertura-fita3.png",
    "abertura-play.png", "abertura-nome.png", "abertura-marca.png", "fundo-marca.jpg" };
  char cam[600];
  int i;
  for (i = 0; i < FT_N; i++) {
    snprintf(cam, sizeof cam, "%s/marcas/%s", dir ? dir : ".", ARQ[i]);
    fita[i] = carregarTex(cam);
    if (!fita[i]) { printf("[abertura] sem a peca %s\n", ARQ[i]); soltarFitas(); return 0; }
  }
  return 1;
}

void abertura_iniciar(const char *dirArte) {
  char cam[600];
  SDL_Surface *s, *c;
  estado = 0;
  arteCheia = 0;
  estiloAb = ajustes_abertura();
  marcaW = AB_MARCA_W;
  s = NULL;
  logoapp_iniciar(dirArte);
  relogio = 0.0f; ultimoQuadro = 0;
  comFitas = logoapp_atual() == LOGO_NOVO && estiloAb == 0 && !ajustes_animacoes_reduzidas() &&
             carregarFitas(dirArte);
  if (comFitas) return;
  if (logoapp_atual() == LOGO_NOVO) {
    // O logo Novo: sem arte cheia, o fundo liso e a marca (PNG com alfa) nitidos
    // em qualquer resolucao. Sem o arquivo, cai no Classico.
    s = IMG_Load(logoapp_caminho(LOGO_NOVO, LOGO_F_MARCA));
    if (s) marcaW = AB_NOVO_W;
  }
  if (!s) {
  snprintf(cam, sizeof cam, "%s/marcas/abertura.jpg", dirArte ? dirArte : ".");
  s = IMG_Load(cam);
  if (s) arteCheia = 1;
  else {
    snprintf(cam, sizeof cam, "%s/marcas/nuvio_wordmark.png", dirArte ? dirArte : ".");
    s = IMG_Load(cam);
  }
  }
  if (!s) { printf("[abertura] sem a marca (%s)\n", cam); return; }
  c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0);   // RGBA em bytes
  SDL_FreeSurface(s);
  if (!c) return;
  glGenTextures(1, &marca);
  glBindTexture(GL_TEXTURE_2D, marca);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, c->w, c->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, c->pixels);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);   // o gfx guarda a ultima textura ligada
  marcaAsp = c->h > 0 ? (float)c->w / (float)c->h : 3.15f;
  SDL_FreeSurface(c);
}

void abertura_tecla(void) {
  if (estado == 1) { estado = 2; saidaEm = SDL_GetTicks(); }
}

int abertura_ativa(void) { return estado < 3; }

static void acabar(void) {
  estado = 3;
  if (marca) { gfx_tex_esquecer(marca); glDeleteTextures(1, &marca); marca = 0; }
  soltarFitas();
  printf("[abertura] fim em %u ms\n", (unsigned)(SDL_GetTicks() - inicio));
  fflush(stdout);
}

static float ftFaixa(float t, float a, float b) { t = (t - a) / (b - a); return t < 0 ? 0 : t > 1 ? 1 : t; }
static float ftVaiVem(float p) { return p < 0.5f ? 4 * p * p * p : 1 - 4 * (1 - p) * (1 - p) * (1 - p); }
static float ftSai(float p) { p = 1 - p; return 1 - p * p * p; }
static void ftPeca(int i, float x, float y, float w, float h, float a) {
  if (a <= 0.004f) return;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ x, y, w, h }, fita[i], GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
}
// Um quadro das fitas em `t` segundos, com a saida em `s` (0..1).
static void desenharFitas(float t, float s) {
  float veu = (1.0f - s) * (1.0f - s), e;
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, AB_FUNDO_R, AB_FUNDO_G, AB_FUNDO_B, veu);
  // A primeira cor e a da splash do sistema; a luz vermelha sobe por cima dela.
  ftPeca(FT_FUNDO, 0, 0, NV_TELA_W, NV_TELA_H, veu * ftFaixa(t, 0.0f, 0.45f));
  if (s > 0.0f || t >= FT_FIM) {
    // Pronta (ou saindo): uma peca so, e e ela que cresce. O teto de 2,6x segura
    // o preenchimento: maior que isso a marca ja sumiu.
    float k = 1.0f + (fundoFica ? 0.0f : 1.6f * ftVaiVem(s)), am = 1.0f - ftFaixa(s, 0.15f, 0.85f);
    float w = FT_W * k, h = FT_H * k;
    ftPeca(FT_MARCA, FT_X + (FT_W - w) * 0.42f, FT_Y + (FT_H - h) * 0.5f, w, h, am);
    ftPeca(FT_NOME, FT_NOME_X, FT_NOME_Y, FT_NOME_W, FT_NOME_H, 1.0f - ftFaixa(s, 0.0f, 0.4f));
    return;
  }
  e = ftVaiVem(ftFaixa(t, 0.10f, 0.45f));          // sobe pela esquerda
  if (e > 0) { gfx_recorte(FT_X, FT_Y + FT_H * (1 - e), FT_W, FT_H * e); ftPeca(FT_1, FT_X, FT_Y, FT_W, FT_H, 1); }
  e = ftVaiVem(ftFaixa(t, 0.38f, 0.72f));          // desce para a ponta
  if (e > 0) { gfx_recorte(FT_X, FT_Y, FT_W * e, FT_H); ftPeca(FT_2, FT_X, FT_Y, FT_W, FT_H, 1); }
  e = ftVaiVem(ftFaixa(t, 0.65f, 0.98f));          // volta por baixo e fecha
  if (e > 0) { gfx_recorte(FT_X + FT_W * (1 - e), FT_Y, FT_W * e, FT_H); ftPeca(FT_3, FT_X, FT_Y, FT_W, FT_H, 1); }
  e = ftSai(ftFaixa(t, 1.00f, 1.36f));             // o nome corre da marca para a direita
  if (e > 0) { gfx_recorte(FT_NOME_X, FT_NOME_Y, FT_NOME_W * e, FT_NOME_H); ftPeca(FT_NOME, FT_NOME_X, FT_NOME_Y, FT_NOME_W, FT_NOME_H, e); }
  gfx_sem_recorte();
  e = ftFaixa(t, 0.92f, 1.18f);                    // o play salta no lugar
  if (e > 0) {
    float k = ftSai(e) + 0.30f * sinf(e * 3.14159f) * (1 - e), w = FT_W * k, h = FT_H * k;
    ftPeca(FT_PLAY, FT_X + (FT_W - w) * 0.36f, FT_Y + (FT_H - h) * 0.5f, w, h, e > 0.3f ? 1 : e / 0.3f);
  }
}
static int desenharComFitas(Uint32 agora, int pendentes) {
  float s = 0.0f;
  if (estado == 0) { estado = 1; inicio = ultimoQuadro = agora; relogio = 0.0f; }
  { Uint32 d = agora - ultimoQuadro; ultimoQuadro = agora; relogio += (d > 50u ? 50u : d) / 1000.0f; }
  // NUVIO_ABERTURA_T=<segundos>: um quadro parado, para captura.
  { static float fixo = -2; if (fixo < -1) { const char *v = getenv("NUVIO_ABERTURA_T"); fixo = v ? (float)atof(v) : -1; }
    if (fixo >= 0) { float f = fixo - (FT_FIM + FT_PARADA); desenharFitas(fixo, f > 0 ? f * 1000 / FT_SAIDA_MS : 0); return 1; } }
  if (estado == 1 && ((relogio >= FT_FIM + FT_PARADA && pendentes <= 0) || agora - inicio >= FT_TETO_MS)) {
    estado = 2; saidaEm = agora;
  }
  if (estado == 2) {
    s = (float)(agora - saidaEm) / FT_SAIDA_MS;
    if (s >= 1.0f) { acabar(); return 0; }
  }
  desenharFitas(relogio, s);
  return 1;
}

int abertura_desenhar(Uint32 agora, float dt, int pendentes) {
  float veu = 1.0f, alfaMarca = 1.0f;
  const AbEstilo es = abEstilo(estiloAb, anim_politica_reduzida);
  float alvo = es.zoom ? 1.018f : 1.0f;
  if (estado == 3) return 0;
  if (comFitas) return desenharComFitas(agora, pendentes);
  if (estado == 0) { estado = 1; inicio = agora; escala = 1.0f; escalaVel = 0.0f; }
  if (estado == 1) {
    Uint32 passou = agora - inicio;
    // NUVIO_ABERTURA_MS segura a parada (captura de tela no Mac/TV).
    static long segura = -1;
    if (segura < 0) { const char *v = getenv("NUVIO_ABERTURA_MS"); segura = v ? atol(v) : 0; }
    if (segura > 0 && passou < (Uint32)segura) pendentes = 1, passou = 0;
    // Sai quando as artes do primeiro quadro chegaram (nada em voo) ou no teto.
    if ((passou >= es.minMs && pendentes <= 0) || passou >= ABERTURA_TETO_MS) {
      estado = 2; saidaEm = agora;
    }
  }
  if (estado == 2) {
    float p = (float)(agora - saidaEm) / es.saidaMs;
    if (p >= 1.0f) { acabar(); return 0; }
    // A marca cresce um pouco por mola (a mesma de segunda ordem do resto do
    // app) — abre para a home.
    abSaida(p, &veu, &alfaMarca);
    if (es.zoom) alvo = 1.09f;
  }
  // Sem zoom (So esmaece, Direto, animacoes reduzidas): so o esvanecimento.
  escala = !es.zoom ? 1.0f : anim_mola2(&escalaVel, escala, alvo, dt, 9.0f);
  if (marca && arteCheia) {
    // A arte inteira cresce a partir do centro e sai junto com o veu. Sobre o
    // login ela fica parada: o fundo de baixo continua as listras, e quem
    // some e o logo.
    float k = fundoFica ? 1.0f : escala;
    float w = NV_TELA_W * k, h = NV_TELA_H * k;
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ (NV_TELA_W - w) * 0.5f, (NV_TELA_H - h) * 0.5f, w, h },
             marca, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, veu);
    return 1;
  }
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f,
          AB_FUNDO_R, AB_FUNDO_G, AB_FUNDO_B, veu);
  if (marca && alfaMarca > 0.004f) {
    float w = marcaW * escala, h = w / marcaAsp;
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ NV_TELA_W * 0.5f - w * 0.5f, AB_CENTRO_Y - h * 0.5f, w, h },
             marca, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, alfaMarca);
  }
  return 1;
}

// PREVIA DOS AJUSTES (Aparencia > "Abertura do app"): uma volta da abertura em
// laco dentro de `r`, com a MESMA conta de saida (abEstilo/abSaida) e o logo
// pedido. Quem chama desenha antes o que fica por baixo (a "home") e recorta;
// aqui so entram o veu e a marca. Linha do tempo: entra (200 ms), para (a do
// estilo, esticada a 900 ms para dar para ver), sai (a do estilo) e descansa
// 900 ms com a home a mostra.
void abertura_previa(GfxRect r, float raio, int estilo, int logo, Uint32 agora, float alfa) {
  const AbEstilo es = abEstilo(estilo, 0);
  const float entra = 200.0f, para = es.minMs ? 900.0f : 120.0f, descansa = 900.0f;
  const float ciclo = entra + para + es.saidaMs + descansa;
  float t = (float)(agora % (Uint32)ciclo), veu = 1.0f, am = 1.0f, k = 1.0f, a;
  GLuint tx;
  if (alfa <= 0.004f || r.w < 8.0f) return;
  if (t < entra) { am = veu = t / entra; }
  else if (t < entra + para) {
    float u = (t - entra) / (es.minMs ? es.minMs : 1.0f);
    if (u > 1.0f) u = 1.0f;
    u = 1.0f - (1.0f - u) * (1.0f - u);
    k = es.zoom ? 1.0f + 0.018f * u : 1.0f;
  } else if (t < entra + para + es.saidaMs) {
    float p = (t - entra - para) / es.saidaMs, e = 1.0f - (1.0f - p) * (1.0f - p) * (1.0f - p);
    abSaida(p, &veu, &am);
    k = es.zoom ? 1.018f + (1.09f - 1.018f) * e : 1.0f;
  } else { veu = 0.0f; am = 0.0f; }
  a = veu * alfa;
  if (logo == LOGO_CLASSICO) {
    // Arte cheia: o fundo e a marca ja estao na imagem.
    const char *c = logoapp_caminho(LOGO_CLASSICO, LOGO_F_MARCA);
    tx = a > 0.004f ? tex_obter_larg(c, r.w) : 0;
    if (tx) {
      float w = r.w * k, h = r.h * k;
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ r.x + (r.w - w) * 0.5f, r.y + (r.h - h) * 0.5f, w, h },
               tx, GFX_TEXTO, 0, 0, 0, raio, 1, 1, 1, a);
    } else if (a > 0.004f) gfx_cor(r, raio, AB_FUNDO_R, AB_FUNDO_G, AB_FUNDO_B, a);
    return;
  }
  gfx_cor(r, raio, AB_FUNDO_R, AB_FUNDO_G, AB_FUNDO_B, a);
  if (am * alfa > 0.004f) {
    const char *c = logoapp_caminho(LOGO_NOVO, LOGO_F_MARCA);
    float asp = tex_aspecto(c), w, h;
    tx = tex_obter_larg(c, r.w * (AB_NOVO_W / NV_TELA_W));
    if (!tx) return;
    if (asp <= 0.0f) asp = 1.34f;
    w = r.w * (AB_NOVO_W / NV_TELA_W) * k; h = w / asp;
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ r.x + (r.w - w) * 0.5f, r.y + r.h * 0.5f - h * 0.5f, w, h },
             tx, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, am * alfa);
  }
}
