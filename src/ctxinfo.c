// Ver ctxinfo.h.
#include "ctxinfo.h"
#include "extras.h"
#include "notasui.h"
#include "imdbnota.h"
#include "amigostitulo.h"
#include "agenda.h"
#include "logotitulo.h"
#include "descoberta.h"
#include "continuar.h"
#include "gfx.h"
#include "badges.h"
#include "tex_cache.h"
#include "text.h"
#include "sinopse.h"
#include "idioma.h"
#include "idiomacod.h"
#include "ajustes.h"
#include "layout.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#define NV_ESCALA_TELA   // mede pela tela virtual, como ctxmenu.c (escala.h)
#include "escala.h"

#define CTXI_BORDA   48.0f   // a mesma margem minima do menu (CTX_BORDA)
#define CTXI_AO_LADO 30.0f   // do cartaz ao menu (CTX_AO_LADO)

// ------------------------------------------------------------------ geometria
static float prender(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

void ctxinfo_geometria(const GfxRect *cartaz, float menuXPadrao, float centroX,
                       float menuW, CtxInfoGeo *g) {
  const float W = NV_TELA_W, B = CTXI_BORDA, G = CTXI_GAP;
  memset(g, 0, sizeof *g);
  g->menuX = menuXPadrao;
  if (cartaz) {
    float dir0 = cartaz->x + cartaz->w + CTXI_AO_LADO, dirLivre = W - B - dir0;
    float esqFim = cartaz->x - CTXI_AO_LADO, esqLivre = esqFim - B;
    float junto = menuW + G;
    if (dirLivre >= junto + CTXI_W) {
      g->menuX = dir0; g->infoW = CTXI_W; g->infoX = dir0 + junto; g->lado = 1;
    } else if (esqLivre >= junto + CTXI_W) {
      g->menuX = esqFim - menuW; g->infoW = CTXI_W; g->infoX = g->menuX - G - CTXI_W; g->lado = -1;
    } else if (dirLivre >= esqLivre && dirLivre >= junto + CTXI_W_MIN) {
      g->menuX = dir0; g->infoW = dirLivre - junto; g->infoX = dir0 + junto; g->lado = 1;
    } else if (esqLivre >= junto + CTXI_W_MIN) {
      g->menuX = esqFim - menuW; g->infoW = esqLivre - junto;
      g->infoX = g->menuX - G - g->infoW; g->lado = -1;
    } else {
      // Nenhum lado leva os dois: o menu fica onde ficaria sozinho e a
      // extensao vai para o OUTRO lado do cartaz, se houver lugar la.
      int menuADireita = menuXPadrao >= cartaz->x + cartaz->w * 0.5f;
      float livre = menuADireita ? esqLivre : dirLivre;
      if (livre >= CTXI_W_SOLTA) {
        g->infoW = livre < CTXI_W ? livre : CTXI_W;
        g->infoX = menuADireita ? esqFim - g->infoW : dir0;
        g->lado = menuADireita ? -1 : 1;
        g->separada = 1;
      }
    }
    return;
  }
  // Sem cartaz. No centro da tela, o grupo inteiro e centrado; fora dele (o
  // painel de Salvos), o menu fica no centro pedido e a extensao vai para o
  // lado com mais espaco.
  if (centroX < 0.0f || (centroX > W * 0.5f - 1.0f && centroX < W * 0.5f + 1.0f)) {
    float total = menuW + G + CTXI_W;
    g->menuX = prender(W * 0.5f - total * 0.5f, B, W - B - total);
    g->infoX = g->menuX + menuW + G; g->infoW = CTXI_W; g->lado = 1;
    return;
  }
  g->menuX = centroX - menuW * 0.5f;
  { float esq = g->menuX - G - B, dir = W - B - (g->menuX + menuW + G);
    if (esq >= dir) {
      g->infoW = esq < CTXI_W ? esq : CTXI_W;
      g->infoX = g->menuX - G - g->infoW; g->lado = -1;
    } else {
      g->infoW = dir < CTXI_W ? dir : CTXI_W;
      g->infoX = g->menuX + menuW + G; g->lado = 1;
    }
    if (g->infoW < CTXI_W_SOLTA) { g->infoW = 0.0f; g->lado = 0; } }
}

void ctxinfo_cartao_geo(const GfxRect *poster, float h, float menuW, CtxCartaoGeo *g) {
  ctxinfo_cartao_geo_w(poster, CTXI_CARTAO_W < poster->w ? poster->w : CTXI_CARTAO_W, h, menuW, g);
}
void ctxinfo_cartao_geo_w(const GfxRect *poster, float w, float h, float menuW, CtxCartaoGeo *g) {
  const float W = NV_TELA_W, H = NV_TELA_H, B = CTXI_BORDA, G = CTXI_GAP;
  float total = w + G + menuW, x;
  if (h < poster->h) h = poster->h;
  memset(g, 0, sizeof *g);
  if (poster->x + total <= W - B) {
    x = poster->x; g->lado = 1; g->menuX = x + w + G;
  } else if (poster->x + poster->w - total >= B) {
    x = poster->x + poster->w - w; g->lado = -1; g->menuX = x - G - menuW;
  } else {
    // Nenhum lado leva os dois: prende o grupo na tela, do lado com mais chao.
    int dir = (W - B - (poster->x + poster->w)) >= (poster->x - B);
    float gx = dir ? poster->x : poster->x + poster->w - total;
    gx = prender(gx, B, W - B - total);
    g->lado = dir ? 1 : -1;
    if (dir) { x = gx; g->menuX = gx + w + G; } else { g->menuX = gx; x = gx + menuW + G; }
  }
  g->cartao = (GfxRect){ x, prender(poster->y, B, H - B - h > B ? H - B - h : B), w, h };
}

// --------------------------------------------------------------------- dados
static int ehSerie(const CatItem *ci) { return ci && !strcmp(ci->tipo, "series"); }
static int temId(const CatItem *ci) { return ci && ci->imdb[0] == 't' && ci->imdb[1] == 't'; }

void ctxinfo_abrir(const CatItem *ci) {
  if (!temId(ci)) return;
  extras_resumo_pedir(ci->imdb, ehSerie(ci), ci->sinopse[0] == 0);
}

// Tudo o que a extensao mostra, montado a cada quadro (barato: copias de texto
// curtas). So a quebra da sinopse tem cache.
#define CTXI_SIN_LINHAS 4
typedef struct {
  char meta[200], genero[200], classif[16];
  int  cru[EX_NFONTES], notasCarregando, temNotas;
  const char *sinopse;
  char prog[200]; float progFrac;
  char amigos[220], agenda[200];
  int  salvo, visto;
  // KALIDORA (lista 3, A26): o BLOCO DO EPISODIO em destaque.
  int  temEp;
  char epRot[48], epDir[64], epNome[200];
  float epFrac;
} Modelo;
static ExResumo resumo;   // copia do quadro (a sinopse aponta para ca)

static int ehPalavraDeTipo(const char *s) {
  static const char *const T[] = { "Filme", "Série", "Programa de TV", "Movie",
                                   "Series", "TV Show", "Show", NULL };
  int i;
  for (i = 0; T[i]; i++) if (!strcmp(s, T[i]) || !strcmp(s, i18n(T[i]))) return 1;
  return 0;
}

static void juntar(char *dst, size_t cap, const char *parte) {
  size_t n = strlen(dst);
  if (!parte || !parte[0] || n + 4 >= cap) return;
  snprintf(dst + n, cap - n, "%s%s", n ? " \xc2\xb7 " : "", parte);
}

static int temDuracao(const char *meta) {
  const char *p;
  if (strstr(meta, "min")) return 1;
  for (p = meta; *p; p++)
    if (isdigit((unsigned char)p[0]) && (p[1] == 'h' || (p[1] == ' ' && p[2] == 'h'))) return 1;
  return 0;
}

static int n2generos(const char *g) { return g && g[0]; }

static void montar(const CatItem *ci, const CtxInfoEstado *st, Modelo *m) {
  int f, serie = ehSerie(ci);
  memset(m, 0, sizeof *m);
  memset(&resumo, 0, sizeof resumo);
  if (temId(ci)) extras_resumo_obter(ci->imdb, &resumo);
  // META: tipo · "2022 · 3 temporadas" · duracao quando a ficha nao a trouxe.
  // KALIDORA (lista 3, A26): "ano · duracao · generos" numa linha so, sem o
  // tipo na frente (o painel ja diz o que e pelo bloco do episodio).
  juntar(m->meta, sizeof m->meta, ci->meta);
  if (!serie && resumo.duracao > 0 && !temDuracao(ci->meta)) {
    char d[32];
    desc_duracao_min(resumo.duracao, d, sizeof d);
    juntar(m->meta, sizeof m->meta, d);
  }
  { const char *g = ci->genero;
    int n = 0;
    while (*g && n < 3) {
      char item[64];
      size_t k = 0;
      while (*g == ' ' || *g == ',') g++;
      while (*g && *g != ',' && !(g[0] == '\xc2' && g[1] == '\xb7') && k + 1 < sizeof item)
        item[k++] = *g++;
      while (k && item[k - 1] == ' ') k--;
      item[k] = 0;
      if (g[0] == '\xc2' && g[1] == '\xb7') g += 2;
      else if (*g == ',') g++;
      if (item[0] && !ehPalavraDeTipo(item)) { juntar(m->genero, sizeof m->genero, i18n(item)); n++; }
    } }
  if (m->genero[0] && n2generos(m->genero)) juntar(m->meta, sizeof m->meta, m->genero);
  snprintf(m->classif, sizeof m->classif, "%s", ci->classificacao[0] ? ci->classificacao : resumo.cert);

  // NOTAS: o que o resumo trouxe; o IMDb cai na reserva do catalogo, como na
  // pagina de titulo (detail.c, notasDados).
  for (f = 0; f < EX_NFONTES; f++) m->cru[f] = resumo.cru[f];
  // KALIDORA (lista 3, A26): o IMDb do catalogo entra sempre que o resumo
  // nao trouxe (era so com a fonte MDBList ligada: o painel ficava so com Trakt).
  if (!m->cru[EX_IMDB] && ci->imdb[0])
    m->cru[EX_IMDB] = imdbnota_obter(ci->imdb, ci->nota, serie);
  for (f = 0; f < EX_NFONTES; f++) if (m->cru[f] > 0 && ajustes_nota_titulo(f)) m->temNotas = 1;
  m->notasCarregando = resumo.carregando && !resumo.pronto;

  // SINOPSE: a do titulo; senao a do TMDB no idioma; em ingles, a do Trakt.
  m->sinopse = ci->sinopse[0] ? ci->sinopse : resumo.sinopse[0] ? resumo.sinopse
             : (!strcmp(idioma_iso(ajustes_idioma()), "en") ? resumo.sinopseEn : "");

  // KALIDORA (lista 3, A26): O BLOCO DO EPISODIO. "T1E335" e, na mesma
  // linha, "Faltam 23 min" (ou "A seguir" se nao comecou); embaixo o nome do
  // episodio EM PORTUGUES (o do TMDB, o mesmo do card) e a barrinha. Episodio
  // terminado mostra o proximo, como o card. Filme nao comecado: sem bloco.
  { CatItem e = *ci, prox;
    int emCurso;
    if (serie && e.temporada > 0 && e.episodio > 0 && e.progresso >= ajustes_cw_concluido() &&
        continuar_proximo(ci, &prox))
      e = prox;
    emCurso = e.progresso > 0 && e.progresso < ajustes_cw_concluido();
    if (serie && e.temporada > 0 && e.episodio > 0) {
      char ch[64];
      const char *nm;
      m->temEp = 1;
      snprintf(m->epRot, sizeof m->epRot, i18n("T%dE%d"), e.temporada, e.episodio);
      desc_chave_ep(&e, ch, sizeof ch);
      nm = desc_nome_ep(ch);
      if (!nm || !nm[0] || desc_nome_episodio_generico(nm, e.episodio)) nm = e.nomeEpisodio;
      snprintf(m->epNome, sizeof m->epNome, "%s", nm ? nm : "");
    } else if (emCurso) {
      m->temEp = 1;
      snprintf(m->epRot, sizeof m->epRot, "%s", i18n("Filme"));
    }
    if (m->temEp) {
      if (emCurso && e.restanteMin > 0) snprintf(m->epDir, sizeof m->epDir, i18n("Faltam %d min"), e.restanteMin);
      else if (emCurso) snprintf(m->epDir, sizeof m->epDir, i18n("%d%% assistido"), e.progresso);
      else snprintf(m->epDir, sizeof m->epDir, "%s", i18n("A seguir"));
      m->epFrac = emCurso ? (float)e.progresso / 100.0f : 0.0f;
    } }

  { AmigosTitulo t;
    if (temId(ci) && amigostitulo_obter(ci->imdb, &t))
      amigostitulo_linha_ilha(&t, m->amigos, sizeof m->amigos); }
  m->salvo = st && st->salvo;
  m->visto = st && st->visto == 1;
}

// A SINOPSE QUEBRADA UMA VEZ. A chave e o texto, a largura e o idioma; o
// quadro seguinte so desenha as linhas (txt_linha ja guarda a textura).
static struct { char chave[96]; float w; int idioma, tamanho, n, max; char l[CTXI_SIN_LINHAS][300]; } sinCache;
static int sinMax = CTXI_SIN_LINHAS;

static void quebrarSinopse(const char *s, float w) {
  char chave[96];
  const char *p = s;
  int n = 0;
  snprintf(chave, sizeof chave, "%.80s|%zu", s, strlen(s));
  if (sinCache.w == w && sinCache.max == sinMax && sinCache.idioma == ajustes_idioma() && !strcmp(sinCache.chave, chave)) return;
  memset(&sinCache, 0, sizeof sinCache);
  snprintf(sinCache.chave, sizeof sinCache.chave, "%s", chave);
  sinCache.w = w; sinCache.idioma = ajustes_idioma(); sinCache.max = sinMax; sinCache.tamanho = ajustes_sinopse_tamanho();
  while (*p && n < sinMax) {
    char linha[300] = "";
    const char *corte = NULL;
    while (*p == ' ') p++;
    while (*p) {
      char tent[300];
      size_t k = txt_token_tam(p), nl = strlen(linha);
      if (nl + k + 2 >= sizeof tent) break;
      snprintf(tent, sizeof tent, "%s%s%.*s", linha, nl ? " " : "", (int)k, p);
      if (nl && (float)txt_largura(TXT_ILHA_TEXTO, tent) > w) { corte = p; break; }
      snprintf(linha, sizeof linha, "%s", tent);
      p += k;
      while (*p == ' ') p++;
    }
    // A ULTIMA linha leva a reticencia quando ainda sobra texto.
    if (n == sinMax - 1 && (corte || *p)) {
      size_t nl = strlen(linha);
      for (;;) {
        char tent[310];
        snprintf(tent, sizeof tent, "%s\xe2\x80\xa6", linha);
        if ((float)txt_largura(TXT_ILHA_TEXTO, tent) <= w || nl == 0) {
          snprintf(sinCache.l[n], sizeof sinCache.l[n], "%s", tent); break; }
        // tira a ultima palavra
        while (nl && linha[nl - 1] != ' ') nl--;
        while (nl && linha[nl - 1] == ' ') nl--;
        linha[nl] = 0;
      }
    } else snprintf(sinCache.l[n], sizeof sinCache.l[n], "%s", linha);
    n++;
    if (!corte && !*p) break;
  }
  sinCache.n = n;
}

// -------------------------------------------------------------------- desenho
#define PAD       14.0f    // do vidro ao conteudo (CTX_ILHA_PAD)
#define INSET     20.0f    // do conteudo ao texto (linhaCtx)
#define ARTE_H   224.0f
#define LOGO_W   300.0f
#define LOGO_H    64.0f
#define NOTAS_H   30.0f
#define SIN_LEAD  28.0f   /* KALIDORA (A16): entrelinha fixa do corpo do painel */
#define LINHA_H   34.0f
#define ICONE     20.0f

static const char *arteDe(const CatItem *ci) {
  if (ci->backdrop[0]) return ci->backdrop;
  if (ci->backdropTmdb[0]) return ci->backdropTmdb;
  if (ci->backdropCatalogo[0]) return ci->backdropCatalogo;
  return NULL;
}

// Uma linha "icone + texto" do fim da extensao.
static float linhaIcone(const char *icone, const char *texto, float x, float y, float w,
                        float a, int desenhar) {
  // KALIDORA (lista 2, A16): texto que nao cabe QUEBRA (primeiro no " · ",
  // depois por palavra), ate 3 linhas, em vez de cortar a data.
  float lw = w - ICONE - 12.0f;
  if ((float)txt_largura(TXT_ILHA_META, texto) > lw) {
    char ln[3][200], resto[400];
    int nl = 0, k;
    const char *sep = strstr(texto, " \xc2\xb7 ");
    snprintf(resto, sizeof resto, "%s", texto);
    while (resto[0] && nl < 3) {
      char tent[200];
      int corte = -1, len = (int)strlen(resto), q;
      if ((float)txt_largura(TXT_ILHA_META, resto) <= lw || nl == 2) {
        snprintf(ln[nl++], sizeof ln[0], "%s", resto); break;
      }
      if (nl == 0 && sep) {
        int ps = (int)(sep - texto);
        snprintf(tent, sizeof tent, "%.*s", ps, resto);
        if ((float)txt_largura(TXT_ILHA_META, tent) <= lw) corte = ps;
      }
      if (corte < 0)
        for (q = len - 1; q > 0; q--) {
          if (resto[q] != ' ') continue;
          snprintf(tent, sizeof tent, "%.*s", q, resto);
          if ((float)txt_largura(TXT_ILHA_META, tent) <= lw) { corte = q; break; }
        }
      if (corte <= 0) { snprintf(ln[nl++], sizeof ln[0], "%s", resto); break; }
      snprintf(ln[nl++], sizeof ln[0], "%.*s", corte, resto);
      { const char *r = resto + corte;
        while (*r == ' ') r++;
        if (!strncmp(r, "\xc2\xb7", 2)) { r += 2; while (*r == ' ') r++; }
        memmove(resto, r, strlen(r) + 1); }
    }
    if (desenhar) {
      gfx_icone((GfxRect){ x, y + (LINHA_H - ICONE) * 0.5f, ICONE, ICONE }, icone,
                .953f, .949f, .937f, .62f * a);
      for (k = 0; k < nl; k++) {
        TxtLinha t = txt_linha_corta(TXT_ILHA_META, ln[k], 243, 242, 239, 255, lw);
        txt_desenhar_alpha(t, x + ICONE + 12.0f,
                           y + (float)k * (LINHA_H - 4.0f) + (LINHA_H - (float)t.h) * 0.5f, .78f * a);
      }
    }
    return LINHA_H + (float)(nl - 1) * (LINHA_H - 4.0f);
  }
  TxtLinha t = txt_linha_corta(TXT_ILHA_META, texto, 243, 242, 239, 255, w - ICONE - 12.0f);
  if (desenhar) {
    gfx_icone((GfxRect){ x, y + (LINHA_H - ICONE) * 0.5f, ICONE, ICONE }, icone,
              .953f, .949f, .937f, .62f * a);
    txt_desenhar_alpha(t, x + ICONE + 12.0f, y + (LINHA_H - (float)t.h) * 0.5f, .78f * a);
  }
  return LINHA_H;
}

// KALIDORA (lista 3, B13): durante a abertura o ctxmenu desenha a foto do
// banner ele mesmo (a do card viaja ate ela); aqui so o logo e o veu nao.
int ctxinfo_arte_externa = 0;
GfxRect ctxinfo_arte_rect(const CatItem *ci, float x, float y, float w) {
  if (!ci || !arteDe(ci)) return (GfxRect){ 0, 0, 0, 0 };
  return (GfxRect){ x + PAD, y + PAD, w - 2.0f * PAD, ARTE_H };
}
const char *ctxinfo_arte_url(const CatItem *ci) { return ci ? arteDe(ci) : NULL; }

// O MESMO LACO mede e desenha: a altura nunca discorda do desenho.
static float fazer(const CatItem *ci, const CtxInfoEstado *st, float x, float y, float w,
                   float a, float ca, int desenhar) {
  Modelo m;
  const char *arte;
  float y0 = y, cx, cw;
  if (!ci) return 0.0f;
  montar(ci, st, &m);
  arte = arteDe(ci);
  cx = x + PAD + INSET; cw = w - 2.0f * (PAD + INSET);
  y += PAD;

  // ARTE + LOGO. A arte e a de paisagem do proprio titulo (a home ja a tem no
  // cache de textura); sem ela, o logo vira cabecalho.
  if (arte) {
    GfxRect r = { x + PAD, y, w - 2.0f * PAD, ARTE_H };
    if (desenhar && ctxinfo_arte_externa) {
      logotitulo_desenhar(ci, ci->titulo, TXT_ILHA_NOME, r.x + INSET, r.y + r.h - 18.0f - LOGO_H,
                          LOGO_W, LOGO_H, r.w - 2.0f * INSET, ca);
    } else
    if (desenhar) {
      GLuint t = tex_obter_larg(arte, r.w);
      float raio = 22.0f / r.h;
      if (t) {
        gfx_tex_aspect_atual = tex_aspecto(arte);
        gfx_card_forcar_cover_atual = 1.0f;   // preenche a faixa (sem barras laterais)
        gfx_rect(r, t, GFX_CARD, 0, 0, 0, raio, 0, 0, 0, a);
        gfx_card_forcar_cover_atual = 0.0f;
        gfx_tex_aspect_atual = 0.0f;
      } else gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
      gfx_veu_base(r, raio, 0.62f, 0.78f * a);
      logotitulo_desenhar(ci, ci->titulo, TXT_ILHA_NOME, r.x + INSET, r.y + r.h - 18.0f - LOGO_H,
                          LOGO_W, LOGO_H, r.w - 2.0f * INSET, ca);
    }
    y += ARTE_H + 18.0f;
  } else {
    if (desenhar) logotitulo_desenhar(ci, ci->titulo, TXT_ILHA_NOME, cx, y + 8.0f, LOGO_W, 52.0f, cw, ca);
    y += 8.0f + 52.0f + 12.0f;
  }

  // KALIDORA (lista 3, A26), de cima para baixo: ano · duracao · generos;
  // notas; o BLOCO DO EPISODIO; a sinopse em ate tres linhas; amigos.
  if (m.meta[0]) {
    TxtLinha t = txt_linha_corta(TXT_ILHA_META, m.meta, 243, 242, 239, 255, cw);
    if (desenhar) txt_desenhar_alpha(t, cx, y, .78f * ca);
    y += (float)t.h + 4.0f;
  }

  if (m.temNotas) {
    NotasPlano p;
    y += 8.0f;
    notasui_planejar(&p, m.cru, cw, 0.0f, NULL);
    if (desenhar) notasui_desenhar_linha(&p, cx, y + NOTAS_H * 0.5f, ca);
    y += NOTAS_H;
  } else if (m.notasCarregando) {
    int i;
    y += 8.0f;
    if (desenhar)
      for (i = 0; i < 3; i++)
        gfx_cor((GfxRect){ cx + (float)i * 92.0f, y + (NOTAS_H - 24.0f) * 0.5f, 80.0f, 24.0f },
                0.5f, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, .8f * ca);
    y += NOTAS_H;
  }

  if (m.temEp) {
    const float bp = 16.0f;
    float bx = x + PAD, bw = w - 2.0f * PAD, by, bh, tw = bw - 2.0f * bp;
    TxtLinha rot = txt_linha_corta(TXT_ILHA_META, m.epRot, 243, 242, 239, 255, tw * 0.5f);
    TxtLinha dir = txt_linha_corta(TXT_ILHA_META, m.epDir, 243, 242, 239, 255, tw * 0.5f);
    TxtLinha nom = txt_linha_corta(TXT_G23B, m.epNome[0] ? m.epNome : "", 243, 242, 239, 255, tw);
    float l1 = (float)(rot.h > dir.h ? rot.h : dir.h);
    y += 16.0f;
    by = y;
    bh = bp + l1 + (m.epNome[0] ? 4.0f + (float)nom.h : 0.0f) + (m.epFrac > 0.0f ? 14.0f + 5.0f : 0.0f) + bp;
    if (desenhar) {
      gfx_cor((GfxRect){ bx, by, bw, bh }, 16.0f / bh, 1, 1, 1, .07f * ca);
      txt_desenhar_alpha(rot, bx + bp, by + bp, .82f * ca);
      txt_desenhar_alpha(dir, bx + bw - bp - (float)dir.w, by + bp, .82f * ca);
      if (m.epNome[0]) txt_desenhar_alpha(nom, bx + bp, by + bp + l1 + 4.0f, ca);
      if (m.epFrac > 0.0f) {
        float ar, ag, ab, yb = by + bh - bp - 5.0f;
        ajustes_acento(&ar, &ag, &ab);
        gfx_cor((GfxRect){ bx + bp, yb, tw, 5.0f }, 0.5f, 1, 1, 1, .16f * ca);
        gfx_cor((GfxRect){ bx + bp, yb, tw * (m.epFrac > 1.0f ? 1.0f : m.epFrac), 5.0f }, 0.5f, ar, ag, ab, ca);
      }
    }
    y += bh;
  }

  // SINOPSE, ate tres linhas (A26).
  if (m.sinopse && m.sinopse[0]) {
    int i;
    sinMax = 3; quebrarSinopse(m.sinopse, cw); sinMax = CTXI_SIN_LINHAS;
    y += 14.0f;
    for (i = 0; i < sinCache.n; i++) {
      if (desenhar) {
        TxtLinha t = txt_linha_corta(TXT_ILHA_TEXTO, sinCache.l[i], 243, 242, 239, 255, cw);
        txt_desenhar_alpha(t, cx, y + (float)i * SIN_LEAD, .70f * ca);
      }
    }
    if (sinCache.n) y += (float)sinCache.n * SIN_LEAD - (SIN_LEAD - 24.0f);
  }

  if (m.amigos[0]) { y += 14.0f; y += linhaIcone("aj_users", m.amigos, cx, y, cw, ca, desenhar); }

  // SELOS de estado: o que ja e verdade sobre o titulo nesta conta.
  if (m.salvo || m.visto) {
    float bx = cx;
    y += 14.0f;
    if (m.salvo) { if (desenhar) badge_desenhar(bx, y, i18n("Salvo"), BADGE_REALCE, ca);
                   bx += badge_largura(i18n("Salvo")) + BADGE_GAP; }
    if (m.visto && desenhar) badge_desenhar(bx, y, i18n("Assistido"), BADGE_REALCE, ca);
    y += BADGE_H;
  }
  y += PAD + 4.0f;
  return y - y0;
}

float ctxinfo_altura(const CatItem *ci, const CtxInfoEstado *st, float w) {
  return fazer(ci, st, 0.0f, 0.0f, w, 0.0f, 0.0f, 0);
}

float ctxinfo_desenhar(const CatItem *ci, const CtxInfoEstado *st,
                       float x, float y, float w, float a, float ca) {
  return fazer(ci, st, x, y, w, a, ca, 1);
}

void ctxinfo_texto(const CatItem *ci, const CtxInfoEstado *st, char *dst, size_t cap) {
  Modelo m;
  size_t n;
  int f;
  if (!dst || !cap) return;
  dst[0] = 0;
  if (!ci) return;
  montar(ci, st, &m);
  snprintf(dst, cap, "meta: %s | %s | %s\nnotes:", m.meta, m.genero, m.classif);
  for (f = 0; f < EX_NFONTES; f++)
    if (m.cru[f] > 0) { n = strlen(dst); snprintf(dst + n, cap - n, " %d=%d", f, m.cru[f]); }
  n = strlen(dst);
  snprintf(dst + n, cap - n, "%s\nsynopsis: %.60s\nprogress: %s\nfriends: %s\nschedule: %s\nbadges:%s%s\n",
           m.notasCarregando ? " (loading)" : "", m.sinopse ? m.sinopse : "", m.prog,
           m.amigos, m.agenda, m.salvo ? " saved" : "", m.visto ? " watched" : "");
}

// A VERSAO COMPACTA, para dentro da linha expandida do painel de Salvos: meta +
// classificacao, notas e sinopse em duas linhas. Sem arte (a faixa e de quem
// chama). Devolve a altura. `gap` entre os blocos, `sinN` linhas de sinopse,
// `sombra` 1 = sombra suave sob o texto (sobre foto).
static float compactoN(const CatItem *ci, const CtxInfoEstado *st, float x, float y,
                       float w, float ca, int desenhar, float gap, int sinN, int sombra) {
  Modelo m;
  float y0 = y;
  if (!ci) return 0.0f;
  montar(ci, st, &m);
  { float cl = m.classif[0] ? badge_largura(m.classif) + 12.0f : 0.0f;
    TxtLinha t = txt_linha_corta(TXT_ILHA_META, m.meta, 243, 242, 239, 255, w - cl);
    float h = (float)t.h > BADGE_H ? (float)t.h : BADGE_H;
    if (m.meta[0] || m.classif[0]) {
      if (desenhar) {
        if (sombra) { TxtLinha d = txt_linha_corta(TXT_ILHA_META, m.meta, 0, 0, 0, 255, w - cl);
                      txt_desenhar_alpha(d, x + 1.5f, y + (h - (float)t.h) * 0.5f + 1.5f, .7f * ca); }
        txt_desenhar_alpha(t, x, y + (h - (float)t.h) * 0.5f, (sombra ? .92f : .78f) * ca);
        if (m.classif[0])
          badge_desenhar(x + (m.meta[0] ? (float)t.w + 12.0f : 0.0f), y + (h - BADGE_H) * 0.5f,
                         m.classif, BADGE_NEUTRO, ca);
      }
      y += h + gap;
    } }
  if (m.temNotas) {
    NotasPlano p;
    notasui_planejar(&p, m.cru, w, 0.0f, NULL);
    if (desenhar) notasui_desenhar_linha(&p, x, y + NOTAS_H * 0.5f, ca);
    y += NOTAS_H + gap;
  }
  if (m.sinopse && m.sinopse[0]) {
    int i;
    sinMax = sinN; quebrarSinopse(m.sinopse, w); sinMax = CTXI_SIN_LINHAS;
    for (i = 0; i < sinCache.n; i++) {
      if (desenhar) {
        TxtLinha t = txt_linha_corta(TXT_ILHA_TEXTO, sinCache.l[i], 243, 242, 239, 255, w);
        if (sombra) { TxtLinha d = txt_linha_corta(TXT_ILHA_TEXTO, sinCache.l[i], 0, 0, 0, 255, w);
                      txt_desenhar_alpha(d, x + 1.5f, y + (float)i * SIN_LEAD + 1.5f, .7f * ca); }
        txt_desenhar_alpha(t, x, y + (float)i * SIN_LEAD, (sombra ? .9f : .66f) * ca);
      }
    }
    y += (float)sinCache.n * SIN_LEAD;
  } else if (y > y0) y -= gap;
  return y - y0;
}
float ctxinfo_compacto(const CatItem *ci, const CtxInfoEstado *st, float x, float y,
                       float w, float ca, int desenhar) {
  return compactoN(ci, st, x, y, w, ca, desenhar, 6.0f, 2, 0);
}

// SOBRE A ARTE (cartoes grandes, paisagem): a informacao e uma camada em cima da
// propria foto, de cima para baixo e sem sobreposicao: logo (altura limitada),
// meta com a classificacao, notas, sinopse em 2 linhas (1 se nao couber).
// Escurecimento forte (degrade ate ~.85 nos 65% de baixo + 20% sobre a foto).
#define SOBRE_PAD  24.0f
#define SOBRE_LOGO 56.0f
#define SOBRE_GAP  12.0f
float ctxinfo_sobre_altura(const CatItem *ci, const CtxInfoEstado *st, float w) {
  return SOBRE_PAD + SOBRE_LOGO + SOBRE_GAP +
         compactoN(ci, st, 0, 0, w - 2.0f * SOBRE_PAD, 0, 0, SOBRE_GAP, 2, 1) + SOBRE_PAD;
}
void ctxinfo_sobre_arte(const CatItem *ci, const CtxInfoEstado *st, GfxRect r, float raioPx, float ca) {
  float cw = r.w - 2.0f * SOBRE_PAD, fixo = SOBRE_PAD + SOBRE_LOGO + SOBRE_GAP + SOBRE_PAD, y0;
  int sinN = 2;
  if (ca < 0.01f) return;
  if (fixo + compactoN(ci, st, 0, 0, cw, 0, 0, SOBRE_GAP, 2, 1) > r.h) sinN = 1;
  gfx_cor(r, raioPx / r.h, 0, 0, 0, 0.20f * ca);
  gfx_veu_base(r, raioPx / r.h, 0.65f, 0.85f * ca);
  y0 = r.y + r.h - (fixo + compactoN(ci, st, 0, 0, cw, 0, 0, SOBRE_GAP, sinN, 1));
  if (y0 < r.y) y0 = r.y;
  logotitulo_desenhar(ci, ci->titulo, TXT_ILHA_NOME, r.x + SOBRE_PAD, y0 + SOBRE_PAD, LOGO_W, SOBRE_LOGO, cw, ca);
  compactoN(ci, st, r.x + SOBRE_PAD, y0 + SOBRE_PAD + SOBRE_LOGO + SOBRE_GAP, cw, ca, 1, SOBRE_GAP, sinN, 1);
}
