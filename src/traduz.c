// KALIDORA: traducao de texto curto. Ver traduz.h.
#include "traduz.h"
#include "dados.h"
#include "rede.h"
#include "js.h"
#include "nuvem.h"
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define TR_MAX   300   // traducoes guardadas (as mais velhas saem)
#define TR_TEXTO 400   // bytes de uma traducao

typedef struct { uint64_t h; char txt[TR_TEXTO]; } TrItem;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static TrItem cache[TR_MAX];
static int nCache, proxCache, carregado;
static char chaveDeepl[96];
static int cotaEsgotada;   // MyMemory disse "acabou por hoje": nao insiste ate reabrir

static uint64_t hashTexto(const char *s, const char *para) {
  uint64_t h = 1469598103934665603ULL;   // FNV-1a
  for (; *s; s++) { h ^= (unsigned char)*s; h *= 1099511628211ULL; }
  h ^= '|'; h *= 1099511628211ULL;
  for (; para && *para; para++) { h ^= (unsigned char)*para; h *= 1099511628211ULL; }
  return h;
}

static void limparLinha(char *s) {
  for (; *s; s++) if (*s == '\n' || *s == '\r' || *s == '\t') *s = ' ';
}

static void guardarLocked(uint64_t h, const char *txt) {
  TrItem *it;
  if (nCache < TR_MAX) it = &cache[nCache++];
  else { it = &cache[proxCache]; proxCache = (proxCache + 1) % TR_MAX; }
  it->h = h;
  snprintf(it->txt, sizeof it->txt, "%s", txt);
  limparLinha(it->txt);
}

static void gravarDiscoLocked(void) {
  size_t cap = (size_t)nCache * (TR_TEXTO + 20) + 1, o = 0;
  char *buf = malloc(cap);
  if (!buf) return;
  buf[0] = 0;
  for (int i = 0; i < nCache; i++) {
    // Da mais velha para a mais nova, para a ordem do anel voltar igual.
    const TrItem *it = &cache[(proxCache + i) % nCache];
    int w = snprintf(buf + o, cap - o, "%016llx\t%s\n", (unsigned long long)it->h, it->txt);
    if (w < 0 || (size_t)w >= cap - o) break;
    o += (size_t)w;
  }
  dados_gravar("traducoes.txt", buf);
  free(buf);
}

static void chaveLimpa(const char *txt, char *dst, size_t n) {
  size_t k = 0;
  for (size_t i = 0; txt && txt[i] && k + 1 < n; i++) {
    unsigned char c = (unsigned char)txt[i];
    if (isalnum(c) || c == '-' || c == ':') dst[k++] = (char)c;
  }
  dst[k] = 0;
}

void traduz_carregar(void) {
  char *t;
  pthread_mutex_lock(&trava);
  if (carregado) { pthread_mutex_unlock(&trava); return; }
  carregado = 1;
  t = dados_ler("deepl.txt");
  chaveLimpa(t, chaveDeepl, sizeof chaveDeepl);
  free(t);
  t = dados_ler("traducoes.txt");
  for (char *p = t; p && *p;) {
    char *fim = strchr(p, '\n');
    if (fim) *fim = 0;
    char *tab = strchr(p, '\t');
    if (tab && tab - p == 16) {
      *tab = 0;
      guardarLocked(strtoull(p, NULL, 16), tab + 1);
    }
    p = fim ? fim + 1 : NULL;
  }
  free(t);
  pthread_mutex_unlock(&trava);
}

void traduz_definir_chave_deepl(const char *txt) {
  pthread_mutex_lock(&trava);
  chaveLimpa(txt, chaveDeepl, sizeof chaveDeepl);
  if (chaveDeepl[0]) dados_gravar("deepl.txt", chaveDeepl);
  else dados_apagar("deepl.txt");
  pthread_mutex_unlock(&trava);
}

int traduz_tem_chave_deepl(void) { return chaveDeepl[0] != 0; }

const char *traduz_chave_deepl_mascarada(void) {
  static char m[24];
  size_t n = strlen(chaveDeepl);
  if (!n) return "Não configurado";
  snprintf(m, sizeof m, "····%s", n > 4 ? chaveDeepl + n - 4 : "");
  return m;
}

// O MyMemory devolve aspas e afins como entidade HTML (&#39; &quot;).
static void desfazerEntidades(char *s) {
  static const struct { const char *e; char c; } T[] = {
    { "&#39;", '\'' }, { "&quot;", '"' }, { "&amp;", '&' }, { "&lt;", '<' }, { "&gt;", '>' }, { "&#34;", '"' } };
  char *w = s;
  for (char *r = s; *r;) {
    int ok = 0;
    if (*r == '&')
      for (size_t i = 0; i < sizeof T / sizeof *T; i++) {
        size_t l = strlen(T[i].e);
        if (!strncmp(r, T[i].e, l)) { *w++ = T[i].c; r += l; ok = 1; break; }
      }
    if (!ok) *w++ = *r++;
  }
  *w = 0;
}

static int viaMyMemory(const char *src, const char *de, const char *para, char *dst, size_t n) {
  char q[1600], par[32], url[1800], *resp;
  if (cotaEsgotada) return 0;
  nuvem_url_escapar(src, q, sizeof q);
  snprintf(par, sizeof par, "%s|%s", de && de[0] ? de : "en",
           !strcmp(para, "pt") ? "pt-BR" : para);
  { char pe[48]; nuvem_url_escapar(par, pe, sizeof pe);
    snprintf(url, sizeof url, "https://api.mymemory.translated.net/get?q=%s&langpair=%s", q, pe); }
  resp = rede_baixar(url, 10);
  if (!resp) return 0;
  int status = (int)js_num(resp, NULL, "responseStatus", 0.0);
  int ok = status == 200 && js_texto(resp, NULL, "translatedText", dst, n) && dst[0];
  if (ok && !strncmp(dst, "MYMEMORY WARNING", 16)) { cotaEsgotada = 1; ok = 0; }
  if (status == 429) cotaEsgotada = 1;
  if (!ok) printf("[traduz] MyMemory recusou (status %d)\n", status);
  free(resp);
  if (ok) desfazerEntidades(dst);
  return ok;
}

static void jsonEscapar(const char *s, char *dst, size_t n) {
  size_t k = 0;
  for (; *s && k + 7 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '"' || c == '\\') { dst[k++] = '\\'; dst[k++] = (char)c; }
    else if (c < 0x20) dst[k++] = ' ';
    else dst[k++] = (char)c;
  }
  dst[k] = 0;
}

static int viaDeepl(const char *src, const char *de, const char *para, char *dst, size_t n) {
  char chave[96], cabAut[140], txt[1200], corpo[1400], alvo[8], *resp;
  const char *cab[3];
  pthread_mutex_lock(&trava);
  snprintf(chave, sizeof chave, "%s", chaveDeepl);
  pthread_mutex_unlock(&trava);
  if (!chave[0]) return 0;
  size_t l = strlen(chave);
  // Chave da API Free termina em ":fx" e tem endereco proprio.
  const char *url = (l > 3 && !strcmp(chave + l - 3, ":fx"))
                        ? "https://api-free.deepl.com/v2/translate"
                        : "https://api.deepl.com/v2/translate";
  snprintf(cabAut, sizeof cabAut, "Authorization: DeepL-Auth-Key %s", chave);
  cab[0] = cabAut; cab[1] = "Content-Type: application/json"; cab[2] = NULL;
  if (!strcmp(para, "pt")) snprintf(alvo, sizeof alvo, "PT-BR");
  else if (!strcmp(para, "en")) snprintf(alvo, sizeof alvo, "EN-US");
  else { snprintf(alvo, sizeof alvo, "%s", para); for (char *p = alvo; *p; p++) *p = (char)toupper((unsigned char)*p); }
  jsonEscapar(src, txt, sizeof txt);
  if (de && de[0] == 'e' && de[1] == 'n')
    snprintf(corpo, sizeof corpo, "{\"text\":[\"%s\"],\"target_lang\":\"%s\",\"source_lang\":\"EN\"}", txt, alvo);
  else
    snprintf(corpo, sizeof corpo, "{\"text\":[\"%s\"],\"target_lang\":\"%s\"}", txt, alvo);
  resp = rede_postar(url, 10, cab, corpo);
  if (!resp) { printf("[traduz] DeepL sem resposta\n"); return 0; }
  const char *a = js_array(resp, NULL, "translations");
  int ok = a && js_texto(a, js_fim(a), "text", dst, n) && dst[0];
  if (!ok) printf("[traduz] DeepL recusou\n");
  free(resp);
  return ok;
}

int traduz_texto(const char *src, const char *de, const char *para, char *dst, size_t n) {
  uint64_t h;
  if (!src || !src[0] || !para || !para[0] || !dst || n < 2) return 0;
  if (de && de[0] && !strncmp(de, para, 2)) return 0;   // ja esta no idioma
  traduz_carregar();
  h = hashTexto(src, para);
  pthread_mutex_lock(&trava);
  for (int i = 0; i < nCache; i++)
    if (cache[i].h == h) {
      snprintf(dst, n, "%s", cache[i].txt);
      pthread_mutex_unlock(&trava);
      return 1;
    }
  pthread_mutex_unlock(&trava);
  char tmp[TR_TEXTO];
  tmp[0] = 0;
  int ok = viaDeepl(src, de, para, tmp, sizeof tmp);
  if (!ok) ok = viaMyMemory(src, de, para, tmp, sizeof tmp);
  if (!ok) return 0;
  limparLinha(tmp);
  pthread_mutex_lock(&trava);
  guardarLocked(h, tmp);
  gravarDiscoLocked();
  pthread_mutex_unlock(&trava);
  snprintf(dst, n, "%s", tmp);
  return 1;
}
