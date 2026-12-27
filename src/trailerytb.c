// Ver trailerytb.h.
#include "trailerytb.h"
#include "ajustes.h"
#include "extras.h"
#include "js.h"
#include "rede.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define N_IDS 12
#define URL_MAX_YTB 2400
#define CFG_VALE_S (3 * 3600)
#define PAUSA_S 900
#define FALHA_VALE_S 600

typedef struct { char id[16], url[URL_MAX_YTB]; int emVoo, respondeu; long vence; unsigned uso; } Entrada;
static Entrada ids[N_IDS];
static unsigned relogio;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t fila = PTHREAD_MUTEX_INITIALIZER;   // um pedido por vez
static long pausaAte;
static char chave[64], visitante[1024];
static long cfgEm;

// Os dois clientes que devolvem o HLS pronto, na ordem do Nuvio.
typedef struct { const char *nome, *num, *versao, *agente, *extra; } Cliente;
static const Cliente CLIENTES[] = {
  { "VISIONOS", "101", "1.02",
    "Mozilla/5.0 (Macintosh; Intel Mac OS X 15_7_3) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/26.0 Safari/605.1.15",
    "\"deviceMake\":\"Apple\",\"deviceModel\":\"RealityDevice17,1\",\"osName\":\"visionOS\",\"osVersion\":\"26.5.23O471\"" },
  { "IOS", "5", "20.10.1",
    "com.google.ios.youtube/20.10.1 (iPhone16,2; U; CPU iOS 17_4 like Mac OS X)",
    "\"deviceModel\":\"iPhone16,2\",\"osName\":\"iPhone\",\"osVersion\":\"17.4.0.21E219\",\"platform\":\"MOBILE\"" },
};

static int idValido(const char *id) {
  return id && strlen(id) == 11 &&
    strspn(id, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") == 11;
}
static Entrada *achar(const char *id) {
  int i;
  for (i = 0; i < N_IDS; i++) if (!strcmp(ids[i].id, id)) return &ids[i];
  return NULL;
}
static int valida(const Entrada *e) { return e->respondeu && e->vence > (long)time(NULL); }

// `"NOME":"valor"` em qualquer lugar do HTML.
static void doHtml(const char *html, const char *nome, char *dst, size_t tam) {
  char alvo[40];
  const char *p;
  dst[0] = 0;
  snprintf(alvo, sizeof alvo, "\"%s\":\"", nome);
  if (html && (p = strstr(html, alvo))) js_cadeia(p + strlen(alvo) - 1, dst, tam);
}

// Chave e visitante da pagina comum. 0 = o YouTube recusou.
static int configurar(int denovo) {
  static const char *const CABS[] = { "Accept-Language: en-US,en;q=0.9",
    "User-Agent: Mozilla/5.0 (Linux; Android 12; Android TV) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/133.0.0.0 Safari/537.36", NULL };
  char *h;
  int st = 0;
  if (!denovo && chave[0] && (long)time(NULL) - cfgEm < CFG_VALE_S) return 1;
  h = rede_baixar_st("https://www.youtube.com/watch?v=dQw4w9WgXcQ&hl=en", 15, CABS, &st);
  if (st == 429) { free(h); return 0; }
  doHtml(h, "INNERTUBE_API_KEY", chave, sizeof chave);
  doHtml(h, "VISITOR_DATA", visitante, sizeof visitante);
  free(h);
  cfgEm = (long)time(NULL);
  return chave[0] && visitante[0];
}

// 1 achou (dst), 0 sem trailer, -1 recusado: parar por um tempo, -2 login (config velha).
static int perguntar(const char *id, const Cliente *c, char *dst, size_t tam) {
  char url[200], corpo[900], cv[1100], ca[260], cn[60], cr[60], sit[32] = "", razao[160] = "";
  const char *cabs[9];
  const char *p;
  char *r;
  int st = 0, n = 0;
  snprintf(url, sizeof url, "https://www.youtube.com/youtubei/v1/player?key=%s", chave);
  snprintf(corpo, sizeof corpo,
    "{\"videoId\":\"%s\",\"contentCheckOk\":true,\"racyCheckOk\":true,\"context\":{\"client\":{"
    "\"clientName\":\"%s\",\"clientVersion\":\"%s\",%s,\"hl\":\"en\",\"gl\":\"US\"}},"
    "\"playbackContext\":{\"contentPlaybackContext\":{\"html5Preference\":\"HTML5_PREF_WANTS\"}}}",
    id, c->nome, c->versao, c->extra);
  snprintf(cv, sizeof cv, "X-Goog-Visitor-Id: %s", visitante);
  snprintf(ca, sizeof ca, "User-Agent: %s", c->agente);
  snprintf(cn, sizeof cn, "X-YouTube-Client-Name: %s", c->num);
  snprintf(cr, sizeof cr, "X-YouTube-Client-Version: %s", c->versao);
  cabs[n++] = "Content-Type: application/json"; cabs[n++] = "Origin: https://www.youtube.com";
  cabs[n++] = "Accept-Language: en-US,en;q=0.9";
  cabs[n++] = ca; cabs[n++] = cn; cabs[n++] = cr; cabs[n++] = cv; cabs[n] = NULL;
  r = rede_postar_st(url, 15, cabs, corpo, &st);
  if (st == 429) { free(r); return -1; }
  if (!r) return 0;
  dst[0] = 0;
  if ((p = strstr(r, "\"playabilityStatus\""))) {
    js_texto(p, NULL, "status", sit, sizeof sit);
    if (!strcmp(sit, "LOGIN_REQUIRED")) js_texto(p, NULL, "reason", razao, sizeof razao);
  }
  if (!strcmp(sit, "LOGIN_REQUIRED")) {
    int robo = strstr(razao, "bot") != NULL, idade = strstr(razao, "age") != NULL;
    free(r);
    return robo ? -1 : idade ? 0 : -2;
  }
  if ((p = strstr(r, "\"hlsManifestUrl\""))) js_texto(p, NULL, "hlsManifestUrl", dst, tam);
  free(r);
  return !strncmp(dst, "https://", 8);
}

static int resolver(const char *id, char *dst, size_t tam) {
  int denovo, i, r = 0;
  for (denovo = 0; denovo < 2; denovo++) {
    int login = 0;
    if (!configurar(denovo)) return -1;
    for (i = 0; i < (int)(sizeof CLIENTES / sizeof *CLIENTES); i++) {
      r = perguntar(id, &CLIENTES[i], dst, tam);
      if (r == 1 || r == -1) return r;
      if (r == -2) login++;
    }
    if (!login) return 0;
  }
  return 0;
}

static void *buscar(void *arg) {
  char id[16], url[URL_MAX_YTB] = "", lng[8] = "";
  int r = -1;
  long agora, vence;
  Entrada *e;
  snprintf(id, sizeof id, "%s", (const char *)arg);
  free(arg);
  pthread_mutex_lock(&fila);
  if ((long)time(NULL) >= pausaAte) r = resolver(id, url, sizeof url - 32);
  agora = (long)time(NULL);
  if (r == -1 && agora >= pausaAte) pausaAte = agora + PAUSA_S;
  pthread_mutex_unlock(&fila);
  vence = agora + FALHA_VALE_S;
  if (r == 1) {
    const char *x = strstr(url, "/expire/");
    long v = x ? atol(x + 8) - 1800 : 0;
    vence = v > agora && v < agora + CFG_VALE_S ? v : agora + CFG_VALE_S;
    extras_trailer_audio_iso(lng);
    snprintf(url + strlen(url), sizeof url - strlen(url), "#nvtrailer=%s,%d", lng, ajustes_trailer_qualidade());
  } else url[0] = 0;
  printf("[trailer] youtube %s: %s\n", id, r == 1 ? "pronto" : r == 0 ? "sem video" : "recusado, pausa");
  fflush(stdout);
  pthread_mutex_lock(&trava);
  if ((e = achar(id))) {
    e->emVoo = 0; e->respondeu = 1; e->vence = vence;
    snprintf(e->url, sizeof e->url, "%s", url);
  }
  pthread_mutex_unlock(&trava);
  return NULL;
}

void trailerytb_pedir(const char *id) {
  Entrada *e;
  pthread_t f;
  char *arg;
  int i;
  if (!idValido(id)) return;
  pthread_mutex_lock(&trava);
  e = achar(id);
  if (e && (e->emVoo || valida(e))) { e->uso = ++relogio; pthread_mutex_unlock(&trava); return; }
  if (!e) {
    for (i = 0; i < N_IDS; i++) if (!ids[i].emVoo && (!e || ids[i].uso < e->uso)) e = &ids[i];
    if (!e) { pthread_mutex_unlock(&trava); return; }
    memset(e, 0, sizeof *e);
    snprintf(e->id, sizeof e->id, "%s", id);
  }
  e->uso = ++relogio; e->respondeu = 0; e->url[0] = 0;
  arg = strdup(id);
  e->emVoo = arg && pthread_create(&f, NULL, buscar, arg) == 0;
  if (e->emVoo) pthread_detach(f);
  else { free(arg); e->respondeu = 1; e->vence = (long)time(NULL) + 30; }
  pthread_mutex_unlock(&trava);
}

const char *trailerytb_url(const char *id) {
  static char saida[URL_MAX_YTB];   // so o fio da tela chama
  Entrada *e;
  int ok;
  if (!idValido(id)) return NULL;
  pthread_mutex_lock(&trava);
  e = achar(id);
  ok = e && valida(e) && e->url[0];
  if (ok) snprintf(saida, sizeof saida, "%s", e->url);
  pthread_mutex_unlock(&trava);
  return ok ? saida : NULL;
}

int trailerytb_respondeu(const char *id) {
  Entrada *e;
  int r;
  if (!idValido(id)) return 1;
  pthread_mutex_lock(&trava);
  e = achar(id);
  r = e && valida(e);
  pthread_mutex_unlock(&trava);
  return r;
}

void trailerytb_falhou(const char *id) {
  Entrada *e;
  if (!idValido(id)) return;
  pthread_mutex_lock(&trava);
  if ((e = achar(id))) { e->url[0] = 0; e->respondeu = 1; e->vence = (long)time(NULL) + FALHA_VALE_S; }
  pthread_mutex_unlock(&trava);
}
