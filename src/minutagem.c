// Marcar minutagem no player e mandar ao Banco de Minutagens. Ver minutagem.h.
#include "minutagem.h"
#ifndef MINUTAGEM_TESTE
#include "dados.h"
#include "rede.h"
#endif
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MT_ARQ "minutagem.txt"
#define MT_URL_MAX 600

// --- o episodio e as marcas (so a thread do app mexe) -----------------------
static char epImdb[64], epSerie[160];
static long epTmdb;
static int epTT, epTE, epT = -1, epE = -1;
static double marca[MT_N] = { -1, -1, -1, -1, -1, -1 };
static int enviadoOk;   // as marcas atuais ja chegaram ao banco

// --- o link (arquivo por aparelho) ------------------------------------------
static char url[MT_URL_MAX];
static int urlLida;

// --- o envio (fio de fundo) -------------------------------------------------
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int fioVivo, resultado, resultadoGeracao;
static unsigned geracao;   // muda a cada troca de episodio ou de marca

static void zerarMarcas(void) {
  int i;
  for (i = 0; i < MT_N; i++) marca[i] = -1.0;
  enviadoOk = 0;
  geracao++;
}

void minutagem_episodio(const char *imdb, long tmdb, int tt, int te, int t, int e,
                        const char *serie) {
  if (!imdb) imdb = "";
  if (strcmp(epImdb, imdb) || t != epT || e != epE) {
    snprintf(epImdb, sizeof epImdb, "%s", imdb);
    epT = t; epE = e;
    epTmdb = 0; epTT = epTE = 0;
    epSerie[0] = 0;
    zerarMarcas();
  }
  // O TMDB do episodio e o nome podem chegar DEPOIS (fio de episodios): so
  // completam, nunca apagam o que ja se sabia.
  if (tmdb > 0) { epTmdb = tmdb; if (tt >= 0 && te > 0) { epTT = tt; epTE = te; } }
  if (serie && *serie) snprintf(epSerie, sizeof epSerie, "%s", serie);
}

double minutagem_valor(int campo) {
  if (campo < 0 || campo >= MT_N) return -1.0;
  return marca[campo];
}

void minutagem_marcar(int campo, double seg) {
  if (campo < 0 || campo >= MT_N || !isfinite(seg)) return;
  if (seg < 0.0) seg = 0.0;
  marca[campo] = floor(seg + 0.5);   // o banco guarda MM:SS: segundo inteiro
  enviadoOk = 0;
  geracao++;
}

void minutagem_apagar(int campo) {
  if (campo < 0 || campo >= MT_N || marca[campo] < 0.0) return;
  marca[campo] = -1.0;
  enviadoOk = 0;
  geracao++;
}

void minutagem_limpar(void) { zerarMarcas(); }

int minutagem_qtd(void) {
  int i, n = 0;
  for (i = 0; i < MT_N; i++) if (marca[i] >= 0.0) n++;
  return n;
}

int minutagem_enviado(void) { return enviadoOk; }

// --- link ---------------------------------------------------------------
static void carregar(void) {
#ifndef MINUTAGEM_TESTE
  char *t = dados_ler(MT_ARQ);
  url[0] = 0;
  if (t) {
    size_t i = 0;
    while (t[i] == ' ' || t[i] == '\t' || t[i] == '\n' || t[i] == '\r') i++;
    snprintf(url, sizeof url, "%s", t + i);
    url[strcspn(url, " \t\n\r")] = 0;
    free(t);
  }
#endif
  urlLida = 1;
}

const char *minutagem_url(void) {
  if (!urlLida) carregar();
  return url;
}

int minutagem_definir_url(const char *u) {
  size_t i = 0;
  char nova[MT_URL_MAX] = "";
  while (u && (u[i] == ' ' || u[i] == '\t')) i++;
  if (u && u[i] && strncmp(u + i, "https://", 8) && strncmp(u + i, "http://", 7)) return 0;
  if (u && u[i]) snprintf(nova, sizeof nova, "%s", u + i);
  nova[strcspn(nova, " \t\n\r")] = 0;
  snprintf(url, sizeof url, "%s", nova);
  urlLida = 1;
#ifndef MINUTAGEM_TESTE
  if (nova[0]) dados_gravar(MT_ARQ, nova);
  else dados_apagar(MT_ARQ);
#endif
  return 1;
}

// --- envio ----------------------------------------------------------------
// Percent-encoding do RFC 3986: so letras, digitos e -._~ passam.
static int codificar(char *dst, size_t n, const char *s) {
  static const char hex[] = "0123456789ABCDEF";
  size_t k = 0;
  for (; s && *s; s++) {
    unsigned char c = (unsigned char)*s;
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
        c == '-' || c == '.' || c == '_' || c == '~') {
      if (k + 1 >= n) return 0;
      dst[k++] = (char)c;
    } else {
      if (k + 3 >= n) return 0;
      dst[k++] = '%'; dst[k++] = hex[c >> 4]; dst[k++] = hex[c & 15];
    }
  }
  if (k >= n) return 0;
  dst[k] = 0;
  return 1;
}

static const char *const NOMES[MT_N] = { "ai", "af", "ri", "rf", "ei", "ef" };

int minutagem_montar_url(char *dst, size_t n, const char *base, double durSeg) {
  char imdb[200], serie[500];
  int k, i;
  if (!dst || !n || !base || !*base) return 0;
  if (!codificar(imdb, sizeof imdb, epImdb) || !codificar(serie, sizeof serie, epSerie)) return 0;
  k = snprintf(dst, n, "%s%saction=receber_do_player&origem=Legacy&imdb=%s&serie=%s&t=%d&e=%d",
               base, strchr(base, '?') ? "&" : "?", imdb, serie, epT, epE);
  if (k < 0 || (size_t)k >= n) return 0;
  if (epTmdb > 0) {
    k += snprintf(dst + k, n - (size_t)k, "&tmdb=%ld", epTmdb);
    if (epTE > 0) k += snprintf(dst + k, n - (size_t)k, "&tt=%d&te=%d", epTT, epTE);
  }
  for (i = 0; i < MT_N && (size_t)k < n; i++)
    if (marca[i] >= 0.0) k += snprintf(dst + k, n - (size_t)k, "&%s=%.0f", NOMES[i], marca[i]);
  if ((size_t)k < n && durSeg > 0.0 && isfinite(durSeg))
    k += snprintf(dst + k, n - (size_t)k, "&dur=%.0f", floor(durSeg));
  return (size_t)k < n;
}

typedef struct { char *url; unsigned geracao; } MtPedido;

#ifndef MINUTAGEM_TESTE
static void *fioFn(void *u) {
  MtPedido *p = (MtPedido *)u;
  int st = 0, ok;
  // GET e nao POST: o App da Web do Google responde com um redirecionamento
  // para script.googleusercontent.com, e so o GET segue ate a resposta JSON —
  // e e nela que o script diz se gravou ("success":true).
  char *corpo = rede_baixar_st(p->url, 30, NULL, &st);
  ok = corpo && st >= 200 && st < 300 && strstr(corpo, "\"success\":true") != NULL;
  printf("[minutagem] envio ao banco: HTTP %d, %s\n", st, ok ? "gravado" : "recusado");
  if (!ok && corpo) {
    // O erro do proprio script (sem o endereco, que leva o link do dono).
    const char *er = strstr(corpo, "\"error\"");
    if (er) printf("[minutagem] resposta: %.160s\n", er);
  }
  fflush(stdout);
  free(corpo);
  pthread_mutex_lock(&trava);
  resultado = ok ? MT_RES_OK : MT_RES_FALHOU;
  resultadoGeracao = (int)p->geracao;
  fioVivo = 0;
  pthread_mutex_unlock(&trava);
  free(p->url);
  free(p);
  return NULL;
}
#endif

int minutagem_enviar(double durSeg) {
  char *u;
  MtPedido *p;
  const char *base = minutagem_url();
  if (!base[0]) return -1;
  if (!minutagem_qtd()) return -2;
  pthread_mutex_lock(&trava);
  if (fioVivo) { pthread_mutex_unlock(&trava); return 0; }
  pthread_mutex_unlock(&trava);
  u = (char *)malloc(MT_URL_MAX + 1200);
  p = (MtPedido *)malloc(sizeof *p);
  if (!u || !p || !minutagem_montar_url(u, MT_URL_MAX + 1200, base, durSeg)) {
    free(u); free(p);
    return 0;
  }
  p->url = u;
  p->geracao = geracao;
#ifdef MINUTAGEM_TESTE
  free(u); free(p);
  return 1;
#else
  {
    pthread_t fio;
    pthread_mutex_lock(&trava);
    fioVivo = 1;
    resultado = MT_RES_NADA;
    pthread_mutex_unlock(&trava);
    if (pthread_create(&fio, NULL, fioFn, p) == 0) pthread_detach(fio);
    else {
      pthread_mutex_lock(&trava);
      fioVivo = 0;
      resultado = MT_RES_FALHOU;
      pthread_mutex_unlock(&trava);
      free(u); free(p);
    }
  }
  return 1;
#endif
}

int minutagem_enviando(void) {
  int v;
  pthread_mutex_lock(&trava);
  v = fioVivo;
  pthread_mutex_unlock(&trava);
  return v;
}

int minutagem_resultado(void) {
  int r, g;
  pthread_mutex_lock(&trava);
  r = resultado; g = resultadoGeracao;
  resultado = MT_RES_NADA;
  pthread_mutex_unlock(&trava);
  // So conta como "ja enviado" se ninguem mexeu nas marcas durante o envio.
  if (r == MT_RES_OK && (unsigned)g == geracao) enviadoOk = 1;
  return r;
}
