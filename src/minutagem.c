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
#include <time.h>

#define MT_ARQ "minutagem.txt"
#define MT_URL_MAX 600
#define MT_FIXAS_MAX 600
#define MT_ENV_ARQ "minutagem-enviadas.txt"
#define MT_ENV_MAX 400
#define MT_GUARDA_ARQ "minutagem-guardadas.txt"
#define MT_GUARDA_MAX 200

// --- o episodio e as marcas (so a thread do app mexe) -----------------------
static char epImdb[64], epSerie[160];
static long epTmdb;
static int epTT, epTE, epT = -1, epE = -1;
static double marca[MT_N] = { -1, -1, -1, -1, -1, -1 };
static int calc[MT_N];          // 1 = saiu da minutagem fixa, nao do OK
static int nao[MT_TRECHOS];     // "nao possui"
static int epEstado;    // MT_EST_* das marcas atuais (ver minutagem_estado)
static int sujo;        // as marcas mudaram e ainda nao foram ao disco
static unsigned sujoEm; // relogio do minutagem_passo quando sujou
static unsigned relogio;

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
static int fioVivo;        // ha um GET no ar
static int fioFim;         // 0 = nada; 1 = gravou; -1 = nao gravou (o passo le)
static int resultado;      // MT_RES_* a espera de minutagem_resultado()

// --- minutagem fixa por serie (fio de fundo enche, a thread do app le) -------
typedef struct { char tmdb[24], imdb[24]; double fixa[MT_TRECHOS]; } MtFixa;
static MtFixa fixas[MT_FIXAS_MAX];
static int nFixas;
static int fixasEstado;   // 0 = nao pedida, 1 = buscando, 2 = chegou, 3 = falhou
static int fixasNovas;    // chegaram depois de marcar: completar o que ja existe
static time_t fixasFalhaEm;   // a ultima falha: a nova tentativa sozinha espera 1 min

static void mudou(void) { epEstado = MT_EST_NOVA; if (!sujo) { sujo = 1; sujoEm = relogio; } }
static void guardarAtual(void);
static void restaurar(void);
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
    if (sujo) guardarAtual();   // o que sai vai ao disco antes de zerar
    snprintf(epImdb, sizeof epImdb, "%s", imdb);
    epT = t; epE = e;
    epTmdb = 0; epTT = epTE = 0;
    epSerie[0] = 0;
    zerarMarcas();
    sujo = 0;
    restaurar();                // e o que ja tinha sido marcado neste volta
  }
  // O TMDB do episodio e o nome podem chegar DEPOIS (fio de episodios): so
  // completam, nunca apagam o que ja se sabia.
  if (tmdb > 0) { epTmdb = tmdb; if (tt >= 0 && te > 0) { epTT = tt; epTE = te; } }
  if (serie && *serie) snprintf(epSerie, sizeof epSerie, "%s", serie);
  { int novas, i;
    pthread_mutex_lock(&trava);
    novas = fixasNovas; fixasNovas = 0;
    pthread_mutex_unlock(&trava);
    if (novas && epEstado == MT_EST_NOVA && minutagem_qtd() > 0) {
      for (i = 0; i < MT_N; i++) completar(i);
      mudou();
    } }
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

int minutagem_estado(void) { return minutagem_qtd() > 0 ? epEstado : MT_EST_VAZIA; }
int minutagem_enviado(void) { return minutagem_estado() == MT_EST_ENVIADA; }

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
    fixasEstado = 3; fixasFalhaEm = time(NULL);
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
  // Chamada a cada quadro: depois de uma falha, so tenta de novo em 1 minuto.
  if (fixasEstado == 1 || fixasEstado == 2 ||
      (fixasEstado == 3 && fixasFalhaEm && time(NULL) - fixasFalhaEm < 60)) {
    pthread_mutex_unlock(&trava);
    return;
  }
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

// KALIDORA (22/12, dono): o botao "Buscar novidades da planilha" nos Ajustes.
// A lista de antes continua valendo ate a nova chegar inteira.
int minutagem_fixas_atualizar(void) {
  if (!minutagem_url()[0]) return 0;
  pthread_mutex_lock(&trava);
  if (fixasEstado != 1) fixasEstado = 0;
  pthread_mutex_unlock(&trava);
  minutagem_fixas_buscar();
  return 1;
}
int minutagem_fixas_estado(int *series) {
  int e;
  pthread_mutex_lock(&trava);
  e = fixasEstado;
  if (series) *series = nFixas;
  pthread_mutex_unlock(&trava);
  return e;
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

// --- as marcas guardadas (KALIDORA, 22/12, dono) -----------------------------
// "cliquei em enviar e, se nao for, ao voltar ao episodio os tempos tem de
// estar la". Cada episodio marcado tem uma linha em minutagem-guardadas.txt, a
// mais recente no topo, com o estado dela: marcada, na fila ou enviada. A fila
// e so isso: as linhas "na fila" saem uma por vez ate o banco dizer que gravou.
// So a thread do app mexe nesta lista; o fio de rede devolve so o fioFim.
typedef struct {
  char imdb[64], serie[160];
  int t, e, tt, te, c[MT_N], n[MT_TRECHOS], estado;
  long tmdb;
  double m[MT_N], dur;
  int tentativas, esperando;   // so na memoria
  unsigned proxima;            // relogio da proxima tentativa (se esperando)
} MtGuarda;
static MtGuarda guardas[MT_GUARDA_MAX];
static int nGuardas, guardasLidas;

static MtGuarda *guardaDe(const char *imdb, int t, int e) {
  int i;
  for (i = 0; i < nGuardas; i++)
    if (guardas[i].t == t && guardas[i].e == e && !strcmp(guardas[i].imdb, imdb)) return &guardas[i];
  return NULL;
}

static void guardasLer(void) {
  if (guardasLidas) return;
  guardasLidas = 1;
#ifndef MINUTAGEM_TESTE
  { char *txt = dados_ler(MT_GUARDA_ARQ), *lin, *prox;
    for (lin = txt; lin && *lin && nGuardas < MT_GUARDA_MAX; lin = prox) {
      MtGuarda g;
      int k, pos = 0, ok = 1;
      prox = strchr(lin, '\n');
      if (prox) *prox++ = 0;
      memset(&g, 0, sizeof g);
      if (sscanf(lin, "%63s %d %d %ld %d %d %d %lf %lf %lf %lf %lf %lf %lf %d %d %d %d %d %d %d %d %d %n",
                 g.imdb, &g.t, &g.e, &g.tmdb, &g.tt, &g.te, &g.estado, &g.dur,
                 &g.m[0], &g.m[1], &g.m[2], &g.m[3], &g.m[4], &g.m[5],
                 &g.c[0], &g.c[1], &g.c[2], &g.c[3], &g.c[4], &g.c[5],
                 &g.n[0], &g.n[1], &g.n[2], &pos) != 23) continue;
      for (k = 0; k < MT_N; k++) if (!isfinite(g.m[k])) ok = 0;
      if (!ok || g.estado < MT_EST_NOVA || g.estado > MT_EST_ENVIADA || guardaDe(g.imdb, g.t, g.e)) continue;
      if (pos > 0) snprintf(g.serie, sizeof g.serie, "%s", lin + pos);
      guardas[nGuardas++] = g;
    }
    free(txt); }
#endif
}

static void guardasGravar(void) {
#ifndef MINUTAGEM_TESTE
  size_t cap = (size_t)nGuardas * 640 + 1, k = 0;
  char *txt = (char *)malloc(cap);
  int i, j;
  if (!txt) return;
  txt[0] = 0;
  for (i = 0; i < nGuardas; i++) {
    const MtGuarda *g = &guardas[i];
    char serie[160];
    snprintf(serie, sizeof serie, "%s", g->serie);
    for (j = 0; serie[j]; j++) if (serie[j] == '\n' || serie[j] == '\r') serie[j] = ' ';
    j = snprintf(txt + k, cap - k,
                 "%s %d %d %ld %d %d %d %.0f %.0f %.0f %.0f %.0f %.0f %.0f %d %d %d %d %d %d %d %d %d %s\n",
                 g->imdb, g->t, g->e, g->tmdb, g->tt, g->te, g->estado, g->dur,
                 g->m[0], g->m[1], g->m[2], g->m[3], g->m[4], g->m[5],
                 g->c[0], g->c[1], g->c[2], g->c[3], g->c[4], g->c[5],
                 g->n[0], g->n[1], g->n[2], serie);
    if (j < 0 || (size_t)j >= cap - k) { txt[k] = 0; break; }
    k += (size_t)j;
  }
  if (!dados_gravar(MT_GUARDA_ARQ, txt)) { printf("[minutagem] nao deu para guardar as marcas\n"); fflush(stdout); }
  free(txt);
#endif
}

// As marcas da tela vao para a lista (no topo) e para o disco.
static void guardarAtual(void) {
  MtGuarda *v, g;
  int i;
  sujo = 0;
  if (!epImdb[0] || epE <= 0 || strpbrk(epImdb, " \t\r\n")) return;
  guardasLer();
  v = guardaDe(epImdb, epT, epE);
  memset(&g, 0, sizeof g);
  if (v) {
    g = *v;
    i = (int)(v - guardas);
    memmove(v, v + 1, (size_t)(nGuardas - i - 1) * sizeof *v);
    nGuardas--;
  }
  if (minutagem_qtd() > 0) {
    snprintf(g.imdb, sizeof g.imdb, "%s", epImdb);
    if (epSerie[0]) snprintf(g.serie, sizeof g.serie, "%s", epSerie);
    g.t = epT; g.e = epE;
    if (epTmdb > 0) { g.tmdb = epTmdb; g.tt = epTT; g.te = epTE; }
    memcpy(g.m, marca, sizeof g.m);
    memcpy(g.c, calc, sizeof g.c);
    memcpy(g.n, nao, sizeof g.n);
    g.estado = epEstado;
    if (nGuardas >= MT_GUARDA_MAX) {
      // Cheia: sai a mais antiga que ja chegou ao banco; sem nenhuma, a ultima.
      for (i = nGuardas - 1; i > 0 && guardas[i].estado != MT_EST_ENVIADA; i--) {}
      if (guardas[i].estado != MT_EST_ENVIADA) i = nGuardas - 1;
      memmove(&guardas[i], &guardas[i + 1], (size_t)(nGuardas - i - 1) * sizeof *guardas);
      nGuardas--;
    }
    memmove(&guardas[1], &guardas[0], (size_t)nGuardas * sizeof *guardas);
    guardas[0] = g;
    nGuardas++;
  } else if (!v) return;
  guardasGravar();
}

static void restaurar(void) {
  MtGuarda *g;
  if (!epImdb[0] || epE <= 0) return;
  guardasLer();
  g = guardaDe(epImdb, epT, epE);
  if (!g) return;
  memcpy(marca, g->m, sizeof marca);
  memcpy(calc, g->c, sizeof calc);
  memcpy(nao, g->n, sizeof nao);
  epEstado = g->estado;
}

static const char *const NOMES[MT_N] = { "ai", "af", "ri", "rf", "ei", "ef" };
static const char *const NOMES_NAO[MT_TRECHOS] = { "an", "rn", "en" };

static int montar(char *dst, size_t n, const char *base, const MtGuarda *g) {
  char imdb[200], serie[500];
  int k, i;
  if (!dst || !n || !base || !*base) return 0;
  if (!codificar(imdb, sizeof imdb, g->imdb) || !codificar(serie, sizeof serie, g->serie)) return 0;
  k = snprintf(dst, n, "%s%saction=receber_do_player&origem=Legacy&imdb=%s&serie=%s&t=%d&e=%d",
               base, strchr(base, '?') ? "&" : "?", imdb, serie, g->t, g->e);
  if (k < 0 || (size_t)k >= n) return 0;
  if (g->tmdb > 0) {
    k += snprintf(dst + k, n - (size_t)k, "&tmdb=%ld", g->tmdb);
    if (g->te > 0 && (size_t)k < n) k += snprintf(dst + k, n - (size_t)k, "&tt=%d&te=%d", g->tt, g->te);
  }
  for (i = 0; i < MT_N && (size_t)k < n; i++)
    if (g->m[i] >= 0.0) k += snprintf(dst + k, n - (size_t)k, "&%s=%.0f", NOMES[i], g->m[i]);
  for (i = 0; i < MT_TRECHOS && (size_t)k < n; i++)
    if (g->n[i]) k += snprintf(dst + k, n - (size_t)k, "&%s=1", NOMES_NAO[i]);
  if ((size_t)k < n && g->dur > 0.0 && isfinite(g->dur))
    k += snprintf(dst + k, n - (size_t)k, "&dur=%.0f", floor(g->dur));
  return (size_t)k < n;
}

int minutagem_montar_url(char *dst, size_t n, const char *base, double durSeg) {
  MtGuarda g;
  memset(&g, 0, sizeof g);
  juntarEnviadas();
  snprintf(g.imdb, sizeof g.imdb, "%s", epImdb);
  snprintf(g.serie, sizeof g.serie, "%s", epSerie);
  g.t = epT; g.e = epE; g.tmdb = epTmdb; g.tt = epTT; g.te = epTE; g.dur = durSeg;
  memcpy(g.m, envM, sizeof g.m);
  memcpy(g.n, envN, sizeof g.n);
  return montar(dst, n, base, &g);
}

// O pedido no ar e o ultimo "Enviar" do dono (so a thread do app).
static char arImdb[64], pedImdb[64];
static int arT, arE, pedT, pedE;

#ifndef MINUTAGEM_TESTE
typedef struct {
  char *url;
  char imdb[64]; int t, e; double m[MT_N]; int nn[MT_TRECHOS];   // o que guardar se gravar
} MtPedido;

static void *fioFn(void *u) {
  MtPedido *p = (MtPedido *)u;
  int st = 0, ok;
  // GET e nao POST: o App da Web do Google responde com um redirecionamento
  // para script.googleusercontent.com, e so o GET segue ate a resposta JSON —
  // e e nela que o script diz se gravou ("success":true).
  char *corpo = rede_baixar_st(p->url, 30, NULL, &st);
  ok = corpo && st >= 200 && st < 300 && strstr(corpo, "\"success\":true") != NULL;
  printf("[minutagem] envio ao banco (T%d E%d): HTTP %d, %s\n", p->t, p->e, st, ok ? "gravado" : "recusado");
  if (!ok && corpo) {
    // O erro do proprio script (sem o endereco, que leva o link do dono).
    const char *er = strstr(corpo, "\"error\"");
    if (er) printf("[minutagem] resposta: %.160s\n", er);
  }
  fflush(stdout);
  free(corpo);
  pthread_mutex_lock(&trava);
  if (ok) enviadaGravar(p->imdb, p->t, p->e, p->m, p->nn);
  fioFim = ok ? 1 : -1;
  fioVivo = 0;
  pthread_mutex_unlock(&trava);
  free(p->url);
  free(p);
  return NULL;
}

// Solta o GET de uma linha da fila. 1 = saiu.
static int soltar(const MtGuarda *g) {
  const char *base = minutagem_url();
  char *u = (char *)malloc(MT_URL_MAX + 1200);
  MtPedido *p = (MtPedido *)calloc(1, sizeof *p);
  pthread_t fio;
  if (!u || !p || !montar(u, MT_URL_MAX + 1200, base, g)) { free(u); free(p); return 0; }
  p->url = u;
  snprintf(p->imdb, sizeof p->imdb, "%s", g->imdb);
  p->t = g->t; p->e = g->e;
  memcpy(p->m, g->m, sizeof p->m);
  memcpy(p->nn, g->n, sizeof p->nn);
  pthread_mutex_lock(&trava);
  fioVivo = 1; fioFim = 0;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&fio, NULL, fioFn, p) != 0) {
    pthread_mutex_lock(&trava);
    fioVivo = 0;
    pthread_mutex_unlock(&trava);
    free(u); free(p);
    return 0;
  }
  pthread_detach(fio);
  snprintf(arImdb, sizeof arImdb, "%s", g->imdb);
  arT = g->t; arE = g->e;
  return 1;
}
#endif

int minutagem_enviar(double durSeg) {
  MtGuarda *g;
  int i;
  if (!minutagem_url()[0]) return -1;
  if (!minutagem_qtd()) return -2;
  for (i = 0; i < MT_TRECHOS; i++) if (minutagem_invertido(i)) return -3;
  // O que ja tinha ido deste episodio entra nas marcas: a tela mostra o mesmo
  // que o banco vai receber.
  juntarEnviadas();
  memcpy(marca, envM, sizeof marca);
  memcpy(nao, envN, sizeof nao);
  epEstado = MT_EST_FILA;
  guardarAtual();
  g = guardaDe(epImdb, epT, epE);
  if (!g) { epEstado = MT_EST_NOVA; return 0; }   // episodio sem identificacao
  g->tentativas = 0; g->esperando = 0;
  if (durSeg > 0.0 && isfinite(durSeg)) { g->dur = floor(durSeg); guardasGravar(); }
  snprintf(pedImdb, sizeof pedImdb, "%s", epImdb);
  pedT = epT; pedE = epE;
  resultado = MT_RES_NADA;
  return 1;
}

int minutagem_na_fila(void) {
  int i, n = 0;
  guardasLer();
  for (i = 0; i < nGuardas; i++) if (guardas[i].estado == MT_EST_FILA) n++;
  return n;
}

void minutagem_fila_agora(void) {
  int i;
  guardasLer();
  for (i = 0; i < nGuardas; i++) guardas[i].esperando = guardas[i].tentativas = 0;
}

void minutagem_passo(unsigned agoraMs) {
  int fim, vivo;
  static int comecou;
  relogio = agoraMs;
  if (!comecou) {
    // O que ficou da outra sessao espera a abertura do app terminar.
    int i;
    comecou = 1;
    guardasLer();
    for (i = 0; i < nGuardas; i++)
      if (guardas[i].estado == MT_EST_FILA) { guardas[i].esperando = 1; guardas[i].proxima = agoraMs + 20000u; }
  }
  if (sujo && agoraMs - sujoEm >= 600u) guardarAtual();
  pthread_mutex_lock(&trava);
  fim = fioFim; fioFim = 0; vivo = fioVivo;
  pthread_mutex_unlock(&trava);
  if (fim) {
    MtGuarda *g = guardaDe(arImdb, arT, arE);
    int dono = pedImdb[0] && !strcmp(pedImdb, arImdb) && pedT == arT && pedE == arE;
    int aqui = !strcmp(epImdb, arImdb) && epT == arT && epE == arE;
    if (fim > 0) {
      // Mexeu nas marcas durante o envio: continuam "nao enviadas".
      if (g && g->estado == MT_EST_FILA && !(aqui && epEstado != MT_EST_FILA)) {
        g->estado = MT_EST_ENVIADA;
        guardasGravar();
        if (aqui) epEstado = MT_EST_ENVIADA;
      }
      resultado = dono ? MT_RES_OK : MT_RES_FILA_OK;
    } else {
      static const unsigned espera[4] = { 60000u, 120000u, 300000u, 600000u };
      if (g) {
        g->proxima = agoraMs + espera[g->tentativas < 3 ? g->tentativas : 3];
        g->tentativas++;
        g->esperando = 1;
      }
      if (dono) resultado = MT_RES_FALHOU;
    }
    if (dono) pedImdb[0] = 0;
    arImdb[0] = 0;
  }
#ifndef MINUTAGEM_TESTE
  if (!vivo && minutagem_url()[0]) {
    int i;
    for (i = 0; i < nGuardas; i++) {
      MtGuarda *g = &guardas[i];
      if (g->estado != MT_EST_FILA) continue;
      if (g->esperando && (int)(agoraMs - g->proxima) < 0) continue;
      // A tela mudou esta linha e ainda nao gravou: o passo seguinte decide.
      if (sujo && !strcmp(epImdb, g->imdb) && epT == g->t && epE == g->e) continue;
      if (soltar(g)) break;
      g->esperando = 1; g->proxima = agoraMs + 60000u;
    }
  }
#else
  (void)vivo;
#endif
}

// Ha um envio DESTE episodio no ar (ou prestes a sair).
int minutagem_enviando(void) {
  int v;
  pthread_mutex_lock(&trava);
  v = fioVivo;
  pthread_mutex_unlock(&trava);
  return v && !strcmp(arImdb, epImdb) && arT == epT && arE == epE;
}

int minutagem_resultado(void) {
  int r = resultado;
  resultado = MT_RES_NADA;
  return r;
}
