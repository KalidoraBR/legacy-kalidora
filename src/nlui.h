// DESIGN SYSTEM DO LAYOUT NOVO (KALIDORA, 22/12, dono: "considera como design
// system esse layout"). Ajustes > Layout da home > "Netflix (teste)".
//
// As telas e os menus do layout novo tiram daqui a cor, o canto e o foco, em vez
// de cada arquivo ter os seus. Regras:
//   1. fundo preto; a arte so no canto de cima a direita, sumindo no preto;
//   2. o foco e UMA superficie branca com texto escuro, e desliza;
//   3. escolhido sem foco = cinza; barra de progresso = vermelha;
//   4. listas verticais com nome escrito, nunca icone sozinho;
//   5. canto pequeno (4 px), sem vidro e sem contorno colorido.
#ifndef NV_NLUI_H
#define NV_NLUI_H
#include "gfx.h"

#define NLUI_RAIO        4.0f    // linha em foco, miniatura, chip
#define NLUI_RAIO_CAIXA  4.0f    // caixa de menu
#define NLUI_RAIO_SOLTO 14.0f    // dentro de Fontes e Episodios (A42, lista 7)
#define NLUI_TINTA      18       // texto sobre o foco branco
#define NLUI_TINTA2     84       // apoio sobre o foco branco
#define NLUI_TXT        235      // texto
#define NLUI_TXT2       165      // apoio
#define NLUI_BARRA_R    0.898f   // #E50914
#define NLUI_BARRA_G    0.035f
#define NLUI_BARRA_B    0.078f

int  nlui_ativo(void);                       // o layout novo esta escolhido?
void nlui_foco(GfxRect r, float a);          // a superficie branca do foco
void nlui_escolhido(GfxRect r, float a);     // escolhido, com o foco em outro lugar
void nlui_caixa(GfxRect r, float a);         // fundo de menu e de janela
// Barra de quanto ja foi visto. `sobreFoco` 0..1: o trilho escurece no branco.
void nlui_barra(GfxRect r, float pct, float sobreFoco, float a);
// Uma linha de menu: icone + nome. `f` 0..1 = foco.
void nlui_linha(GfxRect r, const char *rotulo, const char *icone, float f, float a);
void nlui_sublinha(float x, float y, float w, float a);   // o fio vermelho do item atual
// Sombra que escurece da esquerda para a direita: cheia ate `cheio`, zero em `fim`.
void nlui_sombra_esq(float cheio, float fim, float h, float forca, float a);
float nlui_selo(float x, float y, float h, const char *txt, float a);   // selo so de contorno; devolve a largura
int  nlui_cinza(int solto, int focado, float f);   // cor do texto conforme o foco
#endif
