// Ver nuviosync.h. Fork Kalidora (GPL v3), sobre o Nuvio Native Legacy.
// SO LEITURA na conta oficial: nenhum sync_push_*, delete ou logout no Nuvio.
#include "nuviosync.h"
#include "ajustes.h"
#include "dados.h"
#include "js.h"
#include "jsw.h"
#include "perfis.h"
#include "plugins.h"
#include "rede.h"
#include "sessao.h"
#include "sync.h"
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>

#define NV_BASE "https://api.nuvio.tv"
// Chave PUBLICAVEL publicada pelo Nuvio em nuvio.tv/docs/server-api (nao e
// segredo; e a que todo cliente publico usa). Nunca uma service_role.
#define NV_CHAVE "sb_publishable_1Clq8rlTVACkdcZuqr6_AD__xUUC_EN"
#define TOK_MAX 2600
#define NV_PERFIS_MAX 6
#define NV_ADD_MAX 64
#define NV_URL_MAX 2100

typedef struct { int indice; int primario; int plugPrim; char nome[64]; } NvPerfil;

static pthread_mutex_t tr = PTHREAD_MUTEX_INITIALIZER;
static int perfilLido = -1;
static int estado;
static char erro[160], email[160];
static char acesso[TOK_MAX], renova[TOK_MAX];
static long long expira;            // epoch s
static int pIndice, pPrimario, pPlugPrim;   // perfil do Nuvio escolhido
static char pNome[64];
static NvPerfil perfis[NV_PERFIS_MAX];
static int nPerfis;
static atomic_int perfisCarregando;
static int seguir;                  // "Manter igual ao Nuvio" (no arquivo do vinculo)
static atomic_int seguindo;         // conferencia automatica em curso

static void apagar(void *p, size_t n) {
  volatile unsigned char *v = (volatile unsigned char *)p;
  while (n--) *v++ = 0;
}

static void arquivo(char *dst, size_t tam, int perfil, const char *sufixo) {
  snprintf(dst, tam, "nuviooficial%s-p%d.txt", sufixo ? sufixo : "", perfil);
}

static void zerarLocked(void) {
  apagar(acesso, sizeof acesso);
  apagar(renova, sizeof renova);
  expira = 0; pIndice = 0; pPrimario = 0; pPlugPrim = 0; seguir = 0; pNome[0] = 0; email[0] = 0;
  nPerfis = 0;
}

// Le o arquivo do perfil local ativo (uma vez por troca de perfil).
static void carregarLocked(void) {
  char nome[64], *txt, *l, *prox;
  int p = perfis_ativo();
  if (perfilLido == p) return;
  perfilLido = p;
  zerarLocked();
  estado = NVS_DESLIGADO; erro[0] = 0;
  arquivo(nome, sizeof nome, p, NULL);
  txt = dados_ler(nome);
  if (!txt) return;
  for (l = txt; l && *l; l = prox) {
    char *eq, *nl = strchr(l, '\n');
    prox = nl ? nl + 1 : NULL;
    if (nl) *nl = 0;
    eq = strchr(l, '=');
    if (!eq) continue;
    *eq++ = 0;
    if (!strcmp(l, "email")) snprintf(email, sizeof email, "%s", eq);
    else if (!strcmp(l, "access")) snprintf(acesso, sizeof acesso, "%s", eq);
    else if (!strcmp(l, "refresh")) snprintf(renova, sizeof renova, "%s", eq);
    else if (!strcmp(l, "exp")) expira = atoll(eq);
    else if (!strcmp(l, "pidx")) pIndice = atoi(eq);
    else if (!strcmp(l, "pprim")) pPrimario = atoi(eq);
    else if (!strcmp(l, "pplug")) pPlugPrim = atoi(eq);
    else if (!strcmp(l, "seguir")) seguir = atoi(eq) != 0;
    else if (!strcmp(l, "pnome")) snprintf(pNome, sizeof pNome, "%s", eq);
  }
  apagar(txt, strlen(txt));
  free(txt);
  if (renova[0]) { estado = NVS_LIGADO; if (pIndice < 1) pIndice = 1; }
}

// 0600 + rename atomico, como o jellyfin.c: tokens nunca legiveis por outros.
static int gravarLocked(void) {
  char nome[64], caminho[640], tmp[660];
  char *txt;
  size_t cap = 2 * TOK_MAX + 600;
  int fd, ok = 0, k;
  if (perfilLido < 0) return 0;
  arquivo(nome, sizeof nome, perfilLido, NULL);
  if (!dados_caminho(caminho, sizeof caminho, nome)) return 0;
  txt = (char *)malloc(cap);
  if (!txt) return 0;
  k = snprintf(txt, cap, "email=%s\naccess=%s\nrefresh=%s\nexp=%lld\npidx=%d\npprim=%d\npplug=%d\nseguir=%d\npnome=%s\n",
               email, acesso, renova, expira, pIndice, pPrimario, pPlugPrim, seguir, pNome);
  if (k > 0 && (size_t)k < cap) {
    snprintf(tmp, sizeof tmp, "%s.tmp", caminho);
    dados_fs_travar();
    fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd >= 0) {
      ok = write(fd, txt, (size_t)k) == (ssize_t)k;
      if (close(fd) != 0) ok = 0;
      if (ok && rename(tmp, caminho) != 0) ok = 0;
      if (!ok) unlink(tmp);
    }
    dados_fs_liberar();
  }
  apagar(txt, cap);
  free(txt);
  return ok;
}

int nuviosync_estado(void) {
  int e;
  pthread_mutex_lock(&tr); carregarLocked(); e = estado; pthread_mutex_unlock(&tr);
  return e;
}
int nuviosync_ativo(void) {
  int s;
  pthread_mutex_lock(&tr); carregarLocked(); s = renova[0] != 0; pthread_mutex_unlock(&tr);
  return s;
}
const char *nuviosync_erro(void) { return erro; }
const char *nuviosync_email(void) {
  pthread_mutex_lock(&tr); carregarLocked(); pthread_mutex_unlock(&tr);
  return email;
}

// --- rede -------------------------------------------------------------------

// POST/GET no Nuvio. `bearer` NULL usa a chave publicavel (login).
static char *nvPost(const char *caminho, const char *corpo, const char *bearer, int *st) {
  char url[400], cabApi[200], *cabAut, *r;
  const char *cab[3];
  size_t n = (bearer ? strlen(bearer) : strlen(NV_CHAVE)) + 40;
  cabAut = (char *)malloc(n);
  if (!cabAut) return NULL;
  snprintf(url, sizeof url, "%s%s", NV_BASE, caminho);
  snprintf(cabApi, sizeof cabApi, "apikey: %s", NV_CHAVE);
  snprintf(cabAut, n, "Authorization: Bearer %s", bearer ? bearer : NV_CHAVE);
  cab[0] = cabApi; cab[1] = cabAut; cab[2] = NULL;
  r = rede_postar_st(url, 25, cab, corpo ? corpo : "{}", st);
  apagar(cabAut, n); free(cabAut);
  return r;
}
static char *nvGet(const char *caminho, const char *bearer, int *st) {
  char url[600], cabApi[200], *cabAut, *r;
  const char *cab[3];
  size_t n = strlen(bearer) + 40;
  cabAut = (char *)malloc(n);
  if (!cabAut) return NULL;
  snprintf(url, sizeof url, "%s%s", NV_BASE, caminho);
  snprintf(cabApi, sizeof cabApi, "apikey: %s", NV_CHAVE);
  snprintf(cabAut, n, "Authorization: Bearer %s", bearer);
  cab[0] = cabApi; cab[1] = cabAut; cab[2] = NULL;
  r = rede_baixar_st(url, 25, cab, st);
  apagar(cabAut, n); free(cabAut);
  return r;
}

// Le access/refresh/expires_in de uma resposta de /auth/v1/token.
static int lerTokens(const char *r, char *a, char *f, long long *exp, char *mail) {
  double ei;
  a[0] = f[0] = 0;
  js_texto(r, NULL, "access_token", a, TOK_MAX);
  js_texto(r, NULL, "refresh_token", f, TOK_MAX);
  ei = js_num(r, NULL, "expires_in", 3600);
  *exp = (long long)time(NULL) + (long long)ei;
  if (mail) { const char *u = strstr(r, "\"user\""); if (u) js_texto(u, NULL, "email", mail, 160); }
  return a[0] && f[0];
}

// Renova com o refresh token. 1 = renovou; 0 = falha de rede; -1 = recusado.
static int renovar(void) {
  char *corpo, *r, *a, *f, ref[TOK_MAX];
  long long exp;
  int st = 0, ok;
  Jsw w;
  pthread_mutex_lock(&tr);
  snprintf(ref, sizeof ref, "%s", renova);
  pthread_mutex_unlock(&tr);
  if (!ref[0]) return -1;
  jsw_iniciar(&w); jsw_obj_ini(&w); jsw_cs(&w, "refresh_token", ref); jsw_obj_fim(&w);
  corpo = strdup(jsw_texto_final(&w));
  jsw_livre(&w);
  r = corpo ? nvPost("/auth/v1/token?grant_type=refresh_token", corpo, NULL, &st) : NULL;
  if (corpo) { apagar(corpo, strlen(corpo)); free(corpo); }
  apagar(ref, sizeof ref);
  if (!r) return 0;
  a = (char *)malloc(TOK_MAX); f = (char *)malloc(TOK_MAX);
  ok = a && f && st >= 200 && st < 300 && lerTokens(r, a, f, &exp, NULL);
  apagar(r, strlen(r)); free(r);
  if (ok) {
    pthread_mutex_lock(&tr);
    snprintf(acesso, sizeof acesso, "%s", a);
    snprintf(renova, sizeof renova, "%s", f);
    expira = exp; estado = NVS_LIGADO;
    gravarLocked();
    pthread_mutex_unlock(&tr);
  } else if (st >= 400 && st < 500) {
    pthread_mutex_lock(&tr);
    estado = NVS_EXPIROU;
    snprintf(erro, sizeof erro, "%s", "Vínculo expirou: vincule de novo");
    pthread_mutex_unlock(&tr);
    printf("[nuviosync] renovacao recusada (HTTP %d)\n", st);
  }
  if (a) { apagar(a, TOK_MAX); free(a); }
  if (f) { apagar(f, TOK_MAX); free(f); }
  return ok ? 1 : (st >= 400 && st < 500) ? -1 : 0;
}

// Copia o token valido (renova antes de vencer). 0 sem vinculo.
static int tokenValido(char *dst) {
  long long exp;
  pthread_mutex_lock(&tr);
  carregarLocked();
  if (!renova[0] || estado == NVS_EXPIROU) { pthread_mutex_unlock(&tr); return 0; }
  exp = expira;
  pthread_mutex_unlock(&tr);
  if (!exp || (long long)time(NULL) > exp - 120) {
    if (renovar() < 0) return 0;
  }
  pthread_mutex_lock(&tr);
  snprintf(dst, TOK_MAX, "%s", acesso);
  pthread_mutex_unlock(&tr);
  return dst[0] != 0;
}

// Pedido autenticado de LEITURA; em 401 renova e repete uma vez.
static char *nvLer(int get, const char *caminho, const char *corpo, int *st) {
  char *tok = (char *)malloc(TOK_MAX), *r = NULL;
  int vez;
  if (!tok) return NULL;
  for (vez = 0; vez < 2; vez++) {
    if (!tokenValido(tok)) break;
    *st = 0;
    r = get ? nvGet(caminho, tok, st) : nvPost(caminho, corpo, tok, st);
    if (*st != 401 || vez) break;
    free(r); r = NULL;
    pthread_mutex_lock(&tr); expira = 0; pthread_mutex_unlock(&tr);
  }
  apagar(tok, TOK_MAX); free(tok);
  return r;
}

// Booleano cru: 1 = true, 0 = false, `padrao` se faltar.
static int jsBool(const char *ini, const char *fim, const char *chave, int padrao) {
  char k[64];
  const char *p;
  size_t L;
  snprintf(k, sizeof k, "\"%s\"", chave);
  L = strlen(k);
  for (p = ini; p && (!fim || p < fim); p++) {
    if (fim && p + L > fim) break;
    if (!strncmp(p, k, L)) {
      p += L;
      while (*p == ' ' || *p == ':' || *p == '	') p++;
      if (!strncmp(p, "true", 4)) return 1;
      if (!strncmp(p, "false", 5)) return 0;
      return padrao;
    }
    if (!*p) break;
  }
  return padrao;
}

// --- perfis -------------------------------------------------------------------

static int lerPerfis(const char *r, NvPerfil *v, int max) {
  const char *e = js_raiz_array(r);
  int n = 0;
  while (e && n < max) {
    const char *f = js_fim(e);
    NvPerfil p;
    memset(&p, 0, sizeof p);
    p.indice = (int)js_num(e, f, "profile_index", 0);
    js_texto(e, f, "name", p.nome, sizeof p.nome);
    p.primario = jsBool(e, f, "uses_primary_addons", 0);
    p.plugPrim = jsBool(e, f, "uses_primary_plugins", 0);
    if (p.indice >= 1 && p.indice <= 6) v[n++] = p;
    e = js_prox(f);
  }
  // Em ordem de indice.
  { int i, j;
    for (i = 1; i < n; i++) for (j = i; j > 0 && v[j].indice < v[j - 1].indice; j--) {
      NvPerfil t = v[j]; v[j] = v[j - 1]; v[j - 1] = t; } }
  return n;
}

static void puxarPerfis(int escolherSozinho) {
  char *r;
  int st = 0, n, i, achou = -1;
  NvPerfil v[NV_PERFIS_MAX];
  r = nvLer(0, "/rest/v1/rpc/sync_pull_profiles", "{}", &st);
  if (!r || st < 200 || st >= 300) {
    printf("[nuviosync] perfis: HTTP %d\n", st);
    free(r);
    return;
  }
  n = lerPerfis(r, v, NV_PERFIS_MAX);
  free(r);
  pthread_mutex_lock(&tr);
  memcpy(perfis, v, sizeof v);
  nPerfis = n;
  for (i = 0; i < n; i++) if (v[i].indice == pIndice) achou = i;
  if (achou < 0 && n > 0) {
    // Sem escolha valida: o perfil do Nuvio com o mesmo numero deste perfil
    // local; senao o primeiro.
    int alvo = escolherSozinho ? perfis_ativo() : 1;
    achou = 0;
    for (i = 0; i < n; i++) if (v[i].indice == alvo) achou = i;
  }
  if (achou >= 0) {
    pIndice = v[achou].indice; pPrimario = v[achou].primario; pPlugPrim = v[achou].plugPrim;
    snprintf(pNome, sizeof pNome, "%s", v[achou].nome);
    gravarLocked();
  }
  pthread_mutex_unlock(&tr);
  printf("[nuviosync] %d perfil(is) no Nuvio; usando o %d\n", n, pIndice);
}

static void *fioPerfis(void *u) {
  (void)u;
  puxarPerfis(0);
  atomic_store(&perfisCarregando, 0);
  return NULL;
}

static void soltar(void *(*f)(void *), void *arg) {
  pthread_t t;
  pthread_attr_t a;
  pthread_attr_init(&a);
  pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
  pthread_create(&t, &a, f, arg);
  pthread_attr_destroy(&a);
}

int nuviosync_perfis_carregando(void) { return atomic_load(&perfisCarregando); }
void nuviosync_perfis_recarregar(void) {
  if (!nuviosync_ativo() || atomic_exchange(&perfisCarregando, 1)) return;
  soltar(fioPerfis, NULL);
}
int nuviosync_perfis_n(void) { int n; pthread_mutex_lock(&tr); n = nPerfis; pthread_mutex_unlock(&tr); return n; }
int nuviosync_perfil_indice(void) {
  int i;
  pthread_mutex_lock(&tr); carregarLocked(); i = renova[0] ? pIndice : 0; pthread_mutex_unlock(&tr);
  return i;
}
const char *nuviosync_perfil_nome(void) {
  pthread_mutex_lock(&tr); carregarLocked(); pthread_mutex_unlock(&tr);
  return pNome;
}
void nuviosync_perfil_proximo(void) {
  int i, k = -1;
  pthread_mutex_lock(&tr);
  carregarLocked();
  if (nPerfis > 0) {
    for (i = 0; i < nPerfis; i++) if (perfis[i].indice == pIndice) k = i;
    k = (k + 1) % nPerfis;
    pIndice = perfis[k].indice; pPrimario = perfis[k].primario; pPlugPrim = perfis[k].plugPrim;
    snprintf(pNome, sizeof pNome, "%s", perfis[k].nome);
    gravarLocked();
  }
  pthread_mutex_unlock(&tr);
}

// --- login ----------------------------------------------------------------------

typedef struct { char email[160]; char senha[200]; } Pedido;

static void *fioEntrar(void *u) {
  Pedido *p = (Pedido *)u;
  char *corpo, *r, *a, *f, mail[160];
  long long exp;
  int st = 0, ok;
  Jsw w;
  jsw_iniciar(&w); jsw_obj_ini(&w);
  jsw_cs(&w, "email", p->email); jsw_cs(&w, "password", p->senha);
  jsw_obj_fim(&w);
  corpo = strdup(jsw_texto_final(&w));
  apagar((void *)jsw_texto_final(&w), strlen(jsw_texto_final(&w)));
  jsw_livre(&w);
  apagar(p->senha, sizeof p->senha);
  r = corpo ? nvPost("/auth/v1/token?grant_type=password", corpo, NULL, &st) : NULL;
  if (corpo) { apagar(corpo, strlen(corpo)); free(corpo); }
  a = (char *)malloc(TOK_MAX); f = (char *)malloc(TOK_MAX);
  snprintf(mail, sizeof mail, "%s", p->email);
  ok = r && a && f && st >= 200 && st < 300 && lerTokens(r, a, f, &exp, mail);
  pthread_mutex_lock(&tr);
  if (ok) {
    snprintf(acesso, sizeof acesso, "%s", a);
    snprintf(renova, sizeof renova, "%s", f);
    expira = exp;
    snprintf(email, sizeof email, "%s", mail);
    estado = NVS_LIGADO; erro[0] = 0;
    gravarLocked();
  } else {
    estado = NVS_ERRO;
    snprintf(erro, sizeof erro, "%s",
             !r ? "O Nuvio não respondeu. Tente de novo."
             : (st == 400 || st == 401) ? "E-mail ou senha incorretos"
             : st == 429 ? "Muitas tentativas. Espere um pouco."
             : "O Nuvio recusou o login");
  }
  pthread_mutex_unlock(&tr);
  printf("[nuviosync] login: HTTP %d %s\n", st, ok ? "ok" : "falhou");
  if (r) { apagar(r, strlen(r)); free(r); }
  if (a) { apagar(a, TOK_MAX); free(a); }
  if (f) { apagar(f, TOK_MAX); free(f); }
  apagar(p, sizeof *p); free(p);
  if (ok) { puxarPerfis(1); }
  return NULL;
}

void nuviosync_entrar(const char *mail, char *senha) {
  Pedido *p;
  if (!mail || !mail[0] || !senha || !senha[0]) { if (senha) apagar(senha, strlen(senha)); return; }
  p = (Pedido *)calloc(1, sizeof *p);
  if (!p) { apagar(senha, strlen(senha)); return; }
  snprintf(p->email, sizeof p->email, "%s", mail);
  snprintf(p->senha, sizeof p->senha, "%s", senha);
  apagar(senha, strlen(senha));
  pthread_mutex_lock(&tr);
  carregarLocked();
  estado = NVS_ENTRANDO; erro[0] = 0;
  pthread_mutex_unlock(&tr);
  soltar(fioEntrar, p);
}

void nuviosync_desvincular(void) {
  char nome[64];
  pthread_mutex_lock(&tr);
  carregarLocked();
  zerarLocked();
  estado = NVS_DESLIGADO; erro[0] = 0;
  if (perfilLido >= 0) {
    arquivo(nome, sizeof nome, perfilLido, NULL); dados_apagar(nome);
    arquivo(nome, sizeof nome, perfilLido, "-cw"); dados_apagar(nome);
    arquivo(nome, sizeof nome, perfilLido, "-vistos"); dados_apagar(nome);
  }
  pthread_mutex_unlock(&tr);
  printf("[nuviosync] vinculo apagado deste perfil (nada enviado ao Nuvio)\n");
}

// --- continuar assistindo -------------------------------------------------------

// Cache em memoria por 90 s: a descoberta refaz a fileira muitas vezes.
static char *cacheProg, *cacheVistos;
static long long cacheEm;
static int cachePerfil = -1, cacheNuvio = -1;

static char *lerDisco(const char *suf) {
  char nome[64];
  arquivo(nome, sizeof nome, perfis_ativo(), suf);
  return dados_ler(nome);
}
static void gravarDisco(const char *suf, const char *txt) {
  char nome[64];
  arquivo(nome, sizeof nome, perfis_ativo(), suf);
  dados_gravar(nome, txt);
}

static void buscarCw(char **prog, char **vistos) {
  char corpo[160], *r1, *r2;
  int st1 = 0, st2 = 0, pidx = nuviosync_perfil_indice();
  long long agora = (long long)time(NULL);
  *prog = *vistos = NULL;
  pthread_mutex_lock(&tr);
  if (cacheProg && cacheVistos && cachePerfil == perfis_ativo() && cacheNuvio == pidx &&
      agora - cacheEm < 90) {
    *prog = strdup(cacheProg); *vistos = strdup(cacheVistos);
    pthread_mutex_unlock(&tr);
    return;
  }
  pthread_mutex_unlock(&tr);
  snprintf(corpo, sizeof corpo, "{\"p_profile_id\":%d,\"p_limit\":200}", pidx);
  r1 = nvLer(0, "/rest/v1/rpc/sync_pull_watch_progress", corpo, &st1);
  snprintf(corpo, sizeof corpo, "{\"p_profile_id\":%d,\"p_page\":1,\"p_page_size\":3000}", pidx);
  r2 = nvLer(0, "/rest/v1/rpc/sync_pull_watched_items", corpo, &st2);
  if (r1 && st1 >= 200 && st1 < 300 && r2 && st2 >= 200 && st2 < 300) {
    gravarDisco("-cw", r1);
    gravarDisco("-vistos", r2);
    pthread_mutex_lock(&tr);
    free(cacheProg); free(cacheVistos);
    cacheProg = strdup(r1); cacheVistos = strdup(r2);
    cacheEm = agora; cachePerfil = perfis_ativo(); cacheNuvio = pidx;
    pthread_mutex_unlock(&tr);
    *prog = r1; *vistos = r2;
    return;
  }
  printf("[nuviosync] continuar: progresso HTTP %d, vistos HTTP %d; usando a copia do disco\n", st1, st2);
  free(r1); free(r2);
  *prog = lerDisco("-cw");
  *vistos = lerDisco("-vistos");
}

typedef struct { char id[64]; int t, e; long long ms; } Visto;

static int vistoTem(const Visto *v, int n, const char *id, int t, int e) {
  int i;
  for (i = 0; i < n; i++) if (v[i].t == t && v[i].e == e && !strcmp(v[i].id, id)) return 1;
  return 0;
}

int nuviosync_continuar(CatItem *saida, int max, char (*seeds)[64], int *nSeeds, int maxSeeds) {
  char *prog = NULL, *vis = NULL;
  const char *e;
  Visto *vv;
  int nV = 0, capV = 6000, n = 0, nPaus = 0, i, j, concl = ajustes_cw_concluido();
  int maisAlto = ajustes_cw_do_episodio_mais_alto();
  *nSeeds = 0;
  if (!nuviosync_ativo() || max <= 0) return 0;
  buscarCw(&prog, &vis);
  if (!prog && !vis) return 0;
  vv = (Visto *)malloc(sizeof *vv * (size_t)capV);
  if (!vv) { free(prog); free(vis); return 0; }
  // 1) Vistos (historico), mais recente primeiro.
  for (e = vis ? js_raiz_array(vis) : NULL; e && nV < capV; ) {
    const char *f = js_fim(e);
    Visto x; char tipo[16] = "";
    memset(&x, 0, sizeof x);
    js_texto(e, f, "content_id", x.id, sizeof x.id);
    js_texto(e, f, "content_type", tipo, sizeof tipo);
    x.t = (int)js_num(e, f, "season", -1);
    x.e = (int)js_num(e, f, "episode", -1);
    x.ms = (long long)js_num(e, f, "watched_at", 0);
    if (x.id[0] && strcmp(tipo, "movie") && x.e > 0) vv[nV++] = x;
    e = js_prox(f);
  }
  // 2) Progresso, last_watched DESC. A primeira linha de cada obra decide.
  for (e = prog ? js_raiz_array(prog) : NULL; e; ) {
    const char *f = js_fim(e);
    char id[64] = "", tipo[16] = "";
    double pos, dur;
    int t, ep, pct, ja = 0;
    long long ms;
    js_texto(e, f, "content_id", id, sizeof id);
    js_texto(e, f, "content_type", tipo, sizeof tipo);
    t = (int)js_num(e, f, "season", -1);
    ep = (int)js_num(e, f, "episode", -1);
    pos = js_num(e, f, "position", 0);
    dur = js_num(e, f, "duration", 0);
    ms = (long long)js_num(e, f, "last_watched", 0);
    e = js_prox(f);
    if (!id[0] || dur < 60000.0) continue;
    pct = (int)(100.0 * pos / dur);
    if (pct > 100) pct = 100;
    // Terminado conta como visto (o servidor so cria o visto em 90%).
    if (pct >= concl) {
      if (strcmp(tipo, "movie") && ep > 0 && nV < capV) {
        Visto x; memset(&x, 0, sizeof x);
        snprintf(x.id, sizeof x.id, "%s", id); x.t = t; x.e = ep; x.ms = ms;
        vv[nV++] = x;
      }
      continue;
    }
    for (j = 0; j < n && !ja; j++) {
      size_t L = strlen(id);
      ja = !strncmp(saida[j].imdb, id, L) && (saida[j].imdb[L] == 0 || saida[j].imdb[L] == ':');
    }
    if (ja || n >= max) continue;
    { CatItem *d = &saida[n++];
      memset(d, 0, sizeof *d);
      if (strcmp(tipo, "movie") && ep > 0) {
        snprintf(d->imdb, sizeof d->imdb, "%s:%d:%d", id, t >= 0 ? t : 1, ep);
        snprintf(d->tipo, sizeof d->tipo, "series");
        d->temporada = t >= 0 ? t : 1; d->episodio = ep;
      } else {
        snprintf(d->imdb, sizeof d->imdb, "%s", id);
        snprintf(d->tipo, sizeof d->tipo, "movie");
      }
      d->progresso = pct < 1 ? 1 : pct;
      d->restanteMin = (int)((dur - pos) / 60000.0 + 0.5);
      d->retomadoMs = ms; }
  }
  nPaus = n;
  // 3) "A seguir": por serie (que nao esta pausada), o episodio depois do
  // ultimo visto (ou do mais alto, se o ajuste pede), pulando os ja vistos.
  // O enfeite (trakt.c) confere se existe e vira a temporada quando preciso.
  for (i = 0; i < nV && n < max && *nSeeds < maxSeeds; i++) {
    int k, ja = 0, t, ep, voltas;
    long long ms = vv[i].ms;
    for (k = 0; k < i && !ja; k++) ja = !strcmp(vv[k].id, vv[i].id);   // serie ja tratada
    if (ja) continue;
    for (k = 0; k < n && !ja; k++) {
      size_t L = strlen(vv[i].id);
      ja = !strncmp(saida[k].imdb, vv[i].id, L) && saida[k].imdb[L] == ':';
    }
    if (ja) continue;
    t = vv[i].t; ep = vv[i].e;
    if (maisAlto)
      for (k = i + 1; k < nV; k++)
        if (!strcmp(vv[k].id, vv[i].id) && (vv[k].t > t || (vv[k].t == t && vv[k].e > ep))) {
          t = vv[k].t; ep = vv[k].e; }
    if (t < 1) continue;   // especiais (temporada 0) nao semeiam
    ep++;
    for (voltas = 0; voltas < 400 && vistoTem(vv, nV, vv[i].id, t, ep); voltas++) ep++;
    { CatItem *d = &saida[n++];
      memset(d, 0, sizeof *d);
      snprintf(d->imdb, sizeof d->imdb, "%s:%d:%d", vv[i].id, t, ep);
      snprintf(d->tipo, sizeof d->tipo, "series");
      d->temporada = t; d->episodio = ep;
      d->progresso = 0;
      d->retomadoMs = ms;
      snprintf(seeds[(*nSeeds)++], 64, "%s", d->imdb); }
  }
  printf("[nuviosync] continuar: %d pausado(s), %d a seguir (de %d vistos)\n", nPaus, *nSeeds, nV);
  free(vv); free(prog); free(vis);
  return n;
}

// --- add-ons --------------------------------------------------------------------

typedef struct { char url[NV_URL_MAX]; char nome[160]; int ligado; } Addon;

static atomic_int addEstado, addModo;
static char addResumo[400];
static Addon *nvLista, *minhaLista;
static int nNv, nMinha, nNovos, nDesligados;
static int perfilDaConta;   // perfil da conta propria cujos add-ons mudam

// Compara manifestos: minusculas, sem "/manifest.json" e sem "/" no fim.
static void chaveUrl(const char *u, char *d, size_t tam) {
  size_t n, i;
  snprintf(d, tam, "%s", u ? u : "");
  for (i = 0; d[i]; i++) d[i] = (char)tolower((unsigned char)d[i]);
  n = strlen(d);
  if (n >= 14 && !strcmp(d + n - 14, "/manifest.json")) d[n -= 14] = 0;
  while (n && d[n - 1] == '/') d[--n] = 0;
  if (!strncmp(d, "stremio://", 10)) memmove(d, d + 10, strlen(d + 10) + 1);
  else if (!strncmp(d, "https://", 8)) memmove(d, d + 8, strlen(d + 8) + 1);
  else if (!strncmp(d, "http://", 7)) memmove(d, d + 7, strlen(d + 7) + 1);
}

static int lerAddons(const char *r, Addon *v, int max) {
  const char *e = r ? js_raiz_array(r) : NULL;
  int n = 0;
  while (e && n < max) {
    const char *f = js_fim(e);
    memset(&v[n], 0, sizeof v[n]);
    js_texto(e, f, "url", v[n].url, sizeof v[n].url);
    js_texto(e, f, "name", v[n].nome, sizeof v[n].nome);
    v[n].ligado = jsBool(e, f, "enabled", 1);
    if (v[n].url[0]) n++;
    e = js_prox(f);
  }
  return n;
}

static int temNa(const Addon *v, int n, const char *url) {
  char a[NV_URL_MAX], b[NV_URL_MAX];
  int i;
  chaveUrl(url, a, sizeof a);
  for (i = 0; i < n; i++) { chaveUrl(v[i].url, b, sizeof b); if (!strcmp(a, b)) return 1; }
  return 0;
}

static void juntarNomes(char *dst, size_t tam, int soNovos) {
  int i, k = 0;
  size_t u = strlen(dst);
  for (i = 0; i < nNv && u + 4 < tam; i++) {
    if (!nvLista[i].ligado) continue;
    if (soNovos && temNa(minhaLista, nMinha, nvLista[i].url)) continue;
    if (k == 6) { snprintf(dst + u, tam - u, "…"); return; }
    u += (size_t)snprintf(dst + u, tam - u, "%s%s", k ? ", " : "",
                          nvLista[i].nome[0] ? nvLista[i].nome : nvLista[i].url);
    if (u >= tam) { dst[tam - 1] = 0; return; }
    k++;
  }
}

static char *lerMinha(int perfil, int *st) {
  char consulta[200], dono[120];
  dono[0] = 0;
  if (perfis_dono()[0]) snprintf(dono, sizeof dono, "user_id=eq.%s&", perfis_dono());
  snprintf(consulta, sizeof consulta,
           "%sprofile_id=eq.%d&select=url,name,enabled,sort_order&order=sort_order.asc", dono, perfil);
  return sessao_tabela("addons", consulta, st);
}

static void *fioPreparar(void *u) {
  char cam[200], *r1, *r2;
  int st1 = 0, st2 = 0, i, ligados = 0, nvPerf;
  (void)u;
  nvPerf = nuviosync_perfil_indice();
  pthread_mutex_lock(&tr);
  if (pPrimario) nvPerf = 1;   // perfil do Nuvio que usa os add-ons do principal
  pthread_mutex_unlock(&tr);
  snprintf(cam, sizeof cam, "/rest/v1/addons?select=url,name,enabled,sort_order&profile_id=eq.%d&order=sort_order", nvPerf);
  r1 = nvLer(1, cam, NULL, &st1);
  perfilDaConta = perfis_ativo_addons();
  r2 = sessao_logada() ? lerMinha(perfilDaConta, &st2) : NULL;
  if (!r1 || st1 < 200 || st1 >= 300 || !r2 || st2 < 200 || st2 >= 300) {
    snprintf(addResumo, sizeof addResumo, "%s",
             !sessao_logada() ? "Entre na sua conta do app primeiro."
             : (!r1 || st1 < 200 || st1 >= 300) ? "Não deu para ler os add-ons do Nuvio."
             : "Não deu para ler os seus add-ons atuais.");
    printf("[nuviosync] add-ons: Nuvio HTTP %d, conta HTTP %d\n", st1, st2);
    free(r1); free(r2);
    atomic_store(&addEstado, NVA_ERRO);
    return NULL;
  }
  nNv = lerAddons(r1, nvLista, NV_ADD_MAX);
  nMinha = lerAddons(r2, minhaLista, NV_ADD_MAX);
  free(r1); free(r2);
  nNovos = nDesligados = 0;
  for (i = 0; i < nNv; i++) {
    if (!nvLista[i].ligado) { nDesligados++; continue; }
    ligados++;
    if (!temNa(minhaLista, nMinha, nvLista[i].url)) nNovos++;
  }
  if (!ligados) {
    snprintf(addResumo, sizeof addResumo, "%s", "O Nuvio não tem add-ons ligados neste perfil. Nada a fazer.");
    atomic_store(&addEstado, NVA_ERRO);
    return NULL;
  }
  if (atomic_load(&addModo) == 0) {
    if (!nNovos) {
      snprintf(addResumo, sizeof addResumo, "Você já tem todos os %d add-ons do Nuvio.", ligados);
      atomic_store(&addEstado, NVA_ERRO);
      return NULL;
    }
    snprintf(addResumo, sizeof addResumo, "OK de novo para somar %d: ", nNovos);
    juntarNomes(addResumo, sizeof addResumo, 1);
  } else {
    snprintf(addResumo, sizeof addResumo, "OK de novo: seus %d add-ons viram os %d do Nuvio: ", nMinha, ligados);
    juntarNomes(addResumo, sizeof addResumo, 0);
  }
  printf("[nuviosync] add-ons: %d no Nuvio (%d desligados), %d na conta, %d novos\n",
         nNv, nDesligados, nMinha, nNovos);
  atomic_store(&addEstado, NVA_PRONTO);
  return NULL;
}

// Escritas SO na conta PROPRIA (sessao_rpc = Supabase do fork).
static int contaAdicionar(const Addon *a) {
  char url[NV_URL_MAX + 20], *r;
  size_t n;
  int st = 0, ok;
  Jsw w;
  snprintf(url, sizeof url, "%s", a->url);
  n = strlen(url);
  if (!strncasecmp(url, "stremio://", 10)) {
    char c[NV_URL_MAX + 20]; snprintf(c, sizeof c, "https://%s", url + 10); snprintf(url, sizeof url, "%s", c);
    n = strlen(url);
  }
  if (!(n > 5 && !strcasecmp(url + n - 5, ".json"))) {
    while (n && url[n - 1] == '/') url[--n] = 0;
    if (n + 15 < sizeof url) strcat(url, "/manifest.json");
  }
  jsw_iniciar(&w); jsw_obj_ini(&w);
  jsw_ci(&w, "p_profile_id", perfilDaConta);
  jsw_cs(&w, "p_url", url);
  jsw_cs(&w, "p_name", a->nome);
  jsw_obj_fim(&w);
  r = sessao_rpc("sync_add_addon", jsw_texto_final(&w), &st);
  jsw_livre(&w);
  ok = r && st >= 200 && st < 300;
  if (!ok) printf("[nuviosync] conta recusou adicionar (HTTP %d)\n", st);
  free(r);
  return ok;
}
static int contaRemover(const Addon *a) {
  char *r;
  int st = 0, ok;
  Jsw w;
  jsw_iniciar(&w); jsw_obj_ini(&w);
  jsw_ci(&w, "p_profile_id", perfilDaConta);
  jsw_cs(&w, "p_url", a->url);
  jsw_cs(&w, "p_name", a->nome);
  jsw_obj_fim(&w);
  r = sessao_rpc("sync_remove_addon", jsw_texto_final(&w), &st);
  jsw_livre(&w);
  ok = r && st >= 200 && st < 300;
  if (!ok) printf("[nuviosync] conta recusou remover (HTTP %d)\n", st);
  free(r);
  return ok;
}

static void copiaNome(char *d, size_t tam) { arquivo(d, tam, perfis_ativo(), "-addons-copia"); }

static int gravarCopiaDe(const Addon *lst, int qtd) {
  char nome[64], *txt;
  size_t cap = (size_t)qtd * (NV_URL_MAX + 200) + 64, u = 0;
  int i, ok;
  txt = (char *)malloc(cap);
  if (!txt) return 0;
  u += (size_t)snprintf(txt, cap, "quando=%lld\n", (long long)time(NULL));
  for (i = 0; i < qtd && u < cap; i++)
    u += (size_t)snprintf(txt + u, cap - u, "%d\t%s\t%s\n", lst[i].ligado, lst[i].url, lst[i].nome);
  copiaNome(nome, sizeof nome);
  ok = dados_gravar(nome, txt);
  // URL de add-on pode levar chave (debrid, Plex): so o app le a copia.
  { char caminho[640]; if (ok && dados_caminho(caminho, sizeof caminho, nome)) chmod(caminho, 0600); }
  apagar(txt, cap);
  free(txt);
  return ok;
}

static int gravarCopia(void) { return gravarCopiaDe(minhaLista, nMinha); }

static int lerCopia(Addon *v, int max, long long *quando) {
  char nome[64], *txt, *l, *prox;
  int n = 0;
  copiaNome(nome, sizeof nome);
  txt = dados_ler(nome);
  if (quando) *quando = 0;
  if (!txt) return 0;
  for (l = txt; l && *l && n < max; l = prox) {
    char *nl = strchr(l, '\n'), *t1, *t2;
    prox = nl ? nl + 1 : NULL;
    if (nl) *nl = 0;
    if (!strncmp(l, "quando=", 7)) { if (quando) *quando = atoll(l + 7); continue; }
    t1 = strchr(l, '\t'); if (!t1) continue;
    t2 = strchr(t1 + 1, '\t'); if (!t2) continue;
    *t1 = 0; *t2 = 0;
    memset(&v[n], 0, sizeof v[n]);
    v[n].ligado = atoi(l);
    snprintf(v[n].url, sizeof v[n].url, "%s", t1 + 1);
    snprintf(v[n].nome, sizeof v[n].nome, "%s", t2 + 1);
    if (v[n].url[0]) n++;
  }
  free(txt);
  return n;
}

static void *fioAplicar(void *u) {
  int i, falhas = 0, feitos = 0, modo = atomic_load(&addModo);
  (void)u;
  if (modo == 1) {
    if (!gravarCopia()) {
      snprintf(addResumo, sizeof addResumo, "%s", "Não deu para guardar a cópia. Nada foi trocado.");
      atomic_store(&addEstado, NVA_ERRO);
      return NULL;
    }
    for (i = 0; i < nMinha; i++) if (!contaRemover(&minhaLista[i])) falhas++;
  }
  for (i = 0; i < nNv; i++) {
    if (!nvLista[i].ligado) continue;
    if (modo == 0 && temNa(minhaLista, nMinha, nvLista[i].url)) continue;
    if (contaAdicionar(&nvLista[i])) feitos++; else falhas++;
  }
  sync_manual_addons();
  if (falhas)
    snprintf(addResumo, sizeof addResumo, "Feito com %d falha(s): %d add-on(s) entraram.%s", falhas, feitos,
             modo ? " Use Restaurar se precisar." : "");
  else
    snprintf(addResumo, sizeof addResumo, modo ? "Pronto: agora você tem os %d add-ons do Nuvio."
                                              : "Pronto: %d add-on(s) do Nuvio somados.", feitos);
  printf("[nuviosync] add-ons aplicados (modo %d): %d ok, %d falhas\n", modo, feitos, falhas);
  atomic_store(&addEstado, NVA_FEITO);
  return NULL;
}

static void *fioRestaurar(void *u) {
  Addon *copia = (Addon *)calloc(NV_ADD_MAX, sizeof *copia);
  char *r;
  int st = 0, n, i, falhas = 0;
  (void)u;
  if (!copia) { atomic_store(&addEstado, NVA_ERRO); return NULL; }
  n = lerCopia(copia, NV_ADD_MAX, NULL);
  perfilDaConta = perfis_ativo_addons();
  r = n > 0 && sessao_logada() ? lerMinha(perfilDaConta, &st) : NULL;
  if (n <= 0 || !r || st < 200 || st >= 300) {
    snprintf(addResumo, sizeof addResumo, "%s", n <= 0 ? "Não há cópia para restaurar." : "Não deu para ler os seus add-ons atuais.");
    free(r); free(copia);
    atomic_store(&addEstado, NVA_ERRO);
    return NULL;
  }
  nMinha = lerAddons(r, minhaLista, NV_ADD_MAX);
  free(r);
  for (i = 0; i < nMinha; i++) if (!contaRemover(&minhaLista[i])) falhas++;
  for (i = 0; i < n; i++) if (!contaAdicionar(&copia[i])) falhas++;
  free(copia);
  sync_manual_addons();
  snprintf(addResumo, sizeof addResumo, falhas ? "Restaurado com %d falha(s)." : "Pronto: add-ons anteriores de volta.", falhas);
  printf("[nuviosync] add-ons restaurados: %d, falhas %d\n", n, falhas);
  atomic_store(&addEstado, NVA_FEITO);
  return NULL;
}

static int listas(void) {
  if (!nvLista) nvLista = (Addon *)calloc(NV_ADD_MAX, sizeof *nvLista);
  if (!minhaLista) minhaLista = (Addon *)calloc(NV_ADD_MAX, sizeof *minhaLista);
  return nvLista && minhaLista;
}

void nuviosync_addons_preparar(int modo) {
  int e = atomic_load(&addEstado);
  if (e == NVA_LENDO || e == NVA_APLICANDO || atomic_load(&seguindo) || !listas()) return;
  if (!nuviosync_ativo()) {
    snprintf(addResumo, sizeof addResumo, "%s", "Vincule o Nuvio oficial primeiro.");
    atomic_store(&addEstado, NVA_ERRO);
    return;
  }
  atomic_store(&addModo, modo ? 1 : 0);
  snprintf(addResumo, sizeof addResumo, "%s", "Lendo os add-ons do Nuvio…");
  atomic_store(&addEstado, NVA_LENDO);
  soltar(fioPreparar, NULL);
}
int nuviosync_addons_estado(void) { return atomic_load(&addEstado); }
int nuviosync_addons_modo(void) { return atomic_load(&addModo); }
const char *nuviosync_addons_resumo(void) { return addResumo; }
void nuviosync_addons_aplicar(void) {
  if (atomic_load(&addEstado) != NVA_PRONTO) return;
  snprintf(addResumo, sizeof addResumo, "%s", "Aplicando…");
  atomic_store(&addEstado, NVA_APLICANDO);
  soltar(fioAplicar, NULL);
}
void nuviosync_addons_restaurar(void) {
  int e = atomic_load(&addEstado);
  if (e == NVA_LENDO || e == NVA_APLICANDO || atomic_load(&seguindo) || !listas()) return;
  atomic_store(&addModo, 2);
  snprintf(addResumo, sizeof addResumo, "%s", "Restaurando…");
  atomic_store(&addEstado, NVA_APLICANDO);
  soltar(fioRestaurar, NULL);
}
int nuviosync_addons_tem_copia(void) {
  return strcmp(nuviosync_addons_copia_resumo(), "sem cópia") != 0;
}
const char *nuviosync_addons_copia_resumo(void) {
  static char b[120];
  static Addon tmp[NV_ADD_MAX];
  static long long lido;
  static int nLido;
  long long q, agora = (long long)time(NULL);
  int n;
  if (lido && agora - lido < 2) return nLido > 0 ? b : "sem cópia";
  lido = agora;
  n = nLido = lerCopia(tmp, NV_ADD_MAX, &q);
  if (n <= 0) return "sem cópia";
  { time_t t = (time_t)q; struct tm m;
    localtime_r(&t, &m);
    snprintf(b, sizeof b, "cópia de %02d/%02d %02d:%02d (%d add-ons)", m.tm_mday, m.tm_mon + 1, m.tm_hour, m.tm_min, n); }
  return b;
}
void nuviosync_addons_soltar(void) {
  int e = atomic_load(&addEstado);
  if (e != NVA_LENDO && e != NVA_APLICANDO) atomic_store(&addEstado, NVA_NADA);
}

// --- plugins (tabela `plugins` do Nuvio: NAO documentada na API publica; so GET) ---

typedef struct { char url[600]; char nome[96]; char tipo[24]; int ligado; } NvPlug;
static atomic_int plugEstado;
static char plugResumo[400];
static NvPlug plugLista[PLUG_REPOS_MAX];
static int nPlug;

static int temPlugLocal(const NvPlug *x) {
  int i, n = plugins_n_repos();
  char a[700], b[700];
  chaveUrl(x->url, a, sizeof a);
  for (i = 0; i < n; i++) {
    PlugRepo r;
    if (!plugins_repo(i, &r)) continue;
    chaveUrl(r.url, b, sizeof b);
    if (!strcmp(a, b)) return 1;
  }
  return 0;
}

static void *fioPlugPreparar(void *u) {
  char cam[240], *r;
  int st = 0, perfil, novos = 0, i, k = 0;
  size_t w;
  const char *e;
  (void)u;
  perfil = nuviosync_perfil_indice();
  pthread_mutex_lock(&tr);
  if (pPlugPrim) perfil = 1;   // perfil do Nuvio que usa os plugins do principal
  pthread_mutex_unlock(&tr);
  snprintf(cam, sizeof cam, "/rest/v1/plugins?select=url,name,enabled,repo_type,sort_order&profile_id=eq.%d&order=sort_order.asc", perfil);
  r = nvLer(1, cam, NULL, &st);
  if (!r || st < 200 || st >= 300) {
    snprintf(plugResumo, sizeof plugResumo, "%s", "Não deu para ler os plugins do Nuvio.");
    printf("[nuviosync] plugins: HTTP %d\n", st);
    free(r);
    atomic_store(&plugEstado, NVA_ERRO);
    return NULL;
  }
  nPlug = 0;
  for (e = js_raiz_array(r); e && nPlug < PLUG_REPOS_MAX; ) {
    const char *f = js_fim(e);
    NvPlug *x = &plugLista[nPlug];
    memset(x, 0, sizeof *x);
    js_texto(e, f, "url", x->url, sizeof x->url);
    js_texto(e, f, "name", x->nome, sizeof x->nome);
    js_texto(e, f, "repo_type", x->tipo, sizeof x->tipo);
    x->ligado = jsBool(e, f, "enabled", 1);
    if (x->url[0]) nPlug++;
    e = js_prox(f);
  }
  free(r);
  for (i = 0; i < nPlug; i++) if (!temPlugLocal(&plugLista[i])) novos++;
  if (!nPlug) {
    snprintf(plugResumo, sizeof plugResumo, "%s", "O Nuvio não tem plugins neste perfil.");
    atomic_store(&plugEstado, NVA_ERRO);
    return NULL;
  }
  if (!novos) {
    snprintf(plugResumo, sizeof plugResumo, "Você já tem os %d repositórios de plugins do Nuvio.", nPlug);
    atomic_store(&plugEstado, NVA_ERRO);
    return NULL;
  }
  w = (size_t)snprintf(plugResumo, sizeof plugResumo, "OK de novo para somar %d: ", novos);
  for (i = 0; i < nPlug && w + 4 < sizeof plugResumo; i++) {
    if (temPlugLocal(&plugLista[i])) continue;
    w += (size_t)snprintf(plugResumo + w, sizeof plugResumo - w, "%s%s", k++ ? ", " : "",
                          plugLista[i].nome[0] ? plugLista[i].nome : plugLista[i].url);
  }
  printf("[nuviosync] plugins: %d no Nuvio, %d novos\n", nPlug, novos);
  atomic_store(&plugEstado, NVA_PRONTO);
  return NULL;
}

void nuviosync_plugins_preparar(void) {
  int e = atomic_load(&plugEstado);
  if (e == NVA_LENDO) return;
  if (!nuviosync_ativo()) {
    snprintf(plugResumo, sizeof plugResumo, "%s", "Vincule o Nuvio oficial primeiro.");
    atomic_store(&plugEstado, NVA_ERRO);
    return;
  }
  snprintf(plugResumo, sizeof plugResumo, "%s", "Lendo os plugins do Nuvio…");
  atomic_store(&plugEstado, NVA_LENDO);
  soltar(fioPlugPreparar, NULL);
}
int nuviosync_plugins_estado(void) { return atomic_load(&plugEstado); }
const char *nuviosync_plugins_resumo(void) { return plugResumo; }
// Aplica no fio da tela: so mexe na lista LOCAL (plugins.c), que o sync sobe
// para a conta PROPRIA. Nada vai ao Nuvio.
void nuviosync_plugins_aplicar(void) {
  int i, entraram = 0, dex = 0;
  if (atomic_load(&plugEstado) != NVA_PRONTO) return;
  for (i = 0; i < nPlug; i++) {
    const char *t = plugLista[i].tipo;
    if (plugins_adicionar_repo_completo(plugLista[i].url, plugLista[i].nome, t, plugLista[i].ligado) == 1) {
      entraram++;
      if (t[0] && strcasecmp(t, "NUVIO_JS") && strcasecmp(t, "JS")) dex++;
    }
  }
  if (dex)
    snprintf(plugResumo, sizeof plugResumo, "Pronto: %d somado(s). %d é(são) do Android oficial e não roda(m) aqui.", entraram, dex);
  else
    snprintf(plugResumo, sizeof plugResumo, "Pronto: %d repositório(s) de plugins somado(s).", entraram);
  if (!plugins_ligado()) {
    size_t w = strlen(plugResumo);
    snprintf(plugResumo + w, sizeof plugResumo - w, "%s", " Ligue os plugins em Fontes e addons.");
  }
  printf("[nuviosync] plugins somados: %d (%d sem motor aqui)\n", entraram, dex);
  atomic_store(&plugEstado, NVA_FEITO);
}

// --- manter igual ao Nuvio -----------------------------------------------------
// Ligado, confere ao abrir o app e a cada 15 min. So LE o Nuvio; muda a conta
// PROPRIA (add-ons, na ordem do Nuvio) e a lista de plugins desta TV, que o
// sync sobe para a conta propria. Lista vazia do Nuvio nunca e aplicada, e
// antes de mexer nos add-ons guarda a copia (Restaurar).

static atomic_llong seguirProxima;
static char segResumo[220];

int nuviosync_seguir(void) {
  int v;
  if (!nuviosync_ativo()) return 0;
  pthread_mutex_lock(&tr); v = seguir; pthread_mutex_unlock(&tr);
  return v;
}
int nuviosync_seguir_ocupado(void) { return atomic_load(&seguindo); }
const char *nuviosync_seguir_resumo(void) { return segResumo; }
void nuviosync_seguir_alternar(void) {
  if (!nuviosync_ativo()) return;
  pthread_mutex_lock(&tr);
  seguir = !seguir;
  gravarLocked();
  pthread_mutex_unlock(&tr);
  segResumo[0] = 0;
  atomic_store(&seguirProxima, 0);
}

static int lerPlugsNuvio(NvPlug *v, int max) {
  char cam[240], *r;
  int st = 0, n = 0, perfil = nuviosync_perfil_indice();
  const char *e;
  pthread_mutex_lock(&tr);
  if (pPlugPrim) perfil = 1;
  pthread_mutex_unlock(&tr);
  snprintf(cam, sizeof cam, "/rest/v1/plugins?select=url,name,enabled,repo_type,sort_order&profile_id=eq.%d&order=sort_order.asc", perfil);
  r = nvLer(1, cam, NULL, &st);
  if (!r || st < 200 || st >= 300) { free(r); return -1; }
  for (e = js_raiz_array(r); e && n < max; ) {
    const char *f = js_fim(e);
    memset(&v[n], 0, sizeof v[n]);
    js_texto(e, f, "url", v[n].url, sizeof v[n].url);
    js_texto(e, f, "name", v[n].nome, sizeof v[n].nome);
    js_texto(e, f, "repo_type", v[n].tipo, sizeof v[n].tipo);
    v[n].ligado = jsBool(e, f, "enabled", 1);
    if (v[n].url[0]) n++;
    e = js_prox(f);
  }
  free(r);
  return n;
}

static void *fioSeguir(void *u) {
  static NvPlug pl[PLUG_REPOS_MAX];
  Addon *nv = (Addon *)calloc(NV_ADD_MAX, sizeof *nv), *meu = (Addon *)calloc(NV_ADD_MAX, sizeof *meu);
  char cam[200], hora[8], *r1 = NULL, *r2 = NULL;
  int st1 = 0, st2 = 0, nvPerf, nN = 0, nM = 0, nT, i, k, nP;
  int mais = 0, menos = 0, ordem = 0, pMais = 0, pMenos = 0, falhas = 0, erroLer = 0;
  time_t t = time(NULL);
  struct tm m;
  (void)u;
  localtime_r(&t, &m);
  snprintf(hora, sizeof hora, "%02d:%02d", m.tm_hour, m.tm_min);
  if (!nv || !meu) { erroLer = 1; goto fim; }
  // add-ons
  nvPerf = nuviosync_perfil_indice();
  pthread_mutex_lock(&tr);
  if (pPrimario) nvPerf = 1;
  pthread_mutex_unlock(&tr);
  snprintf(cam, sizeof cam, "/rest/v1/addons?select=url,name,enabled,sort_order&profile_id=eq.%d&order=sort_order", nvPerf);
  r1 = nvLer(1, cam, NULL, &st1);
  if (r1 && st1 >= 200 && st1 < 300) {
    int perfConta = perfis_ativo_addons();
    r2 = lerMinha(perfConta, &st2);
    if (r2 && st2 >= 200 && st2 < 300) {
      nT = lerAddons(r1, nv, NV_ADD_MAX);
      for (i = 0; i < nT; i++) if (nv[i].ligado) nv[nN++] = nv[i];   // so os ligados, na ordem
      nM = lerAddons(r2, meu, NV_ADD_MAX);
      for (k = 0; k < nN && k < nM; k++) {
        char a[NV_URL_MAX], b[NV_URL_MAX];
        chaveUrl(nv[k].url, a, sizeof a); chaveUrl(meu[k].url, b, sizeof b);
        if (strcmp(a, b)) break;
      }
      if (nN > 0 && !(k == nN && k == nM)) {
        int e = atomic_load(&addEstado);
        if (e == NVA_LENDO || e == NVA_APLICANDO) erroLer = 1;          // a pessoa esta mexendo agora
        else if (!gravarCopiaDe(meu, nM)) erroLer = 1;
        else {
          perfilDaConta = perfConta;
          if (k < nM) {          // ordem ou remocao: a lista toda volta na ordem do Nuvio
            for (i = 0; i < nM; i++) {
              if (!contaRemover(&meu[i])) falhas++;
              else if (!temNa(nv, nN, meu[i].url)) menos++;
            }
            k = 0;
          }
          for (i = k; i < nN; i++) {
            if (!contaAdicionar(&nv[i])) falhas++;
            else if (!temNa(meu, nM, nv[i].url)) mais++;
          }
          if (!mais && !menos) ordem = 1;
          sync_manual_addons();
        }
      }
    } else erroLer = 1;
  } else erroLer = 1;
  // plugins
  nP = lerPlugsNuvio(pl, PLUG_REPOS_MAX);
  if (nP < 0) erroLer = 1;
  else if (nP > 0) {
    for (i = 0; i < nP; i++)
      if (!temPlugLocal(&pl[i]) && plugins_adicionar_repo_completo(pl[i].url, pl[i].nome, pl[i].tipo, pl[i].ligado) == 1) pMais++;
    for (i = plugins_n_repos() - 1; i >= 0; i--) {
      PlugRepo r;
      char a[700], b[700];
      int j, tem = 0;
      if (!plugins_repo(i, &r)) continue;
      chaveUrl(r.url, a, sizeof a);
      for (j = 0; j < nP && !tem; j++) { chaveUrl(pl[j].url, b, sizeof b); tem = !strcmp(a, b); }
      if (!tem && plugins_remover_repo(i)) pMenos++;
    }
  }
fim:
  if (mais || menos || ordem || pMais || pMenos) {
    size_t w = (size_t)snprintf(segResumo, sizeof segResumo, "atualizado às %s:", hora);
    if (mais || menos) w += (size_t)snprintf(segResumo + w, sizeof segResumo - w, " add-ons +%d −%d", mais, menos);
    else if (ordem) w += (size_t)snprintf(segResumo + w, sizeof segResumo - w, " ordem dos add-ons");
    if ((pMais || pMenos) && w < sizeof segResumo)
      w += (size_t)snprintf(segResumo + w, sizeof segResumo - w, "%s plugins +%d −%d", (mais || menos || ordem) ? "," : "", pMais, pMenos);
    if (falhas && w < sizeof segResumo) snprintf(segResumo + w, sizeof segResumo - w, " (%d falha(s))", falhas);
  } else if (erroLer)
    snprintf(segResumo, sizeof segResumo, "não deu para conferir às %s; tento de novo", hora);
  else
    snprintf(segResumo, sizeof segResumo, "igual ao Nuvio (conferido às %s)", hora);
  printf("[nuviosync] seguir: add-ons +%d -%d%s, plugins +%d -%d, falhas %d%s\n", mais, menos,
         ordem ? " (ordem)" : "", pMais, pMenos, falhas, erroLer ? ", leitura falhou" : "");
  free(r1); free(r2); free(nv); free(meu);
  atomic_store(&seguirProxima, (long long)time(NULL) + 15 * 60);
  atomic_store(&seguindo, 0);
  return NULL;
}

void nuviosync_passo(unsigned agoraMs) {
  static long long inicio, olhou;
  long long agora = (long long)time(NULL);
  (void)agoraMs;
  if (!inicio) inicio = agora;
  if (agora - inicio < 20 || agora - olhou < 5 || atomic_load(&seguindo)) return;
  olhou = agora;
  if (agora < atomic_load(&seguirProxima)) return;
  if (!nuviosync_seguir()) return;
  if (!sessao_logada()) { atomic_store(&seguirProxima, agora + 60); return; }
  atomic_store(&seguindo, 1);
  soltar(fioSeguir, NULL);
}
