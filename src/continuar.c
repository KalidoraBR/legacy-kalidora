#include "continuar.h"
#include "nlui.h"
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
#include <limits.h>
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
  // KALIDORA (12/12): espera a vez em vez de cancelar o pedido no ar (ver
  // cwRestamPedir).
  if (desc_episodios_ocupado()) return;
  for (i = 0; i < CW_PEDIDOS; i++) {
    if (!strcmp(ped[i].imdb, imdb)) {
      // KALIDORA (12/12): 5 min entre repeticoes (era 30 s). A cada video
      // fechado as mesmas ~5 series pediam a lista de novo; a primeira vez
      // continua imediata.
      if (agora - ped[i].quando < 300) return;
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
      // Sem a lista ainda: o proximo que ja foi calculado antes (KALIDORA).
      // KALIDORA (12/12): com ele guardado nao precisa pedir a lista de novo
      // (o seguinte de um episodio terminado nao muda); so pede quem ainda
      // nao tem o proximo conhecido.
      cwProxChave(chave, sizeof chave, ci);
      if ((i = cwProxAchar(chave)) < 0) pedirEpisodios(idx, ci->imdb);
      if (i >= 0) {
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

// KALIDORA (Lista 4, R5): episodios que faltam para terminar a serie.
// Conta so temporada > 0 (sem especiais) e so o que ja foi ao ar (sem data
// conta como exibido, como em cwordem). O episodio do card entra quando ainda
// nao foi comecado ("A seguir"); comecado e parado no meio, nao entra.
// A conta fica guardada por titulo: a lista de episodios nem sempre esta na
// memoria quando o card e desenhado. Sem lista e sem conta guardada, pede a
// lista (no maximo uma vez a cada 10 min por titulo) e nao mostra nada.
#define CW_RESTAM_N 48
static struct { char imdb[64]; time_t quando; } cwRestamPed[CW_RESTAM_N];
static int cwRestamPedProx;
// KALIDORA (12/12): UM DE CADA VEZ. desc_episodios busca uma serie por vez e
// cada pedido novo CANCELA o anterior. Com a fileira na tela todos os cards
// pediam no mesmo quadro: so o ultimo chegava, e os outros ficavam 10 min sem
// tentar (a contagem faltava em varios cards). Agora pede pelo
// desc_episodios_precarregar, que recusa (-1) enquanto outro pedido esta no
// ar; o relogio de 10 min so conta quando o pedido SAIU. De quebra o card nao
// cancela mais a lista da serie que a pessoa abriu.
static void cwRestamPedir(int idx, const char *imdb) {
  time_t agora = time(NULL);
  int i, achou = -1;
  if (idx < 0 || desc_episodios_carregando(idx)) return;
  for (i = 0; i < CW_RESTAM_N; i++)
    if (!strcmp(cwRestamPed[i].imdb, imdb)) {
      if (agora - cwRestamPed[i].quando < 600) return;
      achou = i;
      break;
    }
  if (desc_episodios_precarregar(idx) < 0) return;   // outro na vez: tenta no proximo quadro
  printf("[cw] restam: pedindo episodios de %s\n", imdb); fflush(stdout);
  if (achou < 0) {
    achou = cwRestamPedProx; cwRestamPedProx = (cwRestamPedProx + 1) % CW_RESTAM_N;
    snprintf(cwRestamPed[achou].imdb, sizeof cwRestamPed[achou].imdb, "%s", imdb);
  }
  cwRestamPed[achou].quando = agora;
}
// KALIDORA (12/12, dono): "ao voltar para a Home o numero nao atualiza".
// A conta era guardada so para o episodio exato do card; depois de assistir
// uma sequencia o card vai para outro episodio, a lista de episodios ja saiu
// da memoria (a Home refaz o catalogo) e o pedido ficava preso nos 10 min:
// sem numero ou atrasado. Agora guarda o MAPA da serie (temporada, episodio e
// estreia de cada um) e conta de qualquer ponto na hora, sem esperar a lista.
// O mapa se renova sozinho quando a lista volta, ou a cada 6 h.
#define CW_MAPA_EPS 1500
#define CW_MAPA_RENOVA 21600
static struct {
  char imdb[64]; int n, nLista; time_t quando;
  unsigned short t[CW_MAPA_EPS], e[CW_MAPA_EPS];
  int min[CW_MAPA_EPS];   // estreia em minutos desde 1970; INT_MIN = sem data
} cwMapa[CW_RESTAM_N];
static int cwMapaProx;
static int cwMapaAchar(const char *imdb) {
  for (int k = 0; k < CW_RESTAM_N; k++) if (cwMapa[k].n > 0 && !strcmp(cwMapa[k].imdb, imdb)) return k;
  return -1;
}
// Copia a lista para o mapa so quando ela mudou de tamanho ou o mapa e velho.
static int cwMapaGuardar(const char *imdb, int idx, int n) {
  int k = cwMapaAchar(imdb), i, m = 0;
  time_t agora = time(NULL);
  // KALIDORA (18/12, Digimon): a primeira lista que chega e a do Cinemeta (so a
  // temporada 1, 54 ep.); a do add-on (104) vem segundos depois. Lista de outro
  // tamanho entra na hora, sem esperar o minuto.
  if (k >= 0 && agora - cwMapa[k].quando < 60 && cwMapa[k].nLista == n) return k;
  if (k < 0) { k = cwMapaProx; cwMapaProx = (cwMapaProx + 1) % CW_RESTAM_N; }
  for (i = 0; i < n && m < CW_MAPA_EPS; i++) {
    const CatEp *ep = cat_episodio(idx, i);
    long long d;
    if (!ep || ep->temporada <= 0 || ep->temporada > 65535 || ep->episodio <= 0 || ep->episodio > 65535) continue;
    d = prox_episodio_data_ms(ep);
    cwMapa[k].t[m] = (unsigned short)ep->temporada; cwMapa[k].e[m] = (unsigned short)ep->episodio;
    cwMapa[k].min[m] = d == PROX_SEM_DATA ? INT_MIN : (int)(d / 60000LL);
    m++;
  }
  snprintf(cwMapa[k].imdb, sizeof cwMapa[k].imdb, "%s", imdb);
  cwMapa[k].n = m; cwMapa[k].nLista = n; cwMapa[k].quando = agora;
  return m > 0 ? k : -1;
}
// Devolve quantos faltam (-1 = ainda nao se sabe) e, em *lanc, a estreia do
// episodio do card (PROX_SEM_DATA se nao se sabe). Conta so PARA FRENTE: o que
// vem depois do card (e o proprio card no "A seguir"); episodios pulados atras
// nao entram.
static int cwRestantes(const CatItem *ci, int seguir, long long *lanc) {
  int idx, n, i, total = 0, k;
  long long agora = (long long)time(NULL) * 1000LL;
  *lanc = PROX_SEM_DATA;
  char id[64];
  // Anime do AIOMetadata/Kitsu chega com tipo "anime" (ou vazio), nao "series":
  // so filme fica de fora. A temporada/episodio do card e que dizem se e serie.
  if (!ci || !strcmp(ci->tipo, "movie") || ci->temporada <= 0 || ci->episodio <= 0) return -1;
  // KALIDORA (13/12, log da TV): o card do Trakt pode vir com o episodio no id
  // ("tt0434665:1:337", o Bleach). Com o sufixo a serie nunca era achada no
  // catalogo e o numero nao aparecia. Conta sempre pelo id do TITULO.
  snprintf(id, sizeof id, "%s", ci->imdb);
  if (id[0] == 't' && id[1] == 't') { char *dp = strchr(id, ':'); if (dp) *dp = 0; }
  idx = cat_indice_titulo(id, cat_indice_por_imdb(id));
  if (idx < 0 && strcmp(id, ci->imdb)) idx = cat_indice_titulo(ci->imdb, cat_indice_por_imdb(ci->imdb));
  n = idx >= 0 ? cat_n_episodios(idx) : 0;
  k = n > 0 ? cwMapaGuardar(id, idx, n) : cwMapaAchar(id);
  if (k < 0) { cwRestamPedir(idx, id); return -1; }
  if (n <= 0 && time(NULL) - cwMapa[k].quando >= CW_MAPA_RENOVA) cwRestamPedir(idx, id);
  // KALIDORA (Lista 5, B15: King-Ohger 26 em vez de 22): o TMDB lista uma
  // "temporada 2" com 4 episodios SEM DATA, que nunca foram ao ar. Quando a
  // serie tem datas, episodio sem data nao conta como lancado. Lista toda sem
  // data (add-on que nao manda datas) continua contando tudo, como antes.
  int temDatas = 0;
  for (i = 0; i < cwMapa[k].n; i++) if (cwMapa[k].min[i] != INT_MIN) { temDatas = 1; break; }
  // NUMERACAO CORRIDA (13/12, Bleach "T1E336" do Trakt contra a lista do
  // add-on em 16 temporadas): o episodio do card nao existe na lista e passa do
  // fim da temporada dele. Ai conta pela POSICAO: o N-esimo episodio da serie
  // (temporada 1 em diante, na ordem da lista) e o do card.
  // KALIDORA (18/12, Digimon T2): temporada do card que a lista nem tem (lista
  // curta do Cinemeta) nao e "0 restantes", e "ainda nao sei". Pede de novo.
  { int maxT = 0;
    for (i = 0; i < cwMapa[k].n; i++) if (cwMapa[k].t[i] > maxT) maxT = cwMapa[k].t[i];
    if (ci->temporada > 1 && ci->temporada > maxT) {
      static char avisado[64];
      if (strcmp(avisado, id)) {
        snprintf(avisado, sizeof avisado, "%s", id);
        printf("[cw] restam %s T%dE%d: temporada fora da lista (%d ep., ate T%d); esperando a lista completa\n",
               id, ci->temporada, ci->episodio, cwMapa[k].n, maxT);
        fflush(stdout);
      }
      cwRestamPedir(idx, id);
      return -1;
    } }
  { int existe = 0, maxNaTemp = 0;
    for (i = 0; i < cwMapa[k].n; i++)
      if (cwMapa[k].t[i] == ci->temporada) {
        if (cwMapa[k].e[i] == ci->episodio) { existe = 1; break; }
        if (cwMapa[k].e[i] > maxNaTemp) maxNaTemp = cwMapa[k].e[i];
      }
    if (!existe && ci->temporada == 1 && ci->episodio > maxNaTemp) {
      int pos = 0;
      for (i = 0; i < cwMapa[k].n; i++) {
        long long d = cwMapa[k].min[i] == INT_MIN ? PROX_SEM_DATA : (long long)cwMapa[k].min[i] * 60000LL;
        if (cwMapa[k].t[i] <= 0) continue;
        pos++;
        if (pos == ci->episodio) { *lanc = d; if (seguir) total++; continue; }
        if (d != PROX_SEM_DATA && d > agora) continue;
        if (d == PROX_SEM_DATA && temDatas) continue;
        if (pos > ci->episodio) total++;
      }
      goto contado;
    } }
  for (i = 0; i < cwMapa[k].n; i++) {
    int t = cwMapa[k].t[i], e = cwMapa[k].e[i];
    long long d = cwMapa[k].min[i] == INT_MIN ? PROX_SEM_DATA : (long long)cwMapa[k].min[i] * 60000LL;
    if (t == ci->temporada && e == ci->episodio) {
      *lanc = d;
      if (seguir) total++;
      continue;
    }
    if (d != PROX_SEM_DATA && d > agora) continue;   // ainda nao foi ao ar
    if (d == PROX_SEM_DATA && temDatas) continue;     // sem data numa serie com datas: nao lancado
    if (t > ci->temporada || (t == ci->temporada && e > ci->episodio)) total++;
  }
contado:
  // Diagnostico: uma linha por card quando a conta muda (logcat "[cw] restam").
  { static struct { char id[64]; int t, e, n, total; } vis[CW_RESTAM_N]; static int prox;
    int j, ja = -1;
    for (j = 0; j < CW_RESTAM_N; j++) if (!strcmp(vis[j].id, id)) { ja = j; break; }
    if (ja < 0 || vis[ja].t != ci->temporada || vis[ja].e != ci->episodio ||
        vis[ja].n != cwMapa[k].n || vis[ja].total != total) {
      if (ja < 0) { ja = prox; prox = (prox + 1) % CW_RESTAM_N; }
      snprintf(vis[ja].id, sizeof vis[ja].id, "%s", id);
      vis[ja].t = ci->temporada; vis[ja].e = ci->episodio; vis[ja].n = cwMapa[k].n; vis[ja].total = total;
      printf("[cw] restam %s (%s) T%dE%d: %d de %d no mapa\n", id, ci->tipo, ci->temporada, ci->episodio,
             total, cwMapa[k].n);
      fflush(stdout);
    } }
  return total;
}
// Quadradinho (R5) e etiqueta roxa (R6): mesma altura e letra do selo.
// KALIDORA (18/12, dono: "muito miudinho pra tela"): os selos do card de
// Continuar assistindo (contagem, A seguir, Restantes, Novo episodio, Nova
// temporada) usam letra 25 (TXT_BODY) e altura 36, em vez de 21/28 do selo
// comum (badges.c), que continua igual nas outras telas.
#define CW_SELO_TXT TXT_BODY
#define CW_SELO_H   36.0f
static float cwQuadro(float x, float y, const char *texto, float r, float g, float b, float fa) {
  TxtLinha l = txt_linha(CW_SELO_TXT, texto, 245, 245, 248, 255);
  float w = (float)l.w + 20.0f;
  if (w < CW_SELO_H) w = CW_SELO_H;
  gfx_cor((GfxRect){ x, y, w, CW_SELO_H }, 0.25f, r, g, b, fa);
  txt_desenhar_alpha(l, x + (w - (float)l.w) * 0.5f, y + (CW_SELO_H - (float)l.h) * 0.5f, 1.0f);
  return w;
}
static float cwQuadroLargura(const char *texto) {
  TxtLinha l = txt_linha(CW_SELO_TXT, texto, 245, 245, 248, 255);
  float w = (float)l.w + 20.0f;
  return w < CW_SELO_H ? CW_SELO_H : w;
}
// O selo neutro ("A seguir", "25min Restantes", "Estreia ...") no tamanho
// novo: mesmas cores do BADGE_NEUTRO (badges.c), pilula.
static float cwSeloLargura(const char *texto) {
  TxtLinha l = txt_linha(CW_SELO_TXT, texto, 0, 0, 0, 255);
  return (float)l.w + 28.0f;
}
static void cwSelo(float x, float y, const char *texto) {
  TxtLinha l = txt_linha(CW_SELO_TXT, texto, 235, 235, 235, 255);
  gfx_cor((GfxRect){ x, y, (float)l.w + 28.0f, CW_SELO_H }, 0.5f, 0.10f, 0.11f, 0.13f, 0.85f);
  txt_desenhar_alpha(l, x + 14.0f, y + (CW_SELO_H - (float)l.h) * 0.5f, 1.0f);
}
// KALIDORA (Lista 4, R6): o roxo da nota do A19 (detail.c).
#define CW_ROXO_R 0.42f
#define CW_ROXO_G 0.36f
#define CW_ROXO_B 0.93f
#define CW_NOVO_MS (7LL * 24 * 3600 * 1000)

void continuar_desenhar(const CatItem *ci, GfxRect r, float raio) {
  CatItem copia;
  int convertido = 0;
  if (!ci) return;
  // Episodio ja terminado (ajuste Percentual assistido): o card passa a
  // anunciar o PROXIMO (prox_seguinte, proximo.h). A decisao mora aqui, e nao
  // na home, porque so muda o que este card ESCREVE — nenhuma fileira nova,
  // nenhum poster a mais para decodificar.
  //
  // A copia COM episodios, quando ha (cat_indice_titulo): a do card costuma
  // nao ter lista, e a do detalhe aberto antes tem.
  if (continuar_proximo(ci, &copia)) { ci = &copia; convertido = 1; }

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

  // KALIDORA (Lista 4, R5/R6): quantos faltam e se o "A seguir" e lancamento.
  int seguir = ci->progresso == 0 && (convertido || trakt_e_a_seguir(ci->imdb) ||
               simkl_e_a_seguir(ci->imdb) || cwo_conta_a_seguir(ci->imdb));
  long long lanc = PROX_SEM_DATA, agoraMs = (long long)time(NULL) * 1000LL;
  int restam = cwRestantes(ci, seguir, &lanc);
  float seloX = r.x + r.w - pad;   // onde comeca o selo da direita (R5 nao invade)
  if (lanc == PROX_SEM_DATA && seguir) lanc = cwo_estreia(ci->imdb) == CWO_SEM_DATA ? PROX_SEM_DATA : cwo_estreia(ci->imdb);
  if (seguir && lanc != PROX_SEM_DATA && lanc <= agoraMs && agoraMs - lanc <= CW_NOVO_MS) {
    // "Novo episodio"/"Nova temporada" no lugar do "A seguir": a serie estava
    // em dia (o proximo e o recem-lancado) e some ao assistir ou em 7 dias.
    const char *rot = ci->episodio == 1 ? i18n("Nova temporada") : i18n("Novo epis\xc3\xb3" "dio");
    float bw = cwQuadroLargura(rot);
    if (bw <= largura) {
      seloX = r.x + r.w - pad - bw;
      { if (nlui_ativo()) cwQuadro(seloX, r.y + pad, rot, NLUI_BARRA_R, NLUI_BARRA_G, NLUI_BARRA_B, 1.0f);
        else cwQuadro(seloX, r.y + pad, rot, CW_ROXO_R, CW_ROXO_G, CW_ROXO_B, 0.95f); }
    }
  } else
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
    float bw = cwSeloLargura(selo);
    if (bw <= largura) {
      seloX = r.x + r.w - pad - bw;
      cwSelo(seloX, r.y + pad, selo);
    }
  }
  if (restam > 0) {
    char num[16];
    snprintf(num, sizeof num, "%d", restam);
    if (r.x + pad + cwQuadroLargura(num) + BADGE_GAP <= seloX)
      cwQuadro(r.x + pad, r.y + pad, num, 0.10f, 0.11f, 0.13f, 0.85f);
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
    if (nlui_ativo())
      nlui_barra((GfxRect){ r.x + pad, r.y + r.h - NV_CW_BAR_BOTTOM*esc - h, largura, h }, prog, 0.0f, 1.0f);
    else {
    GfxRect barra = {r.x + pad, r.y + r.h - NV_CW_BAR_BOTTOM*esc - h, preenchido, h};
    gfx_cor(barra, .5f, .96f, .965f, .98f, .98f);
    }
  }
  }
}
