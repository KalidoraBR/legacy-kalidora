// KALIDORA (06/12/2026): diario de travadas (ver travalog.h).
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "travalog.h"
#include "dados.h"
#ifndef NV_VERSAO
#define NV_VERSAO "dev"
#endif

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>

#ifdef NV_ANDROID
#include <SDL2/SDL_system.h>
#endif

#if defined(NV_ANDROID) && defined(__arm__)
#define TL_AMOSTRAS 1
#include <pthread.h>
#include <signal.h>
#include <ucontext.h>
#include <unistd.h>
#include <link.h>
#include <dlfcn.h>
#include <stdint.h>
#endif

static char caminho[512];
static int pronto;          // 0 = nao tentou, 1 = ok, -1 = sem pasta
static int nRel, nJanks, nTrav;
static double somaFps, piorMin;
static char telaPior[48];

static int abrirPasta(void) {
  const char *base = NULL;
  char pasta[480];
  if (pronto) return pronto > 0;
#ifdef NV_ANDROID
  base = SDL_AndroidGetExternalStoragePath();   // .../Android/data/<pacote>/files
#endif
  if (!base || !base[0]) base = dados_dir();
  if (!base || !base[0]) { pronto = -1; return 0; }
  snprintf(pasta, sizeof pasta, "%s/logs", base);
  mkdir(pasta, 0775);
  snprintf(caminho, sizeof caminho, "%s/travadas.txt", pasta);
  pronto = 1;
  printf("[travalog] arquivo: %s\n", caminho);
  return 1;
}

static void escrever(const char *linha) {
  FILE *f;
  struct stat st;
  char quando[32];
  time_t t = time(NULL);
  struct tm tmv;
  int novo;
  if (!abrirPasta()) return;
  if (stat(caminho, &st) == 0 && st.st_size > TRAVALOG_MAX_BYTES) {
    char velho[540];
    snprintf(velho, sizeof velho, "%.*s-antigo.txt", (int)(strlen(caminho) - 4), caminho);
    remove(velho);
    rename(caminho, velho);
  }
  novo = stat(caminho, &st) != 0 || st.st_size == 0;
  f = fopen(caminho, "a");
  if (!f) return;
  localtime_r(&t, &tmv);
  strftime(quando, sizeof quando, "%Y-%m-%d %H:%M:%S", &tmv);
  if (novo)
    fprintf(f, "# Legacy Kalidora - travadas acima de %.0f ms e resumo por minuto\n", TRAVALOG_LIMITE_MS);
  fprintf(f, "%s v%s %s\n", quando, NV_VERSAO, linha);
  fclose(f);
}

void travalog_travada(double pior, const char *detalhe) {
  char l[700];
  if (pior < TRAVALOG_LIMITE_MS) return;
  nTrav++;
  snprintf(l, sizeof l, "TRAVOU %.0fms | %s", pior, detalhe ? detalhe : "");
  escrever(l);
}

void travalog_relatorio(double fps, double pior, int janks, const char *tela, double rssMb) {
  char l[256];
  static int abriu;
  if (!abriu) { abriu = 1; escrever("--- app aberto ---"); }
  nRel++; somaFps += fps; nJanks += janks;
  if (pior > piorMin) { piorMin = pior; snprintf(telaPior, sizeof telaPior, "%s", tela ? tela : "?"); }
  if (nRel < 20) return;                       // 20 relatorios de 3 s = 1 minuto
  snprintf(l, sizeof l, "minuto: fps=%.1f pior=%.0fms (tela=%s) janks=%d travadas=%d mem=%.0fMB",
           somaFps / nRel, piorMin, telaPior, nJanks, nTrav, rssMb);
  escrever(l);
  nRel = 0; somaFps = 0; nJanks = 0; nTrav = 0; piorMin = 0; telaPior[0] = 0;
}

#ifdef TL_AMOSTRAS
// ---- amostras do fio de desenho (so Android armv7) ----
#define TL_AM_MAX 6          // amostras por travada (uma a cada TL_PASSO_MS)
#define TL_AM_PILHA 10       // enderecos de retorno colhidos da pilha
#define TL_PASSO_MS 120
#define TL_SINAL (SIGRTMAX - 3)

typedef struct {
  uintptr_t pc, lr;
  uintptr_t pilha[TL_AM_PILHA];
  int nPilha;
} TlAmostra;

static pthread_t fioDesenho;
static volatile int vigiaVivo;
static volatile uint32_t ultQuadroMs;      // SDL-free: CLOCK_MONOTONIC em ms
static volatile uint32_t seqQuadro;
static TlAmostra amostras[TL_AM_MAX];
static volatile int nAm;                   // escrito pelo tratador
static volatile uint32_t seqAmostrado;     // quadro a que as amostras pertencem
static uintptr_t libIni, libFim, libBase;  // faixa executavel do libmain.so

static uint32_t agoraMs(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (uint32_t)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
}

static int achaLib(struct dl_phdr_info *info, size_t tam, void *arg) {
  uintptr_t alvo = (uintptr_t)arg;
  int i;
  (void)tam;
  for (i = 0; i < info->dlpi_phnum; i++) {
    const ElfW(Phdr) *ph = &info->dlpi_phdr[i];
    uintptr_t ini, fim;
    if (ph->p_type != PT_LOAD || !(ph->p_flags & PF_X)) continue;
    ini = info->dlpi_addr + ph->p_vaddr;
    fim = ini + ph->p_memsz;
    if (alvo >= ini && alvo < fim) { libIni = ini; libFim = fim; libBase = info->dlpi_addr; return 1; }
  }
  return 0;
}

static void tratador(int sig, siginfo_t *si, void *uc_) {
  ucontext_t *uc = (ucontext_t *)uc_;
  int k = nAm, j, n = 0;
  uintptr_t *sp;
  (void)sig; (void)si;
  if (k >= TL_AM_MAX) return;
  amostras[k].pc = uc->uc_mcontext.arm_pc;
  amostras[k].lr = uc->uc_mcontext.arm_lr;
  sp = (uintptr_t *)uc->uc_mcontext.arm_sp;
  // Enderecos de retorno candidatos: palavras da pilha que caem no codigo do
  // libmain.so. Ha falsos positivos (ponteiros de funcao), mas a cadeia de
  // chamadas aparece em ordem.
  for (j = 0; j < 768 && n < TL_AM_PILHA; j++) {
    uintptr_t v = sp[j];
    if (v >= libIni && v < libFim) amostras[k].pilha[n++] = v;
  }
  amostras[k].nPilha = n;
  nAm = k + 1;
}

static void *vigia(void *arg) {
  uint32_t ultSeq = 0, ultCutucada = 0;
  (void)arg;
  for (;;) {
    uint32_t agora, seq;
    usleep(40000);
    agora = agoraMs();
    seq = seqQuadro;
    if (seq != ultSeq) { ultSeq = seq; ultCutucada = 0; continue; }
    if (agora - ultQuadroMs < TRAVALOG_VIGIA_MS) continue;
    if (ultCutucada && agora - ultCutucada < TL_PASSO_MS) continue;
    if (seqAmostrado != seq) { nAm = 0; seqAmostrado = seq; }
    if (nAm >= TL_AM_MAX) continue;
    ultCutucada = agora;
    pthread_kill(fioDesenho, TL_SINAL);
  }
  return NULL;
}

static void ligarVigia(void) {
  struct sigaction sa;
  pthread_t t;
  pthread_attr_t at;
  fioDesenho = pthread_self();
  dl_iterate_phdr(achaLib, (void *)(uintptr_t)&ligarVigia);
  if (!libIni) { printf("[travalog] sem faixa do libmain: amostras desligadas\n"); return; }
  memset(&sa, 0, sizeof sa);
  sa.sa_sigaction = tratador;
  sa.sa_flags = SA_SIGINFO | SA_RESTART;
  sigemptyset(&sa.sa_mask);
  if (sigaction(TL_SINAL, &sa, NULL) != 0) return;
  pthread_attr_init(&at);
  pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
  pthread_attr_setstacksize(&at, 64 * 1024);
  if (pthread_create(&t, &at, vigia, NULL) == 0) vigiaVivo = 1;
  pthread_attr_destroy(&at);
  printf("[travalog] vigia ligado (libmain base=%p)\n", (void *)libBase);
}

// Um endereco como texto: "+0x1234" dentro do libmain, ou "libX.so+0x..".
static void endTexto(char *dst, size_t tam, uintptr_t a) {
  Dl_info di;
  if (a >= libIni && a < libFim) { snprintf(dst, tam, "+%lx", (unsigned long)(a - libBase)); return; }
  if (dladdr((void *)a, &di) && di.dli_fname) {
    const char *b = strrchr(di.dli_fname, '/');
    snprintf(dst, tam, "%s%s%s+%lx", b ? b + 1 : di.dli_fname,
             di.dli_sname ? ":" : "", di.dli_sname ? di.dli_sname : "",
             (unsigned long)(a - (uintptr_t)(di.dli_sname ? di.dli_saddr : di.dli_fbase)));
    return;
  }
  snprintf(dst, tam, "?%lx", (unsigned long)a);
}

static void gravarAmostras(uint32_t ms, const char *tela) {
  char l[1800], e[96];
  int k, j, n = nAm;
  size_t p;
  if (n <= 0) return;
  for (k = 0; k < n; k++) {
    p = (size_t)snprintf(l, sizeof l, "onde %ums tela=%s amostra %d/%d: pc=", ms, tela ? tela : "?", k + 1, n);
    endTexto(e, sizeof e, amostras[k].pc);
    p += (size_t)snprintf(l + p, sizeof l - p, "%s lr=", e);
    endTexto(e, sizeof e, amostras[k].lr);
    p += (size_t)snprintf(l + p, sizeof l - p, "%s pilha=", e);
    for (j = 0; j < amostras[k].nPilha && p < sizeof l - 24; j++)
      p += (size_t)snprintf(l + p, sizeof l - p, "%s+%lx", j ? "," : "",
                            (unsigned long)(amostras[k].pilha[j] - libBase));
    escrever(l);
  }
  nAm = 0;
}
#endif

void travalog_quadro(const char *tela) {
#ifdef TL_AMOSTRAS
  static int ligou;
  static const char *telaAnt;
  uint32_t agora = agoraMs();
  uint32_t dur = ultQuadroMs ? agora - ultQuadroMs : 0;
  if (!ligou) { ligou = 1; ligarVigia(); }
  if (vigiaVivo && nAm > 0 && seqAmostrado == seqQuadro) gravarAmostras(dur, telaAnt);
  telaAnt = tela;
  ultQuadroMs = agoraMs();
  seqQuadro++;
#else
  (void)tela;
#endif
}
