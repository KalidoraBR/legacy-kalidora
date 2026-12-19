// MARCAR MINUTAGEM NO PLAYER e mandar ao Banco de Minutagens (KALIDORA, 19/12).
//
// POR QUE EXISTE (pedido do dono, 19/12/2026): o dono guarda, no app de
// celular "Banco de Minutagens" (github.com/KalidoraBR/banco-de-minutagens), o
// inicio e o fim da abertura, do recap e do encerramento de cada episodio, e
// dali eles vao para a planilha dele e para o IntroDB. Hoje ele assiste na TV,
// anota o tempo e digita no celular. Com isto, PAUSA o episodio, aperta o
// botao do cronometro no OSD e marca na hora; um "Enviar" manda tudo ao banco,
// que pergunta no celular "chegaram estas minutagens, esta certo?" e, no OK
// dele, grava na planilha e no IntroDB.
//
// O CAMINHO: o mesmo App da Web do Google Apps Script que o banco ja usa para a
// planilha (BancoDeMinutagens.gs). A TV faz um GET com
// action=receber_do_player e os tempos em segundos; o script guarda o pedido
// numa caixa de entrada (PropertiesService), e o banco a le ao abrir. Nada
// pago, sem conta nova, sem servidor proprio. O link mora em minutagem.txt
// na pasta de dados, por aparelho (como curadoria.txt): e do dono da TV.
//
// SO EPISODIO DE SERIE, e so onde o app ainda NAO tem a abertura (TheIntroDB,
// IntroDB, AniSkip ou capitulo do arquivo): quem decide e o player
// (transporteAcoes). Aqui so moram as marcas e o envio.
//
// AS MARCAS SAO DO EPISODIO: trocar de episodio (ou de serie) zera; fechar o
// player e voltar ao mesmo episodio mantem, enquanto o app estiver aberto.
#ifndef NV_MINUTAGEM_H
#define NV_MINUTAGEM_H
#include <stddef.h>

// Os seis tempos, na ordem do menu e do banco.
enum { MT_AB_INI, MT_AB_FIM, MT_RE_INI, MT_RE_FIM, MT_EN_INI, MT_EN_FIM, MT_N };

// Resultado de um envio, lido UMA vez por minutagem_resultado().
enum { MT_RES_NADA = 0, MT_RES_OK, MT_RES_FALHOU };

// Diz qual episodio esta tocando. Se mudou, as marcas zeram. `tmdb` e o id da
// SERIE no TMDB e `tt`/`te` o par do TMDB (0 = nao se sabe; o banco procura
// pelo imdb). `t`/`e` sao o par do catalogo. Barato: pode ser chamado a cada
// quadro.
void minutagem_episodio(const char *imdb, long tmdb, int tt, int te, int t, int e,
                        const char *serie);
// Segundos do campo, ou -1 quando nao marcado.
double minutagem_valor(int campo);
void   minutagem_marcar(int campo, double seg);
void   minutagem_apagar(int campo);
void   minutagem_limpar(void);
int    minutagem_qtd(void);          // quantos campos estao marcados
// 1 = as marcas deste episodio ja chegaram ao banco (e nada mudou depois).
int    minutagem_enviado(void);

// O link do App da Web ("" = nao configurado). 0 = recusado (nao e http/https).
const char *minutagem_url(void);
int         minutagem_definir_url(const char *url);

// Manda as marcas em segundo plano. 1 = saiu; 0 = ja ha um envio em curso;
// -1 = sem link; -2 = nada marcado. `durSeg` e a duracao do episodio (0 = nao
// se sabe), so informativa para o banco.
int minutagem_enviar(double durSeg);
int minutagem_enviando(void);
int minutagem_resultado(void);

// Exposto para o teste: monta o endereco do GET (base + parametros). 0 = nao
// coube ou sem link.
int minutagem_montar_url(char *dst, size_t n, const char *base, double durSeg);
#endif
