// KALIDORA (06/12): TAMANHO DO LOGO POR TITULO E POR TELA.
//
// O dono: "nao queria que fosse para todas as series; eu configuraria em
// Trocar arte > Logo > Tamanho do logo, e ali escolheria o tamanho em cada
// tela". Tres telas: pagina inicial, pagina do titulo e player (pausa e
// controles). Valor em % (80..200) ou 0 = segue o ajuste geral da tela.
//
// A chave e a do titulo (arteesc_chave: "tt123:2:4" -> "tt123"), um arquivo
// por aparelho (logo-tamanho.txt), linhas "chave<TAB>home<TAB>titulo<TAB>player".
#ifndef NV_LOGOTAM_H
#define NV_LOGOTAM_H

enum { LOGO_TELA_HOME = 0, LOGO_TELA_TITULO = 1, LOGO_TELA_PLAYER = 2, LOGO_TELAS = 3 };
#define LOGOTAM_MIN 80
#define LOGOTAM_MAX 200
#define LOGOTAM_PASSO 10

// % escolhido para este titulo nesta tela, ou 0 (segue o ajuste geral).
int  logotam_obter(const char *id, int tela);
// Grava (0 = volta a seguir o ajuste geral). Devolve 1 se mudou.
int  logotam_definir(const char *id, int tela, int pct);
// Fator final da tela para o titulo: o do titulo, se houver; senao o geral.
float logotam_fator(const char *id, int tela);

#endif
