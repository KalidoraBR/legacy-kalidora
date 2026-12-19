// BOTOES DO PLAYER (R7, lista 6, 19/12): Ajustes > Reproducao > "Botoes do
// player". A pessoa esconde botoes da fileira do player, muda a ordem deles e
// restaura o padrao. Os escondidos continuam a um OK de distancia: o player
// poe um botao "Mais opcoes" (⋯) no fim da fileira, que abre a lista deles.
//
// So os botoes "de ferramenta" entram: Play e os pulos de capitulo ficam
// sempre no comeco (sao o transporte). A escolha mora em botoes-player.txt
// (dados), por aparelho, uma linha: as chaves na ordem, "-" na frente das
// escondidas. Ex.: "legendas,audio,-proporcao,fontes,...".
#ifndef NV_PLRBOTOES_H
#define NV_PLRBOTOES_H
#include <SDL2/SDL.h>

enum { PB_PROXIMO, PB_REINICIAR, PB_LEGENDAS, PB_AUDIO, PB_PROPORCAO, PB_FONTES,
       PB_CAPITULOS, PB_MARCAR, PB_EPISODIOS, PB_NESTE, PB_N };

void        plrbotoes_carregar(void);             // le uma vez (as outras chamadas ja carregam)
int         plrbotoes_ordem(int pos);             // o PB_* que esta na posicao `pos` (0..PB_N-1)
int         plrbotoes_oculto(int pb);             // 1 = vai para "Mais opcoes"
int         plrbotoes_padrao(void);               // 1 = nada mudado
const char *plrbotoes_nome(int pb);               // rotulo (nao traduzido)
const char *plrbotoes_icone(int pb);              // icone do player (pl_*)
// Para o teste: mexe e grava como o editor.
void        plrbotoes_alternar(int pb);
void        plrbotoes_mover(int pos, int dir);    // dir -1 = mais para a esquerda (antes)
void        plrbotoes_restaurar(void);
// O texto curto dos Ajustes ("Padrão", "2 ocultos", "Ordem mudada").
const char *plrbotoes_resumo(void);

// O EDITOR (uma camada por cima dos Ajustes, como o painel do registro).
void plrbotoes_editor_abrir(void);
int  plrbotoes_editor_aberto(void);
int  plrbotoes_editor_evento(const SDL_Event *e);   // 1 = consumiu
void plrbotoes_editor_desenhar(void);
#endif
