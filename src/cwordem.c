#include "cwordem.h"
#include "idiomacod.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int cwo_futuro(const CwoItem *it, long long agoraMs) {
  return it && it->aSeguir && it->estreiaMs != CWO_SEM_DATA && it->estreiaMs > agoraMs;
}

int cwo_ordenar(const CwoItem *v, int n, int modo, long long agoraMs, int *perm) {
  int i, w = 0, principal;
  if (!v || !perm || n <= 0) return 0;
  // Default preserves last-watched order across paused and next-up items.
  if (modo == CWO_PADRAO) {
    for (i = 0; i < n; i++) perm[i] = i;
    return n;
  }
  // KALIDORA (11/12): como nos streamings, o que ja foi ao ar fica na ordem do
  // ultimo assistido, MISTURANDO em andamento e "a seguir": quem acabou um
  // episodio agora ve o proximo em primeiro, e nao atras de uma serie pausada
  // ha dias. So os futuros (ainda nao foram ao ar) vao para o fim.
  for (i = 0; i < n; i++) if (!cwo_futuro(&v[i], agoraMs)) perm[w++] = i;
  principal = w;
  if (modo != CWO_PADRAO)
    for (i = 0; i < n; i++) if (cwo_futuro(&v[i], agoraMs)) perm[w++] = i;
  return principal;
}

void cwo_corte(int principal, int nFut, int max, int *nPrincipal, int *nFuturos) {
  int reserva, mp, mf;
  if (principal < 0) principal = 0;
  if (nFut < 0) nFut = 0;
  if (max < 0) max = 0;
  reserva = max / 3 > 0 ? max / 3 : 1;
  if (reserva > nFut) reserva = nFut;
  if (reserva > max) reserva = max;
  mp = principal < max - reserva ? principal : max - reserva;
  mf = nFut < max - mp ? nFut : max - mp;
  if (nPrincipal) *nPrincipal = mp;
  if (nFuturos) *nFuturos = mf;
}

// --- Datas de estreia --------------------------------------------------------
// 200: a fileira tem ate 40 itens por fonte (3 fontes = 120) e o Trakt guarda
// ate 64 "a seguir" (TK_ULT_MAX). Cheia, a mais velha e sobrescrita em roda.
#define CWO_EST_MAX 200
static struct { char id[40]; long long ms; } est[CWO_EST_MAX];
static int nEst, proxEst;
static pthread_mutex_t estTrava = PTHREAD_MUTEX_INITIALIZER;

void cwo_marcar_estreia(const char *id, long long ms) {
  int i;
  if (!id || !id[0]) return;
  pthread_mutex_lock(&estTrava);
  for (i = 0; i < nEst; i++)
    if (!strcmp(est[i].id, id)) { est[i].ms = ms; pthread_mutex_unlock(&estTrava); return; }
  i = nEst < CWO_EST_MAX ? nEst++ : proxEst;
  proxEst = (i + 1) % CWO_EST_MAX;
  snprintf(est[i].id, sizeof est[i].id, "%s", id);
  est[i].ms = ms;
  pthread_mutex_unlock(&estTrava);
}

long long cwo_estreia(const char *id) {
  long long ms = CWO_SEM_DATA;
  int i;
  if (!id || !id[0]) return ms;
  pthread_mutex_lock(&estTrava);
  for (i = 0; i < nEst; i++)
    if (!strcmp(est[i].id, id)) { ms = est[i].ms; break; }
  pthread_mutex_unlock(&estTrava);
  return ms;
}

// --- Fileira de futuros ------------------------------------------------------
// Teto da fileira (CONT_MAX / CW_TETO). cwo_corte com 0 pausados devolve ate
// max futuros; a tabela tem de caber todos, senão os ultimos ficam em
// "Continuar assistindo" e nunca viram "Proximos episodios".
#define CWO_FUT_MAX CWO_FILEIRA_MAX
_Static_assert(CWO_FUT_MAX >= 40 && CWO_FUT_MAX == CWO_FILEIRA_MAX,
               "futuros publicados cabem na fileira");
static char fut[CWO_FUT_MAX][64];
static int nFut;
static pthread_mutex_t futTrava = PTHREAD_MUTEX_INITIALIZER;

static unsigned futRev;

void cwo_publicar_futuros(const char *const *ids, int n) {
  static char novo[CWO_FUT_MAX][64];
  int i, nNovo = 0;
  for (i = 0; ids && i < n && nNovo < CWO_FUT_MAX; i++)
    if (ids[i] && ids[i][0]) snprintf(novo[nNovo++], sizeof novo[0], "%s", ids[i]);
  pthread_mutex_lock(&futTrava);
  if (nNovo != nFut || memcmp(novo, fut, sizeof fut[0] * (size_t)nNovo)) {
    memcpy(fut, novo, sizeof fut[0] * (size_t)nNovo);
    nFut = nNovo;
    futRev++;
  }
  pthread_mutex_unlock(&futTrava);
}

unsigned cwo_revisao(void) {
  unsigned r;
  pthread_mutex_lock(&futTrava);
  r = futRev;
  pthread_mutex_unlock(&futTrava);
  return r;
}

int cwo_e_futuro(const char *id) {
  int i, sim = 0;
  if (!id || !id[0]) return 0;
  pthread_mutex_lock(&futTrava);
  for (i = 0; i < nFut && !sim; i++) sim = !strcmp(fut[i], id);
  pthread_mutex_unlock(&futTrava);
  return sim;
}

// --- Rotulo da estreia -------------------------------------------------------
int cwo_data_curta(long long estreiaMs, long long agoraMs, int idioma, int maiusc,
                   char *dst, size_t cap) {
  struct tm e, a;
  time_t te, ta;
  // 16: o mes em cirilico ocupa 2 bytes por letra, e a caixa alta mantem o tamanho.
  char mes[16];
  if (!dst || cap < 1) return 0;
  dst[0] = 0;
  if (estreiaMs == CWO_SEM_DATA) return 0;
  // Pelo calendario UTC, como o `released` do Cinemeta (ver agenda.h, ponto
  // 3): o fuso de uma TV nem sempre esta certo, e com ele a estreia andaria
  // um dia de aparelho para aparelho.
  te = (time_t)(estreiaMs / 1000LL);
  ta = (time_t)(agoraMs / 1000LL);
  if (!gmtime_r(&te, &e) || !gmtime_r(&ta, &a)) return 0;
  if (e.tm_mon < 0 || e.tm_mon > 11) return 0;
  snprintf(mes, sizeof mes, "%s", idioma_mes_curto(idioma, e.tm_mon));
  if (maiusc) { char cx[16]; idioma_maiusc_em(idioma, cx, sizeof cx, mes); snprintf(mes, sizeof mes, "%s", cx); }
  // O ano so quando nao e o corrente, como as datas curtas de noticias.c. A
  // ORDEM (dia mes, mes dia, ano primeiro) e do idioma: ver idioma_data_curta.
  idioma_data_curta(idioma, e.tm_mday, mes,
                    e.tm_year != a.tm_year ? e.tm_year + 1900 : 0, dst, cap);
  return 1;
}

// --- "A seguir" da conta -----------------------------------------------------
// PROX_MAX_BUSCAS (24) e o teto de sementes por rodada; 32 da folga.
#define CWO_CONTA_MAX 32
static char conta[CWO_CONTA_MAX][40];
static int nConta;
static pthread_mutex_t contaTrava = PTHREAD_MUTEX_INITIALIZER;

void cwo_conta_definir(const char *const *ids, int n) {
  int i;
  pthread_mutex_lock(&contaTrava);
  nConta = 0;
  for (i = 0; ids && i < n && nConta < CWO_CONTA_MAX; i++)
    if (ids[i] && ids[i][0]) snprintf(conta[nConta++], sizeof conta[0], "%s", ids[i]);
  pthread_mutex_unlock(&contaTrava);
}

// KALIDORA: "a seguir" da conta oficial do Nuvio (nuviosync.c).
static char nuvio[CWO_CONTA_MAX][40];
static int nNuvio;
void cwo_nuvio_definir(const char *const *ids, int n) {
  int i;
  pthread_mutex_lock(&contaTrava);
  nNuvio = 0;
  for (i = 0; ids && i < n && nNuvio < CWO_CONTA_MAX; i++)
    if (ids[i] && ids[i][0]) snprintf(nuvio[nNuvio++], sizeof nuvio[0], "%s", ids[i]);
  pthread_mutex_unlock(&contaTrava);
}

// Os "a seguir" que a DESMARCACAO moveu (descoberta.c, ajustarASeguir): o id
// novo ("tt:2:7") nao esta na lista do Trakt/Simkl/conta, que falam do episodio
// do remoto. Entram aqui e contam como "a seguir" para todo mundo que pergunta.
static char ajust[CWO_CONTA_MAX][40];
static int nAjust;

void cwo_ajustados_definir(const char *const *ids, int n) {
  int i;
  pthread_mutex_lock(&contaTrava);
  nAjust = 0;
  for (i = 0; ids && i < n && nAjust < CWO_CONTA_MAX; i++)
    if (ids[i] && ids[i][0]) snprintf(ajust[nAjust++], sizeof ajust[0], "%s", ids[i]);
  pthread_mutex_unlock(&contaTrava);
}

int cwo_conta_a_seguir(const char *id) {
  int i, sim = 0;
  if (!id || !id[0]) return 0;
  pthread_mutex_lock(&contaTrava);
  for (i = 0; i < nConta && !sim; i++) sim = !strcmp(conta[i], id);
  for (i = 0; i < nAjust && !sim; i++) sim = !strcmp(ajust[i], id);
  for (i = 0; i < nNuvio && !sim; i++) sim = !strcmp(nuvio[i], id);
  pthread_mutex_unlock(&contaTrava);
  return sim;
}

void cwo_conta_trocar(const char *velho, const char *novo) {
  int i;
  if (!velho || !novo || !novo[0]) return;
  pthread_mutex_lock(&contaTrava);
  for (i = 0; i < nConta; i++)
    if (!strcmp(conta[i], velho)) { snprintf(conta[i], sizeof conta[0], "%s", novo); break; }
  for (i = 0; i < nNuvio; i++)
    if (!strcmp(nuvio[i], velho)) { snprintf(nuvio[i], sizeof nuvio[0], "%s", novo); break; }
  pthread_mutex_unlock(&contaTrava);
}

int cwo_virada_aceita(long long estreiaMs, long long agoraMs) {
  const long long DIA = 24LL * 60LL * 60LL * 1000LL;
  long long hoje;
  if (estreiaMs == CWO_SEM_DATA) return 0;
  if (estreiaMs <= agoraMs) return 1;
  // Dia da estreia menos o dia de hoje, os dois no calendario UTC.
  hoje = agoraMs - (agoraMs % DIA);
  return (estreiaMs - hoje) / DIA <= 7;
}

// --- LANCAMENTO EM 1o (ver cwordem.h) ----------------------------------------
#define LANC_ARQ   "cw-lancamentos.txt"
#define LANC_MAX   160
#define LANC_DIA   (24LL * 60LL * 60LL * 1000LL)
#define LANC_VALE  (60 * LANC_DIA)
#define LANC_LEMBRA (90 * LANC_DIA)
#define LANC_INICIO (3 * LANC_DIA)   // na 1a vez, so o que saiu ha pouco sobe
#define LANC_DESDE "desde"
typedef struct { int perfil; char id[40]; long long ms; } Lanc;
static Lanc lanc[LANC_MAX];
static int nLanc;
static char lancPend[CWO_FILEIRA_MAX][40];
static int nLancPend, lancPerfil;
static long long lancMaiorVisto;
static unsigned lancDesdeTick, lancUltTick;
static int (*lancGravar)(const char *, const char *);
static pthread_mutex_t lancTrava = PTHREAD_MUTEX_INITIALIZER;

static Lanc *lancAchar(int perfil, const char *id) {
  int i;
  for (i = 0; i < nLanc; i++)
    if (lanc[i].perfil == perfil && !strcmp(lanc[i].id, id)) return &lanc[i];
  return NULL;
}
static void lancPor(int perfil, const char *id, long long ms) {
  Lanc *l = lancAchar(perfil, id);
  int i;
  if (!l && nLanc < LANC_MAX) l = &lanc[nLanc++];
  if (!l) {   // cheia: sai o carimbo mais velho, nunca o "desde"
    for (i = 0; i < nLanc; i++)
      if (strcmp(lanc[i].id, LANC_DESDE) && (!l || lanc[i].ms < l->ms)) l = &lanc[i];
    if (!l) return;
  }
  l->perfil = perfil;
  snprintf(l->id, sizeof l->id, "%s", id);
  l->ms = ms;
}
static void lancSalvar(void) {
  char *b = malloc((size_t)nLanc * 80 + 1);
  size_t u = 0;
  int i;
  if (!b) return;
  b[0] = 0;
  for (i = 0; i < nLanc; i++)
    u += (size_t)sprintf(b + u, "%d %s %lld\n", lanc[i].perfil, lanc[i].id, lanc[i].ms);
  lancGravar(LANC_ARQ, b);
  free(b);
}

void cwo_lanc_disco(char *(*ler)(const char *), int (*gravar)(const char *, const char *)) {
  char *b = ler ? ler(LANC_ARQ) : NULL, *p;
  pthread_mutex_lock(&lancTrava);
  nLanc = nLancPend = 0;
  lancGravar = gravar;
  for (p = b; p && *p && nLanc < LANC_MAX; ) {
    Lanc l;
    if (sscanf(p, "%d %39s %lld", &l.perfil, l.id, &l.ms) == 3 && l.ms > 0) lanc[nLanc++] = l;
    p = strchr(p, '\n');
    if (p) p++;
  }
  pthread_mutex_unlock(&lancTrava);
  free(b);
}

long long cwo_lanc_posicao(int perfil, const char *id, long long estreiaMs,
                           long long vistoMs, long long agoraMs) {
  const char *p = id ? strchr(id, ':') : NULL;
  long long r = vistoMs, desde;
  Lanc *l;
  int t = 0, e = 0;
  if (!p || sscanf(p, ":%d:%d", &t, &e) != 2 || e <= 0 || (t == 1 && e == 1)) return vistoMs;
  if (estreiaMs == CWO_SEM_DATA || vistoMs <= 0 || estreiaMs > agoraMs ||
      estreiaMs <= vistoMs || agoraMs - estreiaMs > LANC_VALE) return vistoMs;
  pthread_mutex_lock(&lancTrava);
  if (lancGravar) {
    if ((l = lancAchar(perfil, id)) != NULL) r = l->ms > vistoMs ? l->ms : vistoMs;
    else {
      l = lancAchar(perfil, LANC_DESDE);
      desde = l ? l->ms : agoraMs;
      r = estreiaMs < desde - LANC_INICIO ? estreiaMs : CWO_LANC_TOPO;
    }
  }
  pthread_mutex_unlock(&lancTrava);
  return r;
}

void cwo_lanc_publicar(int perfil, const char *const *ids, int n, long long maiorVistoMs,
                       long long agoraMs) {
  int i, mudou = 0;
  pthread_mutex_lock(&lancTrava);
  if (lancGravar) {
    if (n > CWO_FILEIRA_MAX) n = CWO_FILEIRA_MAX;
    mudou = n != nLancPend || perfil != lancPerfil;
    for (i = 0; i < n; i++) {
      if (!mudou && strcmp(lancPend[i], ids[i])) mudou = 1;
      snprintf(lancPend[i], sizeof lancPend[i], "%s", ids[i]);
    }
    nLancPend = n;
    lancPerfil = perfil;
    lancMaiorVisto = maiorVistoMs;
    if (mudou) lancDesdeTick = lancUltTick = 0;
    if (!lancAchar(perfil, LANC_DESDE)) { lancPor(perfil, LANC_DESDE, agoraMs); lancSalvar(); }
  }
  pthread_mutex_unlock(&lancTrava);
}

void cwo_lanc_na_tela(const char *id, unsigned tick, long long agoraMs) {
  long long carimbo = 0;
  int i;
  if (!nLancPend || !id) return;   // leitura sem trava: no pior caso, um quadro depois
  pthread_mutex_lock(&lancTrava);
  for (i = 0; i < nLancPend && strcmp(lancPend[i], id); i++) { }
  if (i < nLancPend && lancGravar) {
    if (!tick) tick = 1;
    // Parou de aparecer (outra tela por cima): a conta recomeca.
    if (!lancDesdeTick || tick - lancUltTick > 500u) lancDesdeTick = tick;
    lancUltTick = tick;
    if (tick - lancDesdeTick >= 2000u) {
      // Sem nada assistido desde os ultimos lancamentos, os novos entram junto
      // com eles, e ai quem decide e a data de estreia: o mais novo na frente.
      for (i = 0; i < nLanc; i++)
        if (lanc[i].perfil == lancPerfil && strcmp(lanc[i].id, LANC_DESDE) && lanc[i].ms > carimbo)
          carimbo = lanc[i].ms;
      if (carimbo <= lancMaiorVisto)
        carimbo = agoraMs > lancMaiorVisto ? agoraMs : lancMaiorVisto + 1;
      for (i = 0; i < nLanc; ) {   // esquece os antigos
        if (strcmp(lanc[i].id, LANC_DESDE) && agoraMs - lanc[i].ms > LANC_LEMBRA) lanc[i] = lanc[--nLanc];
        else i++;
      }
      for (i = 0; i < nLancPend; i++) lancPor(lancPerfil, lancPend[i], carimbo);
      printf("[home] %d lancamento(s) visto(s) em 1o no Continuar assistindo\n", nLancPend);
      fflush(stdout);
      nLancPend = 0;
      lancDesdeTick = lancUltTick = 0;
      lancSalvar();
    }
  }
  pthread_mutex_unlock(&lancTrava);
}
