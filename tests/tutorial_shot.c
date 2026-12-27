// Tutorial de configuracao (src/tutorial.h): regras e fotos.
//  - instalacao nova abre sozinho; app ja em uso, nunca;
//  - pular um item nao mexe no que os outros ja guardaram;
//  - fechar no meio reabre na lista; "Terminar depois" encerra;
//  - escolher um item devolve o pedido e, na volta a home, a lista com o foco nele.
#include "../src/tutorial.c"
#include "nvtmp.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>

static char dir[NVT_MAX], prefixo[600];
static SDL_Window *w;

static void reiniciar(void) {   // o processo morreu e voltou
  aberto = pagina = foco = focoBv = volta = lido = novo = meio = adiado = viuAparencia = ultimo = 0;
  pedido = -1; entrada = 0;
  tutorial_instalacao();
  tutorial_dir("deploy/app/art");
}
static void tecla(SDL_Keycode k) { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = k; tutorial_evento(&e); }
static char marca(void) { char *s = dados_ler(TUT_ARQ), c = s ? s[0] : 0; free(s); return c; }
static void foto(const char *nome) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  SDL_Surface *s;
  char cam[700];
  int i, y;
  for (i = 0; i < 90; i++) {
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    tutorial_atualizar(1.0f / 60.0f, SDL_GetTicks());
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    tutorial_desenhar(SDL_GetTicks());
    if (i < 89) { SDL_GL_SwapWindow(w); SDL_Delay(4); }
  }
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  for (y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
  snprintf(cam, sizeof cam, "%s-%s.png", prefixo, nome);
  assert(IMG_SavePNG(s, cam) == 0);
  SDL_FreeSurface(s); free(pix); SDL_GL_SwapWindow(w);
}

int main(int argc, char **argv) {
  SDL_GLContext gl;
  int i;
  snprintf(prefixo, sizeof prefixo, "%s", argc > 1 ? argv[1] : nvt("/nuvio-tutorial"));
  nvt_set(dir, sizeof dir, "/nuvio-tut-XXXXXX");
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar("deploy/app/art");
  assert(!strcmp(dados_dir(), dir));
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  w = SDL_CreateWindow("tutorial", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(w); gl = SDL_GL_CreateContext(w); assert(gl);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar()); assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64); gfx_icones_dir("deploy/app/art");

  { char d2[NVT_MAX + 8], cam[NVT_MAX + 32]; FILE *f;   // fotos em portugues, seja qual for a maquina
    snprintf(d2, sizeof d2, "%s/pt", dir); mkdir(d2, 0755);
    snprintf(cam, sizeof cam, "%s/ajustes.txt", d2); f = fopen(cam, "w"); assert(f);
    fputs("idioma 0\nidiomaAutoLocal 0\n", f); fclose(f); ajustes_dir(d2); }
  // APP JA EM USO: so com o arquivo de ajustes, nada abre, nem depois.
  dados_gravar("ajustes.txt", "x 0\n");
  reiniciar(); assert(marca() == 'f'); assert(!tutorial_na_home());
  reiniciar(); assert(!tutorial_na_home());
  puts("ja em uso: nao abre");

  // INSTALACAO NOVA. O login cria perfis.txt entre um arranque e outro: a decisao
  // ja esta gravada e nao se perde.
  dados_apagar("ajustes.txt"); dados_apagar(TUT_ARQ);
  reiniciar(); assert(marca() == 'n');
  dados_gravar("perfis.txt", "1\n");
  reiniciar(); assert(tutorial_na_home() && tutorial_aberto() && pagina == 0);
  foto("1-boasvindas");
  tecla(SDLK_RIGHT); assert(focoBv == 1); tecla(SDLK_LEFT);
  tecla(SDLK_RETURN); assert(pagina == 1 && marca() == 'p');
  assert(!tutorial_pronto(TUT_PLANILHA) && !tutorial_pronto(TUT_TRAKT));
  foto("2-lista-vazia");

  // PULA conta e add-ons e trakt, preenche a planilha: o pedido sai certo, a volta
  // cai no mesmo item, e so ele mudou.
  while (tutorial_foco() < TUT_PLANILHA) tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  assert(!tutorial_aberto() && tutorial_pediu() == TUT_PLANILHA && tutorial_pediu() == -1);
  assert(minutagem_definir_url("https://exemplo.invalid/exec"));
  assert(tutorial_na_home() && tutorial_foco() == TUT_PLANILHA && pagina == 1);
  for (i = 0; i < TUT_N; i++) assert(tutorial_pronto(i) == (i == TUT_PLANILHA));
  // MORREU NO MEIO: reabre na lista, com a planilha guardada.
  reiniciar(); assert(tutorial_na_home() && pagina == 1 && tutorial_pronto(TUT_PLANILHA));
  puts("pular e fechar no meio: o resto fica guardado");

  // APARENCIA: visitar basta. TV ao vivo: uma conta de lista.
  while (tutorial_foco() < TUT_APARENCIA) tecla(SDLK_DOWN);
  tecla(SDLK_RETURN); assert(tutorial_pediu() == TUT_APARENCIA);
  assert(iptv_conta_adicionar(IPTV_M3U));
  assert(tutorial_na_home() && tutorial_pronto(TUT_APARENCIA) && tutorial_pronto(TUT_TV));
  foto("3-lista-pela-metade");
  // Foi para outra tela em vez de voltar: nao puxa de volta, mas o proximo arranque lembra.
  tecla(SDLK_RETURN); tutorial_pediu(); tutorial_desistir_volta(); assert(!tutorial_na_home());
  reiniciar(); assert(tutorial_na_home());
  tecla(SDLK_LEFT); assert(tutorial_foco() == -1);
  foto("4-terminar-depois");
  tecla(SDLK_RETURN); assert(!tutorial_aberto() && marca() == 'f');
  reiniciar(); assert(!tutorial_na_home());
  // Dos Ajustes abre sempre, e o Voltar fecha.
  tutorial_abrir(); assert(tutorial_aberto() && pagina == 1); tecla(SDLK_ESCAPE); assert(!tutorial_aberto());
  assert(tutorial_pronto(TUT_PLANILHA));

  tex_encerrar(); txt_encerrar(); gfx_encerrar(); SDL_GL_DeleteContext(gl); SDL_DestroyWindow(w); SDL_Quit();
  puts("PASS: tutorial de configuracao");
  return 0;
}
