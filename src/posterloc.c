// Cartaz no idioma do app (posterloc.h).
#include "posterloc.h"
#include "ajustes.h"
#include "dados.h"
#include "descoberta.h"
#include "js.h"
#include "rede.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PL_N     1024          // titulos lembrados (a Biblioteca raramente passa de algumas centenas)
#define PL_FILA  64
#define PL_URL   160

enum { PL_VAZIO = 0, PL_PEDIDO, PL_OK, PL_SEM };

typedef struct {
  char id[24];
  char url[PL_URL];
  volatile int estado;
} PlItem;

static PlItem itens[PL_N];
static int nItens;
static char idiomaAtual[16];
static int fila[PL_FILA], nFila;
static volatile int fioVivo, discoLido, sujo;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

static int idiomaUtil(char *dst, size_t n) {
  const char *l = desc_tmdb_idioma();
  if (!l || !l[0] || !strncmp(l, "en", 2)) return 0;
  snprintf(dst, n, "%s", l);
  return 1;
}

// Chama com a trava.
static PlItem *achar(const char *id) {
  for (int i = 0; i < nItens; i++)
    if (!strcmp(itens[i].id, id)) return &itens[i];
  return NULL;
}

static void gravarDisco(void) {
  char caminho[600], tmp[620];
  FILE *f;
  if (!dados_caminho(caminho, sizeof caminho, "poster-idioma.txt")) return;
  snprintf(tmp, sizeof tmp, "%s.tmp", caminho);
  f = fopen(tmp, "w");
  if (!f) return;
  pthread_mutex_lock(&trava);
  fprintf(f, "%s\n", idiomaAtual);
  for (int i = 0; i < nItens; i++)
    if (itens[i].estado == PL_OK || itens[i].estado == PL_SEM)
      fprintf(f, "%s\t%s\n", itens[i].id, itens[i].estado == PL_OK ? itens[i].url : "-");
  sujo = 0;
  pthread_mutex_unlock(&trava);
  if (fclose(f) != 0 || rename(tmp, caminho) != 0) remove(tmp);
}

// Chama com a trava, uma vez por processo (e de novo se o idioma mudar).
static void lerDisco(const char *lang) {
  char caminho[600], linha[256];
  FILE *f;
  nItens = 0;
  snprintf(idiomaAtual, sizeof idiomaAtual, "%s", lang);
  if (!dados_caminho(caminho, sizeof caminho, "poster-idioma.txt")) return;
  f = fopen(caminho, "r");
  if (!f) return;
  if (!fgets(linha, sizeof linha, f) || strncmp(linha, lang, strlen(lang)) ||
      (linha[strlen(lang)] != '\n' && linha[strlen(lang)] != 0)) { fclose(f); return; }
  while (nItens < PL_N && fgets(linha, sizeof linha, f)) {
    char *tab = strchr(linha, '\t'), *nl;
    if (!tab) continue;
    *tab++ = 0;
    if ((nl = strchr(tab, '\n'))) *nl = 0;
    if (!linha[0] || strlen(linha) >= sizeof itens[0].id) continue;
    PlItem *it = &itens[nItens++];
    snprintf(it->id, sizeof it->id, "%s", linha);
    if (!strcmp(tab, "-") || strncmp(tab, "https://", 8)) it->estado = PL_SEM;
    else { snprintf(it->url, sizeof it->url, "%s", tab); it->estado = PL_OK; }
  }
  fclose(f);
  printf("[posterloc] %d cartaz(es) no idioma %s lidos do disco\n", nItens, lang);
  fflush(stdout);
}

static int buscar(const char *id, const char *lang, char *url, size_t n) {
  const char *chave = desc_chave_tmdb();
  char pedido[400], cam[160] = "";
  char *c;
  if (!chave[0]) return -1;
  snprintf(pedido, sizeof pedido,
           "https://api.themoviedb.org/3/find/%s?api_key=%s&external_source=imdb_id&language=%s",
           id, chave, lang);
  c = rede_baixar(pedido, 8);
  if (!c) return -1;   // rede: tenta de novo noutra vez
  { const char *lista[2] = { "tv_results", "movie_results" };
    for (int k = 0; k < 2 && !cam[0]; k++) {
      const char *p = js_array(c, NULL, lista[k]);
      if (p && *p == '{') js_texto(p, js_fim(p), "poster_path", cam, sizeof cam);
    } }
  free(c);
  if (cam[0] != '/') return 0;
  snprintf(url, n, "https://image.tmdb.org/t/p/w342%s", cam);
  return 1;
}

static void *fio(void *u) {
  (void)u;
  int feitos = 0;
  for (;;) {
    char id[24], lang[16], url[PL_URL] = "";
    int i;
    pthread_mutex_lock(&trava);
    if (nFila == 0) {
      fioVivo = 0;
      int gravar = sujo;
      pthread_mutex_unlock(&trava);
      if (gravar) gravarDisco();
      if (feitos) { printf("[posterloc] %d cartaz(es) consultado(s) no TMDB\n", feitos); fflush(stdout); }
      return NULL;
    }
    i = fila[0];
    memmove(fila, fila + 1, sizeof fila[0] * (size_t)(--nFila));
    snprintf(id, sizeof id, "%s", itens[i].id);
    snprintf(lang, sizeof lang, "%s", idiomaAtual);
    pthread_mutex_unlock(&trava);
    int r = buscar(id, lang, url, sizeof url);
    pthread_mutex_lock(&trava);
    if (strcmp(lang, idiomaAtual) || strcmp(itens[i].id, id)) { pthread_mutex_unlock(&trava); continue; }
    if (r > 0) { snprintf(itens[i].url, sizeof itens[i].url, "%s", url);
                 __atomic_store_n(&itens[i].estado, PL_OK, __ATOMIC_RELEASE); sujo = 1; }
    else if (r == 0) { itens[i].estado = PL_SEM; sujo = 1; }
    else itens[i].estado = PL_VAZIO;   // falha de rede: pode pedir de novo
    feitos++;
    pthread_mutex_unlock(&trava);
  }
}

const char *posterloc_url(const char *imdb, const char *tipo, const char *orig) {
  char lang[16], id[24];
  const char *r = orig;
  size_t L;
  (void)tipo;
  if (!imdb || strncmp(imdb, "tt", 2) || !ajustes_tmdb_arte() || !desc_chave_tmdb()[0]) return orig;
  if (!idiomaUtil(lang, sizeof lang)) return orig;
  L = strcspn(imdb, ":");
  if (L >= sizeof id) return orig;
  memcpy(id, imdb, L); id[L] = 0;
  pthread_mutex_lock(&trava);
  if (!discoLido || strcmp(lang, idiomaAtual)) { discoLido = 1; nFila = 0; lerDisco(lang); }
  PlItem *it = achar(id);
  if (!it && nItens < PL_N) {
    it = &itens[nItens++];
    memset(it, 0, sizeof *it);
    snprintf(it->id, sizeof it->id, "%s", id);
  }
  if (it) {
    if (__atomic_load_n(&it->estado, __ATOMIC_ACQUIRE) == PL_OK) r = it->url;
    else if (it->estado == PL_VAZIO && nFila < PL_FILA) {
      it->estado = PL_PEDIDO;
      fila[nFila++] = (int)(it - itens);
      if (!fioVivo) {
        pthread_t t;
        fioVivo = 1;
        if (pthread_create(&t, NULL, fio, NULL) != 0) { fioVivo = 0; it->estado = PL_VAZIO; nFila--; }
        else pthread_detach(t);
      }
    }
  }
  pthread_mutex_unlock(&trava);
  return r;
}
