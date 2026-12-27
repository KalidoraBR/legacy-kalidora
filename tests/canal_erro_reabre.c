#define SDL_MAIN_HANDLED
#include "../src/app.c"
#include <assert.h>
#include "vigia.inc"
static Uint32 agora = 100000; static int falha, erroCartao, fontes = 1, abriu, limitada;
static double pos; static char ultima[64]; static const char *canal = "xtream:1"; static const char *txt = "";
static Stream lista[3];
Uint32 SDL_GetTicks(void) { return agora; }
int player_aberto(void) { return 1; }
int player_mini_ativo(void) { return 0; }
int player_quer_sair(void) { return 0; }
int player_fonte_falhou(void) { return erroCartao; }
int player_carregando(void) { return 0; }
int player_pausa_pessoa(void) { return 0; }
const char *player_id_canal(void) { return canal; }
void player_erro_fonte(void) { erroCartao = 1; }
void player_erro_fonte_motivo(const char *a, const char *b) { (void)a; (void)b; erroCartao = 1; }
void player_fechar_mini(void) {}
void player_toast_ex(const char *t, unsigned ms, const char *i, int a) { (void)t; (void)ms; (void)i; (void)a; }
void player_definir_fonte(const char *u) { snprintf(ultima, sizeof ultima, "%s", u); abriu++; falha = 0; erroCartao = 0; pos = 0; }
int video_falhou(void) { return falha; }
const char *video_erro_texto(void) { return falha ? txt : ""; }
int video_pronto(void) { return !falha; }
int video_terminou(void) { return 0; }
double video_pos(void) { return pos; }
double video_buffer_fim(void) { return 0; }
unsigned video_bufferando_ms(void) { return 0; }
int video_decoder_anunciou(void) { return 1; }
void video_parar(void) {}
const Stream *stream_item(int i) { return i >= 0 && i < fontes ? &lista[i] : NULL; }
int stream_n(void) { return fontes; }
int stream_canal_proxima(int i) { return i + 1 < fontes ? i + 1 : -1; }
const char *i18n(const char *s) { return s; }
void proxyts_definir_cabecalhos(const char *c) { (void)c; }
int proxyts_disponivel(void) { return 0; }
int stalker_e_id(const char *id) { return !strncmp(id, "stalker:", 8); }
int m3u_e_id(const char *id) { return !strncmp(id, "nvm3u:", 6); }
void video_definir_cabecalhos(const char *c) { (void)c; }
int stream_canal_prazo_longo(int i) { (void)i; return 1; }
void stream_definir_atual(int i) { (void)i; }
int nv_webos_major(void) { return 0; }
unsigned ajustes_livetv_espera_ms(void) { return 0; }
int ajustes_livetv_proxy(void) { return 0; }
int guia_proxy_do_canal(const char *id, int p) { (void)id; return p; }
void marco(const char *n) { (void)n; }
int proxyts_redirecionou(void) { return 0; }
const char *video_url_atual(void) { return ultima; }
int xtream_conta_aviso(const XtreamConta *c, long long a) { (void)c; (void)a; return XA_NADA; }
int xtream_conta_canal(const char *id, XtreamConta *o) { (void)id; (void)o; return 0; }
void xtream_formato_canal_funcionou(const char *id, const char *u) { (void)id; (void)u; }
int xtream_formatos_canal(const char *id, const char *e[2]) { (void)id; e[0] = "ts"; return 1; }
int xtream_url_limitada(const char *u) { (void)u; return limitada; }
int xtream_conexoes_limitadas(void) { return limitada; }
int xtream_e_id(const char *id) { return !strncmp(id, "xtream:", 7); }
static void novo(int n) {
  fontes = n; falha = erroCartao = abriu = 0; pos = 0; ultima[0] = 0; limitada = 0; txt = "2001 rede";
  for (int i = 0; i < 3; i++) { memset(&lista[i], 0, sizeof lista[i]); snprintf(lista[i].url, sizeof lista[i].url, "http://x/%d.ts", i); lista[i].tsContinuo = 1; }
  canalFonteIdx = 0; canalFonteDesde = agora; canalFontePrazo = CANAL_FONTE_PRAZO_MS; canalViaProxy = 0; canalDiretoTentado = 1;
  nv_ls_zerar(&liveStall);
}
static void toca(int seg) { for (int i = 0; i < seg * 10; i++) { agora += 100; pos += 0.1; vigia(); } }
// Corre o tempo com a fonte caida; cada reabertura cai de novo na hora.
static int caido(int ms, int sempre) {
  int ini = abriu; falha = 1;
  for (int i = 0; i < ms / 100 && !erroCartao && canalFonteIdx == 0; i++) {
    int a = abriu; agora += 100; vigia();
    if (abriu != a) { if (!sempre) break; if (canalFonteIdx == 0) falha = 1; }
  }
  return abriu - ini;
}
int main(void) {
  // Provedor que derruba a cada 30 s, dez vezes: sempre volta a mesma fonte.
  novo(1);
  for (int i = 0; i < 10; i++) {
    toca(30); assert(caido(5000, 0) == 1);
    assert(!strcmp(ultima, "http://x/0.ts") && canalFonteIdx == 0 && !erroCartao);
  }
  // Fonte que morreu de vez: 4 reaberturas (~20 s) e so entao o erro.
  novo(1); toca(30); { Uint32 t = agora; assert(caido(60000, 1) == 4 && erroCartao);
    assert(agora - t >= 20000 && agora - t < 22000); }
  // Com outra fonte: 2 reaberturas (~4 s) e passa para ela.
  novo(2); toca(30); { Uint32 t = agora; caido(60000, 1);
    assert(canalFonteIdx == 1 && !strcmp(ultima, "http://x/1.ts") && !erroCartao && agora - t < 5000); }
  // Nunca tocou: como sempre foi, erro (ou proxima fonte) na hora.
  novo(1); falha = 1; agora += 100; vigia(); assert(erroCartao && !abriu);
  novo(2); falha = 1; agora += 100; vigia(); assert(canalFonteIdx == 1 && abriu == 1);
  // Conta de uma tela que recusa (458) logo depois da queda: espera e tenta.
  novo(1); limitada = 1; toca(30); assert(caido(5000, 0) == 1);
  txt = "HTTP 458"; assert(caido(60000, 1) == 3 && erroCartao);
  puts("canal_erro_reabre: PASS");
  return 0;
}
