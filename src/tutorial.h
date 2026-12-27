// TUTORIAL DE CONFIGURACAO (KALIDORA, 26/12/2026, pedido do dono): "um tutorial
// opcional quando eu instalar ele do zero, para eu saber o que preciso preencher".
//
// QUANDO ABRE: sozinho so em instalacao nova (tutorial_instalacao decide no arranque),
// com a home pronta. Quem ja usa o app o abre por Ajustes > Sobre e ajuda >
// "Tutorial de configuracao".
//
// NADA E GUARDADO AQUI: cada item leva a linha dele nos Ajustes, que ja grava na
// hora. O tutorial so LE se aquilo esta preenchido. Pular um item, portanto, nao
// mexe nos outros. O unico arquivo (tutorial.txt) diz se ele ficou pela metade
// ("n" = nunca visto, "p" = reabre no proximo arranque) ou acabou ("f"), e se a aparencia ja foi vista.
#ifndef NV_TUTORIAL_H
#define NV_TUTORIAL_H
#include <SDL2/SDL.h>

enum {
  TUT_CONTA = 0, TUT_ADDONS, TUT_TRAKT, TUT_PLANILHA, TUT_TV, TUT_APARENCIA,
  TUT_IA, TUT_NUVIO, TUT_JELLYFIN, TUT_N
};

void tutorial_instalacao(void);      // logo depois de dados_iniciar e antes de ajustes_dir (main.c)
void tutorial_dir(const char *dirArte);
void tutorial_abrir(void);           // dos Ajustes: direto na lista
// A home esta de pe e livre: abre em instalacao nova, e reabre se ficou pela metade ou se a pessoa volta de
// um item. 1 = abriu agora.
int  tutorial_na_home(void);
// Foi para outra parte do app em vez de voltar: nao puxa a pessoa de volta.
void tutorial_desistir_volta(void);
int  tutorial_aberto(void);
int  tutorial_pediu(void);           // TUT_* escolhido (uma vez), -1 = nada
int  tutorial_pronto(int item);      // aquele item ja esta preenchido
void tutorial_evento(const SDL_Event *e);
void tutorial_atualizar(float dt, Uint32 agora);
void tutorial_desenhar(Uint32 agora);
int  tutorial_foco(void);            // testes: item em foco, -1 = botao da esquerda
#endif
