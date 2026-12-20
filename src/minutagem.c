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
#define MT_FIXAS_MAX 600
#define MT_ENV_ARQ "minutagem-enviadas.txt"
#define MT_ENV_MAX 400

// --- o episodio e as marcas (so a thread do app mexe) -----------------------
static char epImdb[64], epSerie[160];
static long epTmdb;
static int epTT, epTE, epT = -1, epE = -1;
static double marca[MT_N] = { -1, -1, -1, -1, -1, -1 };
static int calc[MT_N];          // 1 = saiu da minutagem fixa, nao do OK
static int nao[MT_TRECHOS];     // "nao possui"
static int enviadoOk;   // as marcas atuais ja chegaram ao banco

// O episodio que saiu (para "copiar do anterior").
static char antImdb[64];
static int antT = -1, antE = -1, antTem;
static double antMarca[MT_N];
static int antNao[MT_TRECHOS];

// --- o link (arquivo por aparelho) ------------------------------------------
static char url[MT_URL_MAX];
static int urlLida;

// --- o envio (fio de fundo) -------------------------------------------------
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int fioVivo, resultado, resultadoGeracao;
static unsigned geracao;   // muda a cada troca de episodio ou de marca

// --- minutagem fixa por serie (fio de fundo enche, a thread do app le) -------
typedef struct { char tmdb[24], imdb[24]; double fixa[MT_TRECHOS]; } MtFixa;
static MtFixa fixas[MT_FIXAS_MAX];
static int nFixas;
static int fixasEstado;   // 0 = nao pedida, 1 = buscando, 2 = chegou, 3 = falhou
static int fixasNovas;    // chegaram depois de marcar: completar o que ja existe

static void mudou(void) { enviadoOk = 0; geracao++; }
static void completar(int campo);

static void zerarMarcas(void) {
  int i;
  for (i = 0; i < MT_N; i++) { marca[i] = -1.0; calc[i] = 0; }
  for (i = 0; i < MT_TRECHOS; i++) nao[i] = 0;
  mudou();
}

int minutagem_qtd(void) {
  int i, n = 0;
  for (i = 0; i < MT_N; i++) if (marca[i] >= 0.0) n++;
  for (i = 0; i < MT_TRECHOS; i++) if (nao[i]) n++;
  return n;
}

void minutagem_episodio(const char *imdb, long tmdb, int tt, int te, int t, int e,
                        const char *serie) {
  if (!imdb) imdb = "";
  if (strcmp(epImdb, imdb) || t != epT || e != epE) {
    // O que foi marcado no episodio que sai fica para o "copiar do anterior".
    if (epImdb[0] && minutagem_qtd() > 0) {
      snprintf(antImdb, sizeof antImdb, "%s", epImdb);
      antT = epT; antE = epE; antTem = 1;
      memcpy(antMarca, marca, sizeof marca);
      memcpy(antNao, nao, sizeof nao);
    }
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
  { int novas, i;
    pthread_mutex_lock(&trava);
    novas = fixasNovas; fixasNovas = 0;
    pthread_mutex_unlock(&trava);
    if (novas) for (i = 0; i < MT_N; i++) completar(i); }
}

double minutagem_valor(int campo) {
  if (campo < 0 || campo >= MT_N) return -1.0;
  return marca[campo];
}

int minutagem_calculado(int campo) {
  return campo >= 0 && campo < MT_N && marca[campo] >= 0.0 && calc[campo];
}

// Com a fixa da serie, completa o outro lado do trecho de `campo` (se vazio
// ou ja calculado).
static void completar(int campo) {
  int outro = campo ^ 1;
  double f = minutagem_fixa(campo / 2), v;
  if (f <= 0.0 || marca[campo] < 0.0 || calc[campo]) return;
  if (marca[outro] >= 0.0 && !calc[outro]) return;
  v = (campo & 1) ? marca[campo] - f : marca[campo] + f;
  if (v < 0.0) return;
  marca[outro] = v;
  calc[outro] = 1;
}

void minutagem_marcar(int campo, double seg) {
  if (campo < 0 || campo >= MT_N || !isfinite(seg)) return;
  if (seg < 0.0) seg = 0.0;
  marca[campo] = floor(seg + 0.5);   // o banco guarda MM:SS: segundo inteiro
  calc[campo] = 0;
  nao[campo / 2] = 0;
  completar(campo);
  mudou();
}

void minutagem_ajustar(int campo, double delta) {
  double v;
  if (campo < 0 || campo >= MT_N || marca[campo] < 0.0 || !isfinite(delta)) return;
  v = floor(marca[campo] + delta + 0.5);
  if (v < 0.0) v = 0.0;
  if (v == marca[campo]) return;
  marca[campo] = v;
  calc[campo] = 0;
  completar(campo);   // o fim calculado acompanha
  mudou();
}

void minutagem_apagar(int campo) {
  if (campo < 0 || campo >= MT_N || marca[campo] < 0.0) return;
  marca[campo] = -1.0;
  calc[campo] = 0;
  // O outro lado que so existia por causa deste vai junto.
  if (calc[campo ^ 1]) { marca[campo ^ 1] = -1.0; calc[campo ^ 1] = 0; }
  mudou();
}

void minutagem_limpar(void) { zerarMarcas(); }

int minutagem_nao_possui(int trecho) {
  return trecho >= 0 && trecho < MT_TRECHOS && nao[trecho];
}

void minutagem_definir_nao_possui(int trecho, int sim) {
  if (trecho < 0 || trecho >= MT_TRECHOS || nao[trecho] == !!sim) return;
  nao[trecho] = !!sim;
  if (sim) {
    marca[trecho * 2] = marca[trecho * 2 + 1] = -1.0;
    calc[trecho * 2] = calc[trecho * 2 + 1] = 0;
  }
  mudou();
}

int minutagem_invertido(int trecho) {
  double i, f;
  if (trecho < 0 || trecho >= MT_TRECHOS) return 0;
  i = marca[trecho * 2]; f = marca[trecho * 2 + 1];
  return i >= 0.0 && f >= 0.0 && f < i;
}

int minutagem_enviado(void) { return enviadoOk; }

int minutagem_tem_anterior(int *t, int *e) {
  if (!antTem || !epImdb[0] || strcmp(antImdb, epImdb) || (antT == epT && antE == epE)) return 0;
  if (t) *t = antT;
  if (e) *e = antE;
  return 1;
}

void minutagem_copiar_anterior(void) {
  int i;
  if (!minutagem_tem_anterior(NULL, NULL)) return;
  for (i = 0; i < MT_N; i++) { marca[i] = antMarca[i]; calc[i] = 0; }
  for (i = 0; i < MT_TRECHOS; i++) nao[i] = antNao[i];
  mudou();
}

// --- minutagem fixa ----------------------------------------------------------
double minutagem_texto_seg(const char *s) {
  int p[3], n = 0;
  if (!s) return -1.0;
  while (*s == ' ' || *s == '\'') s++;
  while (n < 3) {
    int v = 0, dig = 0;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; dig++; if (v > 100000) return -1.0; }
    if (!dig) return -1.0;
    p[n++] = v;
    if (*s != ':') break;
    s++;
  }
  while (*s == ' ') s++;
  if (*s || n < 2) return -1.0;
  if (n == 2) return p[1] < 60 ? p[0] * 60.0 + p[1] : -1.0;
  // A planilha as vezes devolve "01:30:00" (MM:SS:00, ver normalizeTimingText).
  if (p[2] == 0) return p[1] < 60 ? p[0] * 60.0 + p[1] : -1.0;
  return p[1] < 60 && p[2] < 60 ? p[0] * 3600.0 + p[1] * 60.0 + p[2] : -1.0;
}

// Pula uma string JSON comecando em `s` (aspas). Devolve o fim (depois das aspas).
static const char *pularString(const char *s) {
  s++;
  while (*s && *s != '"') { if (*s == '\\' && s[1]) s++; s++; }
  return *s ? s + 1 : s;
}

// O objeto {...} em `s`: devolve o fim (depois do '}'), ou NULL.
static const char *fimObjeto(const char *s) {
  int prof = 0;
  for (; *s; s++) {
    if (*s == '"') { s = pularString(s) - 1; continue; }
    if (*s == '{') prof++;
    else if (*s == '}' && --prof == 0) return s + 1;
  }
  return NULL;
}

// O valor de "chave" dentro de [ini, fim): texto (sem aspas) ou numero.
static int campoTexto(const char *ini, const char *fim, const char *chave, char *dst, size_t n) {
  char pad[40];
  size_t lp, k = 0;
  const char *s;
  snprintf(pad, sizeof pad, "\"%s\"", chave);
  lp = strlen(pad);
  dst[0] = 0;
  for (s = ini; s + lp <= fim; s++) {
    if (*s == '"' && !strncmp(s, pad, lp)) {
      s += lp;
      while (s < fim && (*s == ' ' || *s == '\n' || *s == '\r' || *s == '\t')) s++;
      if (s >= fim || *s != ':') continue;
      s++;
      while (s < fim && (*s == ' ' || *s == '\n' || *s == '\r' || *s == '\t')) s++;
      if (s < fim && *s == '"') {
        s++;
        while (s < fim && *s != '"' && k + 1 < n) { if (*s == '\\' && s + 1 < fim) s++; dst[k++] = *s++; }
      } else {
        while (s < fim && *s != ',' && *s != '}' && *s != ' ' && k + 1 < n) dst[k++] = *s++;
      }
      dst[k] = 0;
      return 1;
    } else if (*s == '"') s = pularString(s) - 1;
  }
  return 0;
}

// Os objetos da lista "chave": [ {...}, ... ]; chama fn em cada um.
static void cadaObjeto(const char *json, const char *chave,
                       void (*fn)(const char *ini, const char *fim)) {
  char pad[40];
  const char *s;
  snprintf(pad, sizeof pad, "\"%s\"", chave);
  s = strstr(json, pad);
  if (!s) return;
  s = strchr(s + strlen(pad), '[');
  if (!s) return;
  s++;
  for (;;) {
    const char *f;
    while (*s == ' ' || *s == ',' || *s == '\n' || *s == '\r' || *s == '\t') s++;
    if (*s != '{') return;
    f = fimObjeto(s);
    if (!f) return;
    fn(s, f);
    s = f;
  }
}

static MtFixa *fixaDe(const char *tmdb) {
  int i;
  for (i = 0; i < nFixas; i++) if (!strcmp(fixas[i].tmdb, tmdb)) return &fixas[i];
  return NULL;
}

static void lerFixa(const char *ini, const char *fim) {
  char tmdb[24], v[40];
  static const char *const nomes[MT_TRECHOS] = { "opening", "recap", "ending" };
  MtFixa *f;
  int i, alguma = 0;
  double d[MT_TRECHOS];
  if (!campoTexto(ini, fim, "tmdbId", tmdb, sizeof tmdb) || !tmdb[0]) return;
  for (i = 0; i < MT_TRECHOS; i++) {
    d[i] = campoTexto(ini, fim, nomes[i], v, sizeof v) ? minutagem_texto_seg(v) : -1.0;
    if (d[i] > 0.0) alguma = 1;
  }
  if (!alguma) return;
  f = fixaDe(tmdb);
  if (!f) {
    if (nFixas >= MT_FIXAS_MAX) return;
    f = &fixas[nFixas++];
    memset(f, 0, sizeof *f);
    snprintf(f->tmdb, sizeof f->tmdb, "%s", tmdb);
  }
  for (i = 0; i < MT_TRECHOS; i++) f->fixa[i] = d[i];
}

static void lerSerie(const char *ini, const char *fim) {
  char tmdb[24], imdb[24];
  MtFixa *f;
  if (!campoTexto(ini, fim, "tmdbId", tmdb, sizeof tmdb) ||
      !campoTexto(ini, fim, "imdbId", imdb, sizeof imdb)) return;
  f = fixaDe(tmdb);
  if (f) snprintf(f->imdb, sizeof f->imdb, "%s", imdb);
}

int minutagem_fixas_ler(const char *json) {
  if (!json || !strstr(json, "\"success\":true")) return -1;
  pthread_mutex_lock(&trava);
  nFixas = 0;
  cadaObjeto(json, "fixedTimings", lerFixa);
  cadaObjeto(json, "series", lerSerie);   // para achar tambem pelo imdb
  fixasEstado = 2;
  fixasNovas = 1;
  pthread_mutex_unlock(&trava);
  return nFixas;
}

double minutagem_fixa(int trecho) {
  char tmdb[24];
  double r = -1.0;
  int i;
  if (trecho < 0 || trecho >= MT_TRECHOS) return -1.0;
  snprintf(tmdb, sizeof tmdb, "%ld", epTmdb);
  pthread_mutex_lock(&trava);
  for (i = 0; i < nFixas; i++)
    if ((epTmdb > 0 && !strcmp(fixas[i].tmdb, tmdb)) ||
        (epImdb[0] && fixas[i].imdb[0] && !strcmp(fixas[i].imdb, epImdb))) {
      r = fixas[i].fixa[trecho];
      break;
    }
  pthread_mutex_unlock(&trava);
  return r;
}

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
  pthread_mutex_lock(&trava);
  if (fixasEstado != 1) fixasEstado = 0;   // planilha nova: pede de novo
  pthread_mutex_unlock(&trava);
#ifndef MINUTAGEM_TESTE
  if (nova[0]) dados_gravar(MT_ARQ, nova);
  else dados_apagar(MT_ARQ);
#endif
  return 1;
}

#ifndef MINUTAGEM_TESTE
static void *fioFixas(void *u) {
  char *end = (char *)u;
  int st = 0, n = -1;
  // A planilha inteira (o mesmo que o celular importa): pode demorar.
  char *corpo = rede_baixar_st(end, 60, NULL, &st);
  if (corpo && st >= 200 && st < 300) n = minutagem_fixas_ler(corpo);
  if (n < 0) {
    pthread_mutex_lock(&trava);
    fixasEstado = 3;
    pthread_mutex_unlock(&trava);
  }
  printf("[minutagem] minutagem fixa da planilha: HTTP %d, %d serie(s)\n", st, n);
  fflush(stdout);
  free(corpo);
  free(end);
  return NULL;
}
#endif

void minutagem_fixas_buscar(void) {
  const char *base = minutagem_url();
  char *end;
  if (!base[0]) return;
  pthread_mutex_lock(&trava);
  if (fixasEstado == 1 || fixasEstado == 2) { pthread_mutex_unlock(&trava); return; }
  fixasEstado = 1;
  pthread_mutex_unlock(&trava);
  end = (char *)malloc(MT_URL_MAX + 40);
  if (!end) { pthread_mutex_lock(&trava); fixasEstado = 3; pthread_mutex_unlock(&trava); return; }
  snprintf(end, MT_URL_MAX + 40, "%s%saction=import_to_app", base, strchr(base, '?') ? "&" : "?");
#ifdef MINUTAGEM_TESTE
  free(end);
#else
  {
    pthread_t fio;
    if (pthread_create(&fio, NULL, fioFixas, end) == 0) pthread_detach(fio);
    else {
      free(end);
      pthread_mutex_lock(&trava);
      fixasEstado = 3;
      pthread_mutex_unlock(&trava);
    }
  }
#endif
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

// KALIDORA (20/12, dono: "subi abertura e recap, depois voltei e subi o
// encerramento; no app so tinha o encerramento"): o banco grava cada envio
// como o episodio inteiro, entao o segundo envio apagava o primeiro. O app
// guarda o que ja mandou de cada episodio (minutagem-enviadas.txt) e cada
// envio novo leva junto os trechos de antes que nao foram marcados de novo.
// Um trecho marcado agora sempre vale mais que o guardado.
static double envM[MT_N];
static int envN[MT_TRECHOS];
#ifndef MINUTAGEM_TESTE
static int enviadaLer(const char *imdb, int t, int e, double m[MT_N], int nn[MT_TRECHOS]) {
  char *txt = dados_ler(MT_ENV_ARQ), *lin, *prox;
  int achou = 0;
  if (!txt) return 0;
  for (lin = txt; lin && *lin && !achou; lin = prox) {
    char id[64];
    int lt, le, k, n2[MT_TRECHOS];
    double m2[MT_N];
    prox = strchr(lin, '\n');
    if (prox) *prox++ = 0;
    if (sscanf(lin, "%63s %d %d %lf %lf %lf %lf %lf %lf %d %d %d", id, &lt, &le,
               &m2[0], &m2[1], &m2[2], &m2[3], &m2[4], &m2[5], &n2[0], &n2[1], &n2[2]) != 12) continue;
    if (strcmp(id, imdb) || lt != t || le != e) continue;
    for (k = 0; k < MT_N; k++) m[k] = m2[k];
    for (k = 0; k < MT_TRECHOS; k++) nn[k] = n2[k];
    achou = 1;
  }
  free(txt);
  return achou;
}
static void enviadaGravar(const char *imdb, int t, int e, const double m[MT_N], const int nn[MT_TRECHOS]) {
  char *velho = dados_ler(MT_ENV_ARQ), *novo, *lin, *prox;
  size_t cap = (velho ? strlen(velho) : 0) + 256, k = 0;
  int linhas = 1;
  if (!imdb || !imdb[0] || !(novo = (char *)malloc(cap))) { free(velho); return; }
  k += (size_t)snprintf(novo, cap, "%s %d %d %.0f %.0f %.0f %.0f %.0f %.0f %d %d %d\n", imdb, t, e,
                        m[0], m[1], m[2], m[3], m[4], m[5], nn[0], nn[1], nn[2]);
  for (lin = velho; lin && *lin && linhas < MT_ENV_MAX; lin = prox) {
    char id[64];
    int lt, le;
    prox = strchr(lin, '\n');
    if (prox) *prox++ = 0;
    if (sscanf(lin, "%63s %d %d", id, &lt, &le) != 3) continue;
    if (!strcmp(id, imdb) && lt == t && le == e) continue;   // a linha nova ja esta no topo
    k += (size_t)snprintf(novo + k, cap - k, "%s\n", lin);
    linhas++;
  }
  dados_gravar(MT_ENV_ARQ, novo);
  free(novo);
  free(velho);
}
#endif
// As marcas do envio: as atuais e, por trecho que nao foi tocado agora, o
// que ja tinha ido ao banco deste episodio.
static void juntarEnviadas(void) {
  int k;
  memcpy(envM, marca, sizeof envM);
  memcpy(envN, nao, sizeof envN);
#ifndef MINUTAGEM_TESTE
  { double m[MT_N]; int nn[MT_TRECHOS];
    if (!enviadaLer(epImdb, epT, epE, m, nn)) return;
    for (k = 0; k < MT_TRECHOS; k++) {
      if (envM[2 * k] >= 0.0 || envM[2 * k + 1] >= 0.0 || envN[k]) continue;
      envM[2 * k] = m[2 * k]; envM[2 * k + 1] = m[2 * k + 1]; envN[k] = nn[k];
    } }
#else
  (void)k;
#endif
}

static const char *const NOMES[MT_N] = { "ai", "af", "ri", "rf", "ei", "ef" };
static const char *const NOMES_NAO[MT_TRECHOS] = { "an", "rn", "en" };

int minutagem_montar_url(char *dst, size_t n, const char *base, double durSeg) {
  char imdb[200], serie[500];
  int k, i;
  if (!dst || !n || !base || !*base) return 0;
  juntarEnviadas();
  if (!codificar(imdb, sizeof imdb, epImdb) || !codificar(serie, sizeof serie, epSerie)) return 0;
  k = snprintf(dst, n, "%s%saction=receber_do_player&origem=Legacy&imdb=%s&serie=%s&t=%d&e=%d",
               base, strchr(base, '?') ? "&" : "?", imdb, serie, epT, epE);
  if (k < 0 || (size_t)k >= n) return 0;
  if (epTmdb > 0) {
    k += snprintf(dst + k, n - (size_t)k, "&tmdb=%ld", epTmdb);
    if (epTE > 0) k += snprintf(dst + k, n - (size_t)k, "&tt=%d&te=%d", epTT, epTE);
  }
  for (i = 0; i < MT_N && (size_t)k < n; i++)
    if (envM[i] >= 0.0) k += snprintf(dst + k, n - (size_t)k, "&%s=%.0f", NOMES[i], envM[i]);
  for (i = 0; i < MT_TRECHOS && (size_t)k < n; i++)
    if (envN[i]) k += snprintf(dst + k, n - (size_t)k, "&%s=1", NOMES_NAO[i]);
  if ((size_t)k < n && durSeg > 0.0 && isfinite(durSeg))
    k += snprintf(dst + k, n - (size_t)k, "&dur=%.0f", floor(durSeg));
  return (size_t)k < n;
}

typedef struct {
  char *url; unsigned geracao;
  char imdb[64]; int t, e; double m[MT_N]; int nn[MT_TRECHOS];   // o que guardar se gravar
} MtPedido;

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
  if (ok) enviadaGravar(p->imdb, p->t, p->e, p->m, p->nn);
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
  int i;
  const char *base = minutagem_url();
  if (!base[0]) return -1;
  if (!minutagem_qtd()) return -2;
  for (i = 0; i < MT_TRECHOS; i++) if (minutagem_invertido(i)) return -3;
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
  snprintf(p->imdb, sizeof p->imdb, "%s", epImdb);
  p->t = epT; p->e = epE;
  memcpy(p->m, envM, sizeof p->m);
  memcpy(p->nn, envN, sizeof p->nn);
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
