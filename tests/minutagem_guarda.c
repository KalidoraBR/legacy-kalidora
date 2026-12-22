// As marcas guardadas e a fila de envio (KALIDORA, 22/12): o modulo de verdade
// (com fio e arquivo), sobre uma rede e um disco de mentira.
#include "minutagem.h"
#include "dados.h"
#include "rede.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

static struct { char nome[64]; char *txt; } disco[8];
static pthread_mutex_t t = PTHREAD_MUTEX_INITIALIZER;
static int redeOk = 1, nEnvios, nPlanilha, fixaS = 73;
static char ultima[2048];

int dados_gravar(const char *n, const char *c) {
  pthread_mutex_lock(&t);
  for (int i = 0; i < 8; i++) if (!disco[i].nome[0] || !strcmp(disco[i].nome, n)) {
    snprintf(disco[i].nome, 64, "%s", n); free(disco[i].txt); disco[i].txt = strdup(c); break; }
  pthread_mutex_unlock(&t);
  return 1;
}
char *dados_ler(const char *n) {
  char *r = NULL;
  pthread_mutex_lock(&t);
  for (int i = 0; i < 8; i++) if (disco[i].txt && !strcmp(disco[i].nome, n)) r = strdup(disco[i].txt);
  pthread_mutex_unlock(&t);
  return r;
}
int dados_apagar(const char *n) { (void)n; return 1; }
char *rede_baixar_st(const char *u, int s, const char *const *cab, int *st) {
  char *r = NULL;
  (void)s; (void)cab;
  pthread_mutex_lock(&t);
  *st = redeOk ? 200 : 0;
  if (strstr(u, "import_to_app")) {
    char b[300];
    nPlanilha++;
    snprintf(b, sizeof b, "{\"success\":true,\"series\":[{\"tmdbId\":\"239741\",\"imdbId\":\"tt0188340\"}],"
             "\"fixedTimings\":[{\"tmdbId\":\"239741\",\"opening\":\"%02d:%02d\",\"recap\":\"\",\"ending\":\"01:01\"}]}", fixaS / 60, fixaS % 60);
    if (redeOk) r = strdup(b);
  } else {
    nEnvios++; snprintf(ultima, sizeof ultima, "%s", u);
    if (redeOk) r = strdup("{\"success\":true}");
  }
  pthread_mutex_unlock(&t);
  return r;
}
static void ep(int e) { minutagem_episodio("tt0188340", 0, 0, 0, 1, e, "Kamen Rider Kuuga"); }
static unsigned rel = 1000;
static void anda(unsigned ms) {   // o relogio anda e o fio tem tempo de responder
  rel += ms; minutagem_passo(rel);
  usleep(60000); rel += 16; minutagem_passo(rel);
}
static void buscou(void) { for (int i = 0, n; i < 100 && minutagem_fixas_estado(&n) == 1; i++) usleep(10000); }

int main(int argc, char **argv) {
  // Segunda vida do processo: so le o que a primeira deixou.
  if (argc > 1) {
    char b[4096]; size_t k = fread(b, 1, sizeof b - 1, stdin); b[k] = 0;
    dados_gravar("minutagem-guardadas.txt", b);
    dados_gravar("minutagem.txt", "https://exemplo/exec");
    ep(3);
    assert(minutagem_valor(MT_AB_INI) == 45 && minutagem_estado() == MT_EST_FILA);
    anda(100); assert(nEnvios == 0);        // espera o app terminar de abrir
    anda(20000); assert(nEnvios == 1);      // e sai sozinha
    assert(strstr(ultima, "&t=1&e=3") && strstr(ultima, "&ai=45") && strstr(ultima, "&dur=1450"));
    assert(strstr(ultima, "Kamen%20Rider%20Kuuga"));
    assert(minutagem_estado() == MT_EST_ENVIADA && minutagem_resultado() == MT_RES_FILA_OK);
    puts("minutagem_guarda 2: ok");
    return 0;
  }
  minutagem_definir_url("https://exemplo/exec");
  anda(16);   // o primeiro quadro do app
  ep(1); assert(minutagem_estado() == MT_EST_VAZIA);
  minutagem_fixas_buscar(); buscou();
  assert(minutagem_fixa(MT_ABERTURA) == 73);

  // Marcou, trocou de episodio sem enviar e voltou: os tempos estao la.
  minutagem_marcar(MT_AB_INI, 51);
  ep(2); assert(minutagem_qtd() == 0);
  ep(1); assert(minutagem_valor(MT_AB_INI) == 51 && minutagem_valor(MT_AB_FIM) == 124);
  assert(minutagem_calculado(MT_AB_FIM) && minutagem_estado() == MT_EST_NOVA);
  // Troca de fonte: a mesma identidade de novo nao mexe em nada.
  ep(1); assert(minutagem_valor(MT_AB_INI) == 51);

  // Enviou sem internet: falha avisada, fica na fila e volta sozinha.
  redeOk = 0;
  assert(minutagem_enviar(1450) == 1);
  anda(16); assert(nEnvios == 1 && minutagem_resultado() == MT_RES_FALHOU);
  assert(minutagem_estado() == MT_EST_FILA && minutagem_na_fila() == 1);
  anda(30000); assert(nEnvios == 1);        // antes de 1 min nao insiste
  redeOk = 1;
  ep(2);                                    // ja noutro episodio
  anda(31000); assert(nEnvios == 2 && minutagem_resultado() == MT_RES_FILA_OK);
  ep(1); assert(minutagem_enviado() && minutagem_valor(MT_AB_INI) == 51 && !minutagem_na_fila());

  // Mexer depois de enviado volta a "nao enviado"; o complemento leva tudo.
  minutagem_marcar(MT_EN_INI, 1326);
  assert(minutagem_estado() == MT_EST_NOVA);
  assert(minutagem_enviar(1450) == 1); anda(16);
  assert(strstr(ultima, "&ai=51") && strstr(ultima, "&ei=1326") && minutagem_resultado() == MT_RES_OK);

  // Limpar apaga tambem o guardado.
  minutagem_limpar(); anda(700); ep(2); ep(1); assert(minutagem_qtd() == 0);

  // O botao dos Ajustes traz a fixa nova; sem ele, nada e buscado de novo.
  fixaS = 80; { int n = nPlanilha;
    minutagem_fixas_buscar(); buscou(); assert(nPlanilha == n && minutagem_fixa(MT_ABERTURA) == 73);
    assert(minutagem_fixas_atualizar()); buscou(); assert(nPlanilha == n + 1 && minutagem_fixa(MT_ABERTURA) == 80);
    // Falhou: a de antes continua, e nao martela a rede a cada quadro.
    redeOk = 0; minutagem_fixas_atualizar(); buscou();
    assert(minutagem_fixas_estado(NULL) == 3 && minutagem_fixa(MT_ABERTURA) == 80);
    for (int i = 0; i < 50; i++) minutagem_fixas_buscar();
    assert(nPlanilha == n + 2); }

  // Fechou o app com um na fila: o arquivo vai para a "segunda vida".
  ep(3); minutagem_marcar(MT_AB_INI, 45); assert(minutagem_enviar(1450) == 1); anda(16);
  { char *g = dados_ler("minutagem-guardadas.txt"); FILE *f = fopen(getenv("GUARDA"), "w"); fputs(g, f); fclose(f); free(g); }
  puts("minutagem_guarda 1: ok");
  return 0;
}
