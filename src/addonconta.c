// Ver addonconta.h. Fork Kalidora (GPL v3), sobre o Nuvio Native Legacy.
#include "addonconta.h"
#include "sessao.h"
#include "perfis.h"
#include "rede.h"
#include "js.h"
#include "jsw.h"
#include "addonurl.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>

#define AC_URL_MAX 2100

static atomic_int rodando, resultado;
static char url[AC_URL_MAX], nome[160];

// Aceita o que a pessoa cola: espacos nas pontas, "stremio://" (o link de
// instalar do Stremio) e o endereco sem o "/manifest.json" do fim.
static int normalizar(const char *t, char *dst, size_t tam) {
  char b[AC_URL_MAX];
  size_t n;
  while (t && isspace((unsigned char)*t)) t++;
  snprintf(b, sizeof b, "%s", t ? t : "");
  n = strlen(b);
  while (n && isspace((unsigned char)b[n - 1])) b[--n] = 0;
  if (!strncasecmp(b, "stremio://", 10)) {
    char c[AC_URL_MAX];
    snprintf(c, sizeof c, "https://%s", b + 10);
    snprintf(b, sizeof b, "%s", c);
    n = strlen(b);
  }
  if (strncasecmp(b, "http://", 7) && strncasecmp(b, "https://", 8)) return 0;
  if (strpbrk(b, " \t\r\n") || n < 12) return 0;
  if (!(n > 5 && !strcasecmp(b + n - 5, ".json"))) {
    while (n && b[n - 1] == '/') b[--n] = 0;
    if (n + 15 >= sizeof b) return 0;
    strcat(b, "/manifest.json");
  }
  if (strlen(b) >= tam) return 0;
  snprintf(dst, tam, "%s", b);
  return 1;
}

static void *fio(void *u) {
  char *man, *r;
  int st = 0, ok;
  Jsw w;
  (void)u;
  nome[0] = 0;
  // 1) O endereco tem de responder um manifesto de addon de verdade: um link
  // errado gravado na conta deixaria uma linha morta na lista de todo aparelho.
  man = rede_baixar(url, 20);
  ok = man && js_texto_raiz(man, "id", nome, sizeof nome) && nome[0];
  nome[0] = 0;
  if (ok) js_texto_raiz(man, "name", nome, sizeof nome);
  free(man);
  if (!ok) { atomic_store(&resultado, ADDONCONTA_SEM_MANIFESTO); atomic_store(&rodando, 0); return NULL; }
  // 2) Grava na conta, no perfil cujos addons esta TV le.
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_ci(&w, "p_profile_id", perfis_ativo_addons());
  jsw_cs(&w, "p_url", url);
  jsw_cs(&w, "p_name", nome);
  jsw_obj_fim(&w);
  r = sessao_rpc("sync_add_addon", jsw_texto_final(&w), &st);
  jsw_livre(&w);
  if (r && st >= 200 && st < 300)
    atomic_store(&resultado, strstr(r, "\"exists\"") ? ADDONCONTA_JA_EXISTIA : ADDONCONTA_ADICIONADO);
  else {
    printf("[addonconta] a conta recusou o addon (HTTP %d)\n", st);
    atomic_store(&resultado, ADDONCONTA_FALHA_SERVIDOR);
  }
  free(r);
  atomic_store(&rodando, 0);
  return NULL;
}

static void *fioRemover(void *u) {
  char *r;
  int st = 0;
  Jsw w;
  (void)u;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_ci(&w, "p_profile_id", perfis_ativo_addons());
  jsw_cs(&w, "p_url", url);
  jsw_cs(&w, "p_name", nome);
  jsw_obj_fim(&w);
  r = sessao_rpc("sync_remove_addon", jsw_texto_final(&w), &st);
  jsw_livre(&w);
  if (r && st >= 200 && st < 300)
    atomic_store(&resultado, strstr(r, "\"removed\": 0") || strstr(r, "\"removed\":0")
                                 ? ADDONCONTA_NAO_ACHOU : ADDONCONTA_REMOVIDO);
  else {
    printf("[addonconta] a conta recusou a remocao (HTTP %d)\n", st);
    atomic_store(&resultado, ADDONCONTA_FALHA_SERVIDOR);
  }
  free(r);
  atomic_store(&rodando, 0);
  return NULL;
}

static int deltaMover;
static void *fioMover(void *u) {
  char *r;
  int st = 0;
  Jsw w;
  (void)u;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_ci(&w, "p_profile_id", perfis_ativo_addons());
  jsw_cs(&w, "p_url", url);
  jsw_cs(&w, "p_name", nome);
  jsw_ci(&w, "p_delta", deltaMover);
  jsw_obj_fim(&w);
  r = sessao_rpc("sync_move_addon", jsw_texto_final(&w), &st);
  jsw_livre(&w);
  if (r && st >= 200 && st < 300) {
    if (strstr(r, "\"edge\"")) atomic_store(&resultado, ADDONCONTA_NA_PONTA);
    else if (strstr(r, "\"moved\": 1") || strstr(r, "\"moved\":1")) atomic_store(&resultado, ADDONCONTA_MOVIDO);
    else atomic_store(&resultado, ADDONCONTA_NAO_ACHOU);
  } else {
    printf("[addonconta] a conta recusou mudar a ordem (HTTP %d)\n", st);
    atomic_store(&resultado, ADDONCONTA_FALHA_SERVIDOR);
  }
  free(r);
  atomic_store(&rodando, 0);
  return NULL;
}

static int soltar(void *(*rotina)(void *)) {
  pthread_t t;
  pthread_attr_t a;
  atomic_store(&rodando, 1);
  pthread_attr_init(&a);
  pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
  if (pthread_create(&t, &a, rotina, NULL)) {
    atomic_store(&rodando, 0);
    atomic_store(&resultado, ADDONCONTA_FALHA_SERVIDOR);
  }
  pthread_attr_destroy(&a);
  return 1;
}

int addonconta_remover(const char *base, const char *nm) {
  const char *bruto;
  char m[AC_URL_MAX];
  if (atomic_load(&rodando)) return 0;
  if (!sessao_logada()) { atomic_store(&resultado, ADDONCONTA_SEM_CONTA); return 1; }
  // URL longa vira apelido na TV (addonurl.h): a conta guarda a URL EXATA.
  snprintf(m, sizeof m, "%s/manifest.json", base ? base : "");
  bruto = nv_longa_bruto(base);
  if (!bruto) bruto = nv_longa_bruto(m);
  snprintf(url, sizeof url, "%s", bruto ? bruto : base ? base : "");
  snprintf(nome, sizeof nome, "%s", nm ? nm : "");
  return soltar(fioRemover);
}

int addonconta_mover(const char *base, const char *nm, int delta) {
  const char *bruto;
  char m[AC_URL_MAX];
  if (atomic_load(&rodando)) return 0;
  if (!sessao_logada()) { atomic_store(&resultado, ADDONCONTA_SEM_CONTA); return 1; }
  snprintf(m, sizeof m, "%s/manifest.json", base ? base : "");
  bruto = nv_longa_bruto(base);
  if (!bruto) bruto = nv_longa_bruto(m);
  snprintf(url, sizeof url, "%s", bruto ? bruto : base ? base : "");
  snprintf(nome, sizeof nome, "%s", nm ? nm : "");
  deltaMover = delta < 0 ? -1 : 1;
  return soltar(fioMover);
}

int addonconta_adicionar(const char *texto) {
  if (atomic_load(&rodando)) return 0;
  if (!sessao_logada()) { atomic_store(&resultado, ADDONCONTA_SEM_CONTA); return 1; }
  if (!normalizar(texto, url, sizeof url)) { atomic_store(&resultado, ADDONCONTA_URL_INVALIDA); return 1; }
  return soltar(fio);
}

int addonconta_rodando(void) { return atomic_load(&rodando); }
int addonconta_resultado(void) { return atomic_exchange(&resultado, ADDONCONTA_NADA); }
const char *addonconta_nome(void) { return nome; }
