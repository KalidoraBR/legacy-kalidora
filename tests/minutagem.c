// MARCAR MINUTAGEM NO PLAYER (KALIDORA, 19/12): o que a TV guarda e o que ela
// manda ao Banco de Minutagens.
//   bash tests/minutagem.sh
#include "minutagem.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void teste_marcas(void) {
  minutagem_episodio("tt0903747", 0, 0, 0, 1, 3, "Breaking Bad");
  assert(minutagem_qtd() == 0);
  assert(minutagem_valor(MT_AB_INI) < 0.0);
  minutagem_marcar(MT_AB_INI, 83.4);    // arredonda para o segundo
  minutagem_marcar(MT_AB_FIM, 172.6);
  assert(minutagem_valor(MT_AB_INI) == 83.0);
  assert(minutagem_valor(MT_AB_FIM) == 173.0);
  assert(minutagem_qtd() == 2);
  // O mesmo episodio (o player chama a cada quadro) nao apaga nada, e o TMDB
  // que chega depois so completa.
  minutagem_episodio("tt0903747", 1396, 1, 3, 1, 3, NULL);
  assert(minutagem_qtd() == 2);
  minutagem_apagar(MT_AB_FIM);
  assert(minutagem_qtd() == 1 && minutagem_valor(MT_AB_FIM) < 0.0);
  // Outro episodio comeca vazio.
  minutagem_episodio("tt0903747", 0, 0, 0, 1, 4, "Breaking Bad");
  assert(minutagem_qtd() == 0);
  minutagem_marcar(MT_EN_INI, 2700);
  minutagem_limpar();
  assert(minutagem_qtd() == 0);
}

static void teste_url(void) {
  char u[2000];
  minutagem_episodio("tt0903747", 1396, 1, 5, 1, 5, "Breaking Bad: A Química");
  minutagem_marcar(MT_AB_INI, 61);
  minutagem_marcar(MT_EN_INI, 2810);
  assert(minutagem_montar_url(u, sizeof u, "https://script.google.com/macros/s/ABC/exec", 2880.4));
  assert(strstr(u, "https://script.google.com/macros/s/ABC/exec?action=receber_do_player"));
  assert(strstr(u, "&serie=Breaking%20Bad%3A%20A%20Qu%C3%ADmica"));
  assert(strstr(u, "&t=1&e=5"));
  assert(strstr(u, "&tmdb=1396&tt=1&te=5"));
  assert(strstr(u, "&ai=61"));
  assert(strstr(u, "&ei=2810"));
  assert(!strstr(u, "&af="));          // o que nao foi marcado nao vai
  assert(strstr(u, "&dur=2880"));
  // Link que ja tem "?" ganha "&".
  assert(minutagem_montar_url(u, sizeof u, "https://x/exec?k=1", 0));
  assert(strstr(u, "exec?k=1&action="));
  // Nao cabe: recusa em vez de cortar.
  assert(!minutagem_montar_url(u, 40, "https://script.google.com/macros/s/ABC/exec", 0));
}

static void teste_link(void) {
  assert(minutagem_url()[0] == 0);
  assert(minutagem_enviar(0) == -1);              // sem link
  assert(!minutagem_definir_url("script.google.com/x"));   // sem https://
  assert(minutagem_definir_url("  https://script.google.com/macros/s/ABC/exec \n"));
  assert(!strcmp(minutagem_url(), "https://script.google.com/macros/s/ABC/exec"));
  minutagem_limpar();
  assert(minutagem_enviar(0) == -2);              // nada marcado
  minutagem_marcar(MT_RE_INI, 0);
  assert(minutagem_enviar(0) == 1);
  assert(minutagem_definir_url(""));              // vazio apaga
  assert(minutagem_url()[0] == 0);
}

int main(void) {
  teste_marcas();
  teste_url();
  teste_link();
  puts("minutagem: ok");
  return 0;
}
