// KALIDORA (R2): TRADUCAO DE LEGENDA POR IA (Gemini ou Groq, com a chave da
// pessoa).
//
// COMO FUNCIONA. A legenda continua a mesma (embutida, do servidor de midia ou
// de addon): na hora de DESENHAR, cada fala e trocada pela traducao em PT-BR,
// se ela ja chegou. Um fio traduz em lotes a partir do ponto em que o video
// esta, sempre um pouco a frente; o que ainda nao foi traduzido aparece no
// original. Nada disso segura o video: sem rede, sem chave ou sem cota, a
// legenda original fica e um aviso curto aparece.
//
// A TRADUCAO FICA GUARDADA nesta TV (legia_traducoes.txt): a mesma fala nunca
// vai duas vezes para a rede, entao rever um episodio nao gasta cota.
//
// A CHAVE e da pessoa, digitada em Ajustes, e fica so neste aparelho
// (ia_chave_gemini.txt / ia_chave_groq.txt). Nunca vai para o codigo, para o
// GitHub nem para o diario.
//
// Ideia e fluxo inspirados no ARVIO (https://github.com/ProdigyV21/ARVIO,
// Apache-2.0) e no Nuvio Arc (https://github.com/ysosrs123/NuvioTV-Fork,
// GPL-3.0). Nenhum codigo deles foi copiado; ver
// deploy/app/licencas/traducao-ia-creditos.txt.
#ifndef NV_LEGIA_H
#define NV_LEGIA_H
#include <stddef.h>

enum { LEGIA_GEMINI = 0, LEGIA_GROQ = 1 };

// Le as chaves e as traducoes guardadas. Pode chamar mais de uma vez.
void legia_carregar(void);

// Chave do servico (vazio apaga). Mascarada para a tela ("····abcd").
void legia_definir_chave(int servico, const char *txt);
const char *legia_chave_mascarada(int servico);
int  legia_tem_chave(int servico);

// Liga/desliga a traducao NESTA sessao do player. `servico` = LEGIA_*.
// legia_ligar devolve 0 (e deixa aviso) quando nao ha chave.
int  legia_ligar(int servico);
void legia_desligar(void);
int  legia_ativa(void);

// O player informa, a cada quadro, o instante da legenda (com atraso) e
// quantas falas ha no total, para o fio saber o que traduzir a seguir.
void legia_instante(double tLegenda);

// Contexto da obra para o prompt: titulo, tipo, generos, episodio e sinopses
// (texto livre, ja montado pelo player). Vazio = sem contexto.
void legia_contexto(const char *txt);

// Troca `texto` (uma fala) pela traducao quando ela ja existe. Devolve 1 se
// trocou. Sem traducao ainda, pede prioridade para ela e devolve 0.
int  legia_trocar(char *texto, size_t tam);

// Estado para o menu de legendas ("Traduzindo… 40 falas", "Erro: ...").
void legia_estado(char *dst, size_t tam);

// Aviso curto para o player mostrar uma vez (erro de rede, chave, cota).
// Devolve 1 quando havia aviso (e o consome).
int  legia_aviso_pegar(char *dst, size_t tam);

// Fim da sessao do player: para o fio (sem apagar o que ja foi traduzido).
void legia_encerrar(void);

#endif
