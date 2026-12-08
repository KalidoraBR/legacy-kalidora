#include "continuar.h"
#include "ajustes.h"
#include "idioma.h"
#include "layout.h"
#include "recomenda.h"
#include "badges.h"
#include "text.h"
#include "anim.h"
#include "revela.h"
#include "proximo.h"
#include "trakt.h"
#include "simkl.h"
#include "cwordem.h"
#include "descoberta.h"
#include "dados.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// A lista de episodios do card terminado. O catalogo so recebe episodios
// quando o titulo e ABERTO (app.c), entao o card do Continuar — uma copia sem
// lista — ficava para sempre no episodio que acabou. So o card TERMINADO pede
// (costuma ser um so), e no maximo uma vez a cada 30 s por titulo: sem meta a
// resposta volta vazia, e pedir a cada quadro so disputaria o fio com o
// detalhe.
//
// UM RELOGIO POR TITULO. Era um so ("ultimo"): com DOIS cards terminados na
// fileira eles se revezavam no "ultimo", o limite de 30 s nunca valia e os
// dois pediam de novo a cada resposta — 47 pedidos em ~7 min no registro
// 25007 (webOS 1.7.4, tt39304754 e tt33044444 alternando).
#define CW_PEDIDOS 8
static void pedirEpisodios(int idx, const char *imdb) {
  static struct { char imdb[64]; time_t quando; } ped[CW_PEDIDOS];
  time_t agora = time(NULL);
  int i, vaga = 0;
  desc_episodios_pendente();
  if (desc_episodios_carregando(idx)) return;
  for (i = 0; i < CW_PEDIDOS; i++) {
    if (!strcmp(ped[i].imdb, imdb)) {
      if (agora - ped[i].quando < 30) return;
      vaga = i;
      break;
    }
    if (ped[i].quando < ped[vaga].quando) vaga = i;   // o mais antigo cede a vaga
  }
  snprintf(ped[vaga].imdb, sizeof ped[vaga].imdb, "%s", imdb);
  ped[vaga].quando = agora;
  printf("[cw] %s terminado sem lista de episodios: pedindo para achar o proximo\n", imdb);
  desc_episodios(idx, 0);
}

// KALIDORA: luminancia (0..255, -1 = nao se sabe) da arte do proximo cartao.
// Arte clara ganha um veu mais forte e mais alto, para o texto branco ler.
static int luzArte = -1;
void continuar_luz(int lum) { luzArte = lum; }

// KALIDORA (dono, 06/12): "O CONTINUAR ASSISTINDO MUDA SOZINHO". Power Rangers
// mostrava T5E17 numa abertura e T5E16 na outra; Arquivo X, T9E15 e T9E14. O
// cartao guarda o episodio TERMINADO e so anuncia o proximo quando a lista de
// episodios do titulo ja esta na memoria; numa abertura em que ela ainda nao
// chegou (ou nao chegou nunca), o cartao voltava para o episodio ja visto.
// Agora cada "terminado -> proximo" calculado fica guardado em disco
// (cw_proximo.txt) e vale enquanto a lista nao estiver carregada.
#define CW_PROX_MAX 48
static struct { char chave[48]; int t, e; char nome[120]; } cwProx[CW_PROX_MAX];
static int nCwProx = -1;
static void cwProxChave(char *dst, size_t tam, const CatItem *ci) {
  char base[64];
  snprintf(base, sizeof base, "%s", ci->imdb);
  { char *dp = strchr(base, ':'); if (dp) *dp = 0; }
  snprintf(dst, tam, "%s|%d|%d", base, ci->temporada, ci->episodio);
}
static void cwProxCarregar(void) {
  char cam[512], linha[256];
  FILE *f;
  nCwProx = 0;
  if (!dados_caminho(cam, sizeof cam, "cw_proximo.txt") || !(f = fopen(cam, "r"))) return;
  while (nCwProx < CW_PROX_MAX && fgets(linha, sizeof linha, f)) {
    char *c1 = strchr(linha, '\t'), *c2, *c3;
    if (!c1) continue; *c1++ = 0;
    if (!(c2 = strchr(c1, '\t'))) continue; *c2++ = 0;
    if (!(c3 = strchr(c2, '\t'))) continue; *c3++ = 0;
    c3[strcspn(c3, "\r\n")] = 0;
    snprintf(cwProx[nCwProx].chave, sizeof cwProx[0].chave, "%s", linha);
    cwProx[nCwProx].t = atoi(c1); cwProx[nCwProx].e = atoi(c2);
    snprintf(cwProx[nCwProx].nome, sizeof cwProx[0].nome, "%s", c3);
    if (cwProx[nCwProx].t > 0 && cwProx[nCwProx].e > 0) nCwProx++;
  }
  fclose(f);
}
static void cwProxGravar(void) {
  static char buf[CW_PROX_MAX * 200];
  size_t n = 0;
  for (int i = 0; i < nCwProx && n < sizeof buf - 200; i++)
    n += (size_t)snprintf(buf + n, sizeof buf - n, "%s\t%d\t%d\t%s\n", cwProx[i].chave,
                          cwProx[i].t, cwProx[i].e, cwProx[i].nome);
  buf[n] = 0;
  dados_gravar_leve("cw_proximo.txt", buf);
}
static int cwProxAchar(const char *chave) {
  if (nCwProx < 0) cwProxCarregar();
  for (int i = 0; i < nCwProx; i++) if (!strcmp(cwProx[i].chave, chave)) return i;
  return -1;
}
static void cwProxLembrar(const CatItem *ci, const ProxSugestao *p) {
  char chave[48];
  int i;
  cwProxChave(chave, sizeof chave, ci);
  i = cwProxAchar(chave);
  if (i >= 0 && cwProx[i].t == p->temporada && cwProx[i].e == p->episodio &&
      !strcmp(cwProx[i].nome, p->nome)) return;   // nada mudou: nao grava
  if (i < 0) {
    if (nCwProx >= CW_PROX_MAX) {   // cheio: sai o mais antigo (o primeiro)
      memmove(&cwProx[0], &cwProx[1], sizeof cwProx[0] * (CW_PROX_MAX - 1));
      nCwProx--;
    }
    i = nCwProx++;
  }
  snprintf(cwProx[i].chave, sizeof cwProx[i].chave, "%s", chave);
  cwProx[i].t = p->temporada; cwProx[i].e = p->episodio;
  snprintf(cwProx[i].nome, sizeof cwProx[i].nome, "%s", p->nome);
  { char *q; for (q = cwProx[i].nome; *q; q++) if (*q == '\t' || *q == '\n' || *q == '\r') *q = ' '; }
  cwProxGravar();
}

int continuar_proximo(const CatItem *ci, CatItem *saida) {
  ProxSugestao prox;
  int idx;
  if (!ci || !saida) return 0;
  idx = cat_indice_titulo(ci->imdb, cat_indice_por_imdb(ci->imdb));
  if (idx >= 0 && !strcmp(ci->tipo, "series") && ci->temporada > 0 &&
      ci->episodio > 0 && ci->progresso >= ajustes_cw_concluido()) {
    if (cat_n_episodios(idx) <= 0) {
      char chave[48];
      int i;
      pedirEpisodios(idx, ci->imdb);
      // Sem a lista ainda: o proximo que ja foi calculado antes (KALIDORA).
      cwProxChave(chave, sizeof chave, ci);
      if ((i = cwProxAchar(chave)) >= 0) {
        *saida = *ci;
        saida->temporada = cwProx[i].t;
        saida->episodio  = cwProx[i].e;
        snprintf(saida->nomeEpisodio, sizeof saida->nomeEpisodio, "%s", cwProx[i].nome);
        saida->sinopseEp[0] = 0;
        saida->restanteMin = 0;
        saida->progresso = 0;
        return 1;
      }
    } else if (prox_seguinte(ci, cat_episodio(idx, 0), cat_n_episodios(idx),
                           ajustes_cw_concluido(),
                           (long long)time(NULL) * 1000LL, &prox)) {
      cwProxLembrar(ci, &prox);
      *saida = *ci;
      saida->temporada = prox.temporada;
      saida->episodio  = prox.episodio;
      snprintf(saida->nomeEpisodio, sizeof saida->nomeEpisodio, "%s", prox.nome);
      saida->sinopseEp[0] = 0;
      saida->restanteMin = 0;
      saida->progresso = 0;
      return 1;
    }
  }
  return 0;
}

// KALIDORA (08/12, A2): sombra leve sob a letra, para o texto branco nao
// sumir em arte clara. A letra NAO cresce (o dono pediu o mesmo tamanho).
static void txtComSombra(TxtLinha l, float x, float y) {
  txt_desenhar_tom(l, x + 1.5f, y + 2.0f, 0.0f, 0.0f, 0.0f, 0.60f);
  txt_desenhar_alpha(l, x, y, 1);
}

void continuar_desenhar(const CatItem *ci, GfxRect r, float raio) {
  CatItem copia;
  if (!ci) return;
  // Episodio ja terminado (ajuste Percentual assistido): o card passa a
  // anunciar o PROXIMO (prox_seguinte, proximo.h). A decisao mora aqui, e nao
  // na home, porque so muda o que este card ESCREVE — nenhuma fileira nova,
  // nenhum poster a mais para decodificar.
  //
  // A copia COM episodios, quando ha (cat_indice_titulo): a do card costuma
  // nao ter lista, e a do detalhe aberto antes tem.
  if (continuar_proximo(ci, &copia)) ci = &copia;

  {
  float esc = r.w / NV_DESTAQUE_W;
  float pad = NV_CW_PAD * esc, largura = r.w - pad * 2;
  // Veu so na base (gfx.h, gfx_veu_base): o nome e o episodio ficam embaixo;
  // o selo de cima tem o proprio fundo.
  //
  // O RAIO E O DA ARTE (#144). Era NV_RAIO_CARD fixo (~13 px neste cartao),
  // enquanto a arte usa o raio de Ajustes: com raio maior os cantos do veu
  // passavam por fora da curva da arte e apareciam como cantos escuros e
  // "cortados" na base do cartao.
  // KALIDORA (08/12, A2): a base fica SEMPRE mais escura atras do texto (o
  // "medio" virou o piso), e a segunda camada entra ja na arte media.
  { float vf = 0.80f, va = 0.93f;
    int luz = luzArte;
    luzArte = -1;
    if (luz >= 150)      { vf = 0.92f; va = 0.97f; }
    gfx_veu_base(r, raio, vf, va);
    if (luz >= 105) gfx_veu_base(r, raio, 0.60f, luz >= 150 ? 0.60f : 0.45f);   // segunda camada so atras do texto
  }

  // Um retangulo compacto, nao uma pilula. Nunca inventar status de estreia.
  if (ci->restanteMin > 0 || (ci->progresso == 0 && (trakt_e_a_seguir(ci->imdb) || simkl_e_a_seguir(ci->imdb) || cwo_conta_a_seguir(ci->imdb)))) {
    char selo[48];
    int h = ci->restanteMin / 60, m = ci->restanteMin % 60;
    // "A SEGUIR" e nao "53min Restantes": o item de progresso 0 e o proximo
    // episodio de uma serie cujo ultimo terminou (issue #66) — ninguem
    // comecou a ve-lo, entao "restantes" seria mentira.
    // O "a seguir" que AINDA NAO FOI AO AR (issue #127) diz quando estreia:
    // "A seguir" nele prometia um episodio que nao ha como tocar. Quem e
    // futuro e a decisao unica da montagem (cwo_e_futuro), a mesma que o poe
    // em "Proximos episodios".
    char quando[32];
    if (ci->progresso == 0 && cwo_e_futuro(ci->imdb) &&
        cwo_data_curta(cwo_estreia(ci->imdb), (long long)time(NULL) * 1000LL,
                       ajustes_idioma(), 0, quando, sizeof quando))
      snprintf(selo, sizeof selo, i18n("Estreia %s"), quando);
    else if (ci->progresso == 0 && (trakt_e_a_seguir(ci->imdb) || simkl_e_a_seguir(ci->imdb) || cwo_conta_a_seguir(ci->imdb)))
      snprintf(selo, sizeof selo, "%s", i18n("A seguir"));
    else if (h && m) snprintf(selo, sizeof selo, i18n("%dh %dmin Restantes"), h, m);
    else if (h) snprintf(selo, sizeof selo, i18n("%dh Restantes"), h);
    else snprintf(selo, sizeof selo, i18n("%dmin Restantes"), m);
    float bw = badge_largura(selo);
    if (bw <= largura)
      badge_desenhar(r.x + r.w - pad - bw, r.y + pad, selo,
                     BADGE_NEUTRO, 1.0f);
  }

  // O selo do IMDb, no CANTO INFERIOR DIREITO (issue #87): o card ja tinha a
  // nota no CatItem — quem nao a lia era o enfeite do Trakt — e a fileira e o
  // unico lugar da home onde ela nao aparecia. O desenho e o mesmo selo da
  // aba Salvos (rec_selo_imdb), pela base da linha do titulo e com o mesmo
  // `pad` lateral do badge de "restam". A largura dele e medida ANTES do
  // texto e sai da pista das linhas, que encurtam em vez de passar por baixo.
  float seloLarg = 0.0f;
  if (ci->nota > 0 && ajustes_notas_home())
    seloLarg = badge_imdb_largura(ci->nota);
  // Quando o selo existe as linhas de texto perdem seloLarg + uma folga de
  // 16*esc — e o preco ja sai na largura, porque rec_selo_imdb ancora pela
  // esquerda e so devolve a medida depois de desenhar.
  float livre = largura - (seloLarg > 0 ? seloLarg + 16.0f * esc : 0.0f);
  if (livre < 40.0f) livre = 40.0f;   // texto sempre ganha um minimo de pista

  float base = r.y + r.h - 30*esc;
  int serie = !strcmp(ci->tipo, "series") && ci->temporada > 0 && ci->episodio > 0;
  char chEp[64];
  desc_chave_ep(ci, chEp, sizeof chEp);   // KALIDORA: o episodio do cartao, nao o id
  const char *nomeEp = desc_nome_ep(chEp);   // TMDB no idioma escolhido
  if (!nomeEp[0] || desc_nome_episodio_generico(nomeEp, ci->episodio)) nomeEp = ci->nomeEpisodio;
  if (serie && nomeEp[0]) {
    TxtLinha ep = txt_linha_corta(TXT_CW_META, nomeEp, 230, 232, 238, 255, livre);
    base -= ep.h;
    txtComSombra(ep, r.x + pad, base);
    base -= 4*esc;
  }
  if (seloLarg > 0)
    badge_imdb(r.x + r.w - pad - seloLarg, base - BADGE_H, ci->nota, 0, 1.0f);
  TxtLinha titulo = txt_linha_corta(TXT_CW_TITULO, ci->titulo, 247, 248, 250, 255, livre);
  base -= titulo.h;
  txtComSombra(titulo, r.x + pad, base);
  if (serie) {
    // Sem sigla "T1:E2": quem ve o card nao sabe o que T e E querem dizer.
    // Sao duas chaves prontas da tabela ("Temporada %d", "Episodio %d")
    // compostas aqui — em ingles sai "Season 1 · Episode 2".
    char tmpT[24], tmpE[24], te[64];
    snprintf(tmpT, sizeof tmpT, i18n("Temporada %d"), ci->temporada);
    snprintf(tmpE, sizeof tmpE, i18n("Episódio %d"), ci->episodio);
    snprintf(te, sizeof te, "%s · %s", tmpT, tmpE);
    TxtLinha ep = txt_linha(TXT_CW_META, te, 230, 232, 238, 255);
    txtComSombra(ep, r.x + pad, base - ep.h - 4*esc);
  }

  // Linha fina, recuada da moldura. A parte vazia nao vira uma faixa cinza.
  // A barra ANDA do valor que mostrava ate o novo (revela.h): na volta do
  // player o card cresce ate onde a pessoa parou, em vez de saltar.
  // O zero tambem e registrado: o "a seguir" que comeca a ser visto cresce
  // do nada ate o valor novo.
  float prog = revela_progresso(ci->imdb, ci->temporada, ci->episodio,
                                (float)ci->progresso, SDL_GetTicks());
  if (ci->progresso > 0) {
    float h = NV_CW_BAR_H * esc;
    float preenchido = largura * anim_clamp(prog / 100.f, 0, 1);
    if (preenchido < h) preenchido = h;
    GfxRect barra = {r.x + pad, r.y + r.h - NV_CW_BAR_BOTTOM*esc - h, preenchido, h};
    gfx_cor(barra, .5f, .96f, .965f, .98f, .98f);
  }
  }
}
