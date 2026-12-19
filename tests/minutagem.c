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

static void teste_ajuste_e_nao_possui(void) {
  minutagem_episodio("tt0903747", 1396, 1, 6, 1, 6, "Breaking Bad");
  minutagem_marcar(MT_AB_INI, 65);
  minutagem_ajustar(MT_AB_INI, -1);
  minutagem_ajustar(MT_AB_INI, -1);
  assert(minutagem_valor(MT_AB_INI) == 63.0);
  minutagem_ajustar(MT_AB_INI, -100);              // nao passa do zero
  assert(minutagem_valor(MT_AB_INI) == 0.0);
  minutagem_ajustar(MT_AB_FIM, 1);                 // nao marcado: nada
  assert(minutagem_valor(MT_AB_FIM) < 0.0);
  // Fim antes do inicio: nao envia.
  minutagem_marcar(MT_AB_INI, 100);
  minutagem_marcar(MT_AB_FIM, 90);
  assert(minutagem_invertido(MT_ABERTURA));
  assert(minutagem_definir_url("https://x/exec"));
  assert(minutagem_enviar(0) == -3);
  // "Nao possui" apaga os tempos do trecho e conta para enviar.
  minutagem_definir_nao_possui(MT_ABERTURA, 1);
  assert(minutagem_nao_possui(MT_ABERTURA));
  assert(minutagem_valor(MT_AB_INI) < 0.0 && minutagem_valor(MT_AB_FIM) < 0.0);
  assert(minutagem_qtd() == 1);
  assert(minutagem_enviar(0) == 1);
  { char u[2000];
    assert(minutagem_montar_url(u, sizeof u, "https://x/exec", 0));
    assert(strstr(u, "&an=1") && !strstr(u, "&rn=") && !strstr(u, "&ai=")); }
  // Marcar um tempo do trecho desliga o "nao possui".
  minutagem_marcar(MT_AB_INI, 30);
  assert(!minutagem_nao_possui(MT_ABERTURA));
  assert(minutagem_definir_url(""));
}

static const char *PLANILHA =
  "{\"success\":true,\"series\":[{\"tmdbId\":\"1396\",\"title\":\"Breaking \\\"Bad\\\" {x}\","
  "\"releaseYear\":2008,\"imdbId\":\"tt0903747\",\"status\":\"\"},"
  "{\"tmdbId\":\"999\",\"title\":\"Sem fixa\",\"imdbId\":\"tt1\"}],"
  "\"fixedTimings\":[{\"tmdbId\":\"1396\",\"opening\":\"01:30\",\"recap\":\"\",\"ending\":\"00:45:00\"},"
  "{\"tmdbId\":\"999\",\"opening\":\"\",\"recap\":\"N\xc3\xa3o possui\",\"ending\":\"\"}],"
  "\"episodes\":[],\"warnings\":[]}";

static void teste_fixa(void) {
  assert(minutagem_texto_seg("01:30") == 90.0);
  assert(minutagem_texto_seg("1:05") == 65.0);
  assert(minutagem_texto_seg("'00:45:00") == 45.0);   // MM:SS:00 da planilha
  assert(minutagem_texto_seg("1:02:03") == 3723.0);
  assert(minutagem_texto_seg("") < 0.0);
  assert(minutagem_texto_seg("N\xc3\xa3o possui") < 0.0);
  assert(minutagem_texto_seg("1:75") < 0.0);

  // Marcou antes de a planilha chegar: completa quando chega.
  minutagem_episodio("tt0903747", 1396, 2, 1, 2, 1, "Breaking Bad");
  minutagem_marcar(MT_AB_INI, 50);
  assert(minutagem_valor(MT_AB_FIM) < 0.0);
  assert(minutagem_fixas_ler(PLANILHA) == 1);   // a 999 nao tem fixa
  minutagem_episodio("tt0903747", 1396, 2, 1, 2, 1, NULL);
  assert(minutagem_valor(MT_AB_FIM) == 140.0 && minutagem_calculado(MT_AB_FIM));
  assert(minutagem_fixa(MT_ABERTURA) == 90.0);
  assert(minutagem_fixa(MT_RECAP) < 0.0);
  assert(minutagem_fixa(MT_ENCERRAMENTO) == 45.0);

  // Outro episodio: marcar o inicio ja da o fim; o ajuste do inicio leva junto.
  minutagem_episodio("tt0903747", 1396, 2, 2, 2, 2, "Breaking Bad");
  minutagem_marcar(MT_AB_INI, 61);
  assert(minutagem_valor(MT_AB_FIM) == 151.0 && minutagem_calculado(MT_AB_FIM));
  minutagem_ajustar(MT_AB_INI, -2);
  assert(minutagem_valor(MT_AB_FIM) == 149.0);
  // Marcar o fim de verdade: ele manda, e o inicio fica.
  minutagem_marcar(MT_AB_FIM, 155);
  assert(!minutagem_calculado(MT_AB_FIM));
  minutagem_ajustar(MT_AB_INI, 1);
  assert(minutagem_valor(MT_AB_INI) == 60.0 && minutagem_valor(MT_AB_FIM) == 155.0);
  // Marcar so o fim do encerramento calcula o inicio.
  minutagem_marcar(MT_EN_FIM, 2800);
  assert(minutagem_valor(MT_EN_INI) == 2755.0 && minutagem_calculado(MT_EN_INI));
  // Apagar o tempo marcado leva o calculado junto.
  minutagem_apagar(MT_EN_FIM);
  assert(minutagem_valor(MT_EN_INI) < 0.0);
  // Recap sem fixa: so o que foi marcado.
  minutagem_marcar(MT_RE_INI, 10);
  assert(minutagem_valor(MT_RE_FIM) < 0.0);
  // Achada tambem so pelo imdb (o TMDB ainda nao chegou).
  minutagem_episodio("tt0903747", 0, 0, 0, 3, 1, "Breaking Bad");
  assert(minutagem_fixa(MT_ABERTURA) == 90.0);
  // Planilha que nao respondeu certo nao entra.
  assert(minutagem_fixas_ler("{\"success\":false}") == -1);
}

static void teste_anterior(void) {
  int t = 0, e = 0;
  minutagem_episodio("tt7", 0, 0, 0, 1, 1, "X");
  minutagem_marcar(MT_AB_INI, 20);
  minutagem_definir_nao_possui(MT_RECAP, 1);
  assert(!minutagem_tem_anterior(NULL, NULL));
  minutagem_episodio("tt7", 0, 0, 0, 1, 2, "X");
  assert(minutagem_qtd() == 0);
  assert(minutagem_tem_anterior(&t, &e) && t == 1 && e == 1);
  minutagem_copiar_anterior();
  assert(minutagem_valor(MT_AB_INI) == 20.0 && minutagem_nao_possui(MT_RECAP));
  // Outra serie nao oferece.
  minutagem_episodio("tt8", 0, 0, 0, 1, 1, "Y");
  assert(!minutagem_tem_anterior(NULL, NULL));
}

static void teste_url(void) {
  char u[2000];
  minutagem_episodio("tt0903747", 1396, 1, 5, 1, 5, "Breaking Bad: A Química");
  minutagem_marcar(MT_AB_INI, 61);
  minutagem_apagar(MT_AB_FIM);   // tira o calculado pela fixa
  minutagem_marcar(MT_EN_INI, 2810);
  minutagem_apagar(MT_EN_FIM);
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
  teste_ajuste_e_nao_possui();
  teste_fixa();
  teste_anterior();
  teste_url();
  teste_link();
  puts("minutagem: ok");
  return 0;
}
