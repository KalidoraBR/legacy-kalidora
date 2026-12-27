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
// ENTRAR PELO PLAY (KALIDORA, 27/12/2026): a abertura propria do app, so no estilo
// Padrao com o logo Novo. A marca vem de perto e assenta, o nome sobe, e na saida
// ela cresce ate a home aparecer por dentro do play.
//
// LEVE DE PROPOSITO. A home sozinha leva ~24 ms por quadro na TV do dono, e era
// desenhada inteira por baixo de cada quadro da abertura. Agora main.c pergunta
// abertura_por_baixo(): com a marca em movimento a home so e montada num canto de
// 64x36 (pede as artes, quase nao pinta); com a marca parada ela e desenhada
// inteira (aquece texturas e shaders num instante em que nada se mexe); e na saida
// o que se ve pelo play e uma foto dela (gfx_snap), nao a home redesenhada.
// O relogio e proprio e anda no maximo 40 ms por quadro: um quadro longo do
// arranque atrasa a animacao em vez de come-la.
enum { PB_LUZ, PB_ANEL, PB_TRI, PB_FURO, PB_TITULO, PB_N };
static const char *const PB_ARQ[PB_N] = { "abertura-luz.png", "abertura-anel.png", "abertura-tri.png",
  "abertura-furo.png", "abertura-titulo.png" };
static GLuint peca[PB_N];
static char dirPecas[512];
static int comPlay, pronta, pulou, temFoto, quadrosCheios;
static float relogio, saida;
static Uint32 piorMov, piorSaida, piorMovEm;   // para o registro: engasgo com a marca em movimento
static Uint32 ultimoQuadro;
#define PB_PARADO 1.10f         // daqui ate a saida nada se mexe
#define PB_SAI 1.45f
#define PB_SAIDA_S 0.55f
#define PB_PULA 0.80f           // com uma tecla, sai assim que a marca assenta
#define PB_TETO_MS 3000u        // com o arranque engasgado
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
static void soltarPecas(void) {
  int i;
  for (i = 0; i < PB_N; i++) if (peca[i]) { gfx_tex_esquecer(peca[i]); glDeleteTextures(1, &peca[i]); peca[i] = 0; }
}
// 1 com todas as pecas em pe. Faltou uma, solta tudo e vale a marca parada.
static int carregarPecas(void) {
  char cam[600];
  int i;
  for (i = 0; i < PB_N; i++) {
    snprintf(cam, sizeof cam, "%s/marcas/%s", dirPecas, PB_ARQ[i]);
    peca[i] = carregarTex(cam);
    if (!peca[i]) { printf("[abertura] sem a peca %s\n", PB_ARQ[i]); soltarPecas(); return 0; }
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
  snprintf(dirPecas, sizeof dirPecas, "%s", dirArte ? dirArte : ".");
  relogio = saida = 0.0f; ultimoQuadro = 0;
  pronta = pulou = temFoto = quadrosCheios = 0;
  piorMov = piorSaida = 0;
  comPlay = logoapp_atual() == LOGO_NOVO && estiloAb == 0 && !ajustes_animacoes_reduzidas() && carregarPecas();
  if (comPlay) return;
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
  if (comPlay) { pulou = 1; return; }
  if (estado == 1) { estado = 2; saidaEm = SDL_GetTicks(); }
}

int abertura_ativa(void) { return estado < 3; }

static void acabar(void) {
  estado = 3;
  if (marca) { gfx_tex_esquecer(marca); glDeleteTextures(1, &marca); marca = 0; }
  soltarPecas();
  printf("[abertura] fim em %u ms (pior quadro: entrada %u aos %u, saida %u)\n", (unsigned)(SDL_GetTicks() - inicio),
         (unsigned)piorMov, (unsigned)piorMovEm, (unsigned)piorSaida);
  fflush(stdout);
}

static float pbFaixa(float t, float a, float b) { t = (t - a) / (b - a); return t < 0 ? 0 : t > 1 ? 1 : t; }
static float pbVaiVem(float p) { return p < 0.5f ? 4 * p * p * p : 1 - 4 * (1 - p) * (1 - p) * (1 - p); }
static float pbSai(float p) { p = 1 - p; return 1 - p * p * p; }
// O quadro onde a abertura e pintada: a tela inteira, ou a caixa da previa.
typedef struct { float x, y, w, h, raio, alfa; const GLuint *tex; } PbTela;
static void pbPeca(const PbTela *q, int i, float x, float y, float w, float h, float a) {
  a *= q->alfa;
  if (a <= 0.004f || !q->tex[i]) return;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ x, y, w, h }, q->tex[i], GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
}
static void pbFundo(const PbTela *q, float x0, float y0, float x1, float y1, float raio) {
  if (x0 < q->x) x0 = q->x;
  if (y0 < q->y) y0 = q->y;
  if (x1 > q->x + q->w) x1 = q->x + q->w;
  if (y1 > q->y + q->h) y1 = q->y + q->h;
  if (x1 > x0 && y1 > y0)
    gfx_cor((GfxRect){ x0, y0, x1 - x0, y1 - y0 }, raio, 11 / 255.0f, 11 / 255.0f, 11 / 255.0f, q->alfa);
}
// Um quadro em `t` segundos, com a saida em `s` (0..1). A marca mede 100 unidades,
// como no desenho dela, com o centro do play em (44, 50); cada peca e um recorte
// desse quadro. Na saida o fundo ganha o furo do play (abertura-furo.png), e quem
// chamou ja deixou por baixo o que aparece por ele.
static void pbDesenhar(const PbTela *q, float t, float s) {
  const float k = q->w / NV_TELA_W, cx = q->x + 939.0f * k, cy = q->y + 435.0f * k;
  float e = pbFaixa(t, 0.08f, 0.80f), n = pbSai(pbFaixa(t, 0.72f, 1.10f)), u;
  e = e >= 1.0f ? 1.0f : 1.0f - powf(2.0f, -10.0f * e);
  u = 3.75f * k * (s > 0.0f ? powf(60.0f, pbVaiVem(s)) : 4.2f - 3.2f * e);
#define PBX(v) (cx + ((v) - 44.0f) * u)
#define PBY(v) (cy + ((v) - 50.0f) * u)
  if (s > 0.0f) {
    float x0 = PBX(36), x1 = PBX(57), y0 = PBY(38), y1 = PBY(62), b = q->x + q->w, c = q->y + q->h;
    pbFundo(q, q->x, q->y, b, y0 + 1, 0);        // as quatro faixas em volta do furo
    pbFundo(q, q->x, y1 - 1, b, c, 0);
    pbFundo(q, q->x, y0, x0 + 1, y1, 0);
    pbFundo(q, x1 - 1, y0, b, y1, 0);
    pbPeca(q, PB_FURO, x0, y0, x1 - x0, y1 - y0, 1);
  } else pbFundo(q, q->x, q->y, q->x + q->w, q->y + q->h, q->raio);
  pbPeca(q, PB_LUZ, q->x, q->y + 216.0f * k, q->w, 864.0f * k, pbFaixa(t, 0.30f, 1.0f) * (1.0f - pbFaixa(s, 0.0f, 0.3f)));
  pbPeca(q, PB_ANEL, PBX(18), PBY(6), 78 * u, 88 * u, pbFaixa(t, 0.05f, 0.30f));
  pbPeca(q, PB_TRI, PBX(36), PBY(38), 21 * u, 24 * u, pbFaixa(t, 0.05f, 0.30f) * (1.0f - pbFaixa(s, 0.0f, 0.45f)));
  pbPeca(q, PB_TITULO, q->x + 570.0f * k, q->y + (660.0f + 24.0f * (1.0f - n)) * k, 780.0f * k, 180.0f * k,
         n * (1.0f - pbFaixa(s, 0.0f, 0.22f)));
#undef PBX
#undef PBY
}

// Ver abertura.h.
int abertura_por_baixo(void) {
  if (!comPlay || estado >= 3) return AB_BAIXO_NORMAL;
  if (estado == 2) return temFoto ? AB_BAIXO_CANTO : AB_BAIXO_NORMAL;
  if (pronta) return AB_BAIXO_FOTO;
  return relogio < PB_PARADO ? AB_BAIXO_CANTO : AB_BAIXO_NORMAL;
}
void abertura_foto(int tirada) { temFoto = tirada; }

static int desenharComPlay(Uint32 agora, int pendentes) {
  const PbTela tela = { 0, 0, NV_TELA_W, NV_TELA_H, 0.0f, 1.0f, peca };
  Uint32 d;
  float passo;
  if (estado == 0) { estado = 1; inicio = ultimoQuadro = agora; relogio = 0.0f; }
  d = agora - ultimoQuadro; ultimoQuadro = agora;
  passo = (d > 40u ? 40u : d) / 1000.0f;
  if (estado == 2) { if (d > piorSaida) piorSaida = d; }
  else if (relogio < PB_PARADO && d > piorMov) { piorMov = d; piorMovEm = (Uint32)(relogio * 1000.0f); }
  // NUVIO_ABERTURA_T=<segundos>: um quadro parado, para captura.
  { static float fixo = -2; if (fixo < -1) { const char *v = getenv("NUVIO_ABERTURA_T"); fixo = v ? (float)atof(v) : -1; }
    if (fixo >= 0) { float f = (fixo - PB_SAI) / PB_SAIDA_S; pbDesenhar(&tela, fixo, f > 0 ? f : 0); return 1; } }
  if (estado == 1) {
    if (pronta) { estado = 2; saida = 0.0f; }
    else {
      relogio += passo;
      // Tres quadros com a home inteira por baixo, o ultimo sem engasgo, e a saida
      // ja nao tropeca em arte ou shader novo.
      if (relogio >= PB_PARADO) quadrosCheios = d <= 45u ? quadrosCheios + 1 : quadrosCheios > 1 ? 1 : quadrosCheios;
      if ((relogio >= PB_SAI && pendentes <= 0 && quadrosCheios >= 3) || (pulou && relogio >= PB_PULA) ||
          agora - inicio >= PB_TETO_MS) pronta = 1;
    }
  }
  if (estado == 2) {
    saida += passo / PB_SAIDA_S;
    // Neste ultimo quadro a home ainda ficou no canto (main.c perguntou antes): a
    // foto cobre, senao ele sai preto.
    if (saida >= 1.0f) { if (temFoto) gfx_snap_desenhar(); acabar(); return 0; }
    if (temFoto) {   // a home vista pelo play, e so no pedaco que ele mostra
      float u = 3.75f * powf(60.0f, pbVaiVem(saida));
      float x0 = 939.0f - 8.0f * u, y0 = 435.0f - 12.0f * u, x1 = 939.0f + 13.0f * u, y1 = 435.0f + 12.0f * u;
      if (x0 < 0) x0 = 0;
      if (y0 < 0) y0 = 0;
      if (x1 > NV_TELA_W) x1 = NV_TELA_W;
      if (y1 > NV_TELA_H) y1 = NV_TELA_H;
      gfx_recorte(x0, y0, x1 - x0, y1 - y0);
      gfx_snap_desenhar();
      gfx_sem_recorte();
    }
  }
  pbDesenhar(&tela, relogio, saida);
  return 1;
}

int abertura_desenhar(Uint32 agora, float dt, int pendentes) {
  float veu = 1.0f, alfaMarca = 1.0f;
  const AbEstilo es = abEstilo(estiloAb, anim_politica_reduzida);
  float alvo = es.zoom ? 1.018f : 1.0f;
  if (estado == 3) return 0;
  if (comPlay) return desenharComPlay(agora, pendentes);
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
  if (estilo == 0 && logo == LOGO_NOVO && dirPecas[0]) {   // entrar pelo play, em miniatura
    GLuint px[PB_N];
    char cam[600];
    float seg = (float)(agora % 3000u) / 1000.0f, f = (seg - PB_SAI) / PB_SAIDA_S;
    int i;
    for (i = 0; i < PB_N; i++) {
      snprintf(cam, sizeof cam, "%s/marcas/%s", dirPecas, PB_ARQ[i]);
      px[i] = tex_obter_larg(cam, r.w);
    }
    if (f < 1.0f && px[PB_FURO] && px[PB_ANEL]) {
      const PbTela q = { r.x, r.y, r.w, r.h, raio, alfa, px };
      pbDesenhar(&q, seg, f > 0 ? f : 0);
    }
    return;
  }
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
