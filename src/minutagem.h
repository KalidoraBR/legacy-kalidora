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
// SO EPISODIO DE SERIE, e SEMPRE (2a rodada, 19/12, dono): tambem onde o app
// ja tem a abertura (TheIntroDB, IntroDB, AniSkip), porque a de la pode estar
// errada e ele corrige na planilha pessoal. Quem decide e o player
// (transporteAcoes). Aqui so moram as marcas e o envio.
//
// 2a RODADA (19/12, dono testou na TV):
//  - MINUTAGEM FIXA: a planilha tem, por serie, a duracao fixa da abertura, do
//    recap e do encerramento (linha 6, A6:C6). A TV le uma vez pelo mesmo App
//    da Web (action=import_to_app, o que o celular ja usa) e, ao marcar o
//    inicio, ja calcula o fim (e vice-versa), como o app do celular faz.
//  - AJUSTE FINO: a pausa passa do ponto; cada tempo anda de 1 em 1 segundo.
//  - "NAO POSSUI": o trecho que o episodio nao tem vai como an/rn/en=1.
//  - Copiar as do episodio anterior (como o "Copiar tudo do episodio anterior"
//    do celular), enquanto o app estiver aberto.
//
// AS MARCAS SAO DO EPISODIO: trocar de episodio (ou de serie) zera; fechar o
// player e voltar ao mesmo episodio mantem.
//
// NADA SE PERDE (22/12, dono: "se eu clicar em enviar e nao for, ao voltar ao
// episodio os tempos tem de estar la"): cada marca vai para
// minutagem-guardadas.txt, por episodio, e volta mesmo depois de trocar a fonte
// ou fechar o app. "Enviar" poe o episodio numa fila, tambem no disco, e
// minutagem_passo() tenta de novo sozinho (1, 2, 5, 10 min) ate o banco gravar.
#ifndef NV_MINUTAGEM_H
#define NV_MINUTAGEM_H
#include <stddef.h>

// Os seis tempos, na ordem do menu e do banco. Trecho = campo / 2.
enum { MT_AB_INI, MT_AB_FIM, MT_RE_INI, MT_RE_FIM, MT_EN_INI, MT_EN_FIM, MT_N };
enum { MT_ABERTURA, MT_RECAP, MT_ENCERRAMENTO, MT_TRECHOS };

// Resultado de um envio, lido UMA vez por minutagem_resultado().
// FILA_OK: chegou um que tinha falhado antes (nao o ultimo "Enviar").
enum { MT_RES_NADA = 0, MT_RES_OK, MT_RES_FALHOU, MT_RES_FILA_OK };

// As marcas deste episodio: nada, marcadas (nao enviadas), na fila, no banco.
enum { MT_EST_VAZIA = 0, MT_EST_NOVA, MT_EST_FILA, MT_EST_ENVIADA };

// Diz qual episodio esta tocando. Se mudou, as marcas zeram (e as do episodio
// que saiu ficam para "copiar do anterior"). `tmdb` e o id da SERIE no TMDB e
// `tt`/`te` o par do TMDB (0 = nao se sabe; o banco procura pelo imdb). `t`/`e`
// sao o par do catalogo. Barato: pode ser chamado a cada quadro.
void minutagem_episodio(const char *imdb, long tmdb, int tt, int te, int t, int e,
                        const char *serie);
// Segundos do campo, ou -1 quando nao marcado.
double minutagem_valor(int campo);
// 1 = o tempo nao foi marcado: saiu da minutagem fixa da serie.
int    minutagem_calculado(int campo);
// Marca. Com a minutagem fixa da serie, o outro lado do trecho (se vazio ou
// calculado) e completado.
void   minutagem_marcar(int campo, double seg);
// Ajuste fino: anda `delta` segundos (so se marcado). O fim calculado acompanha
// o inicio.
void   minutagem_ajustar(int campo, double delta);
void   minutagem_apagar(int campo);
void   minutagem_limpar(void);
// "Nao possui" do trecho: ligar apaga os tempos dele; marcar um tempo desliga.
int    minutagem_nao_possui(int trecho);
void   minutagem_definir_nao_possui(int trecho, int sim);
// 1 = o fim do trecho esta antes do inicio (o banco recusaria).
int    minutagem_invertido(int trecho);
int    minutagem_qtd(void);          // tempos marcados + trechos "nao possui"
// 1 = as marcas deste episodio ja chegaram ao banco (e nada mudou depois).
int    minutagem_enviado(void);
int    minutagem_estado(void);       // MT_EST_*

// Episodio anterior da MESMA serie, marcado nesta sessao do app.
int    minutagem_tem_anterior(int *t, int *e);
void   minutagem_copiar_anterior(void);

// Minutagem fixa da serie que esta tocando, em segundos (-1 = nao tem / ainda
// nao chegou). minutagem_fixas_buscar() pede a planilha em segundo plano (uma
// vez por sessao; de novo so se falhou); barato chamar sempre.
double minutagem_fixa(int trecho);
void   minutagem_fixas_buscar(void);
// O botao dos Ajustes: le a planilha de novo ja. 0 = sem link.
int    minutagem_fixas_atualizar(void);
// 0 = ainda nao pedida, 1 = buscando, 2 = chegou, 3 = falhou.
int    minutagem_fixas_estado(int *series);
// Exposto para o teste: le a resposta do import_to_app. Devolve quantas series
// com minutagem fixa entraram.
int    minutagem_fixas_ler(const char *json);
// "01:30", "1:30", "00:01:30" -> segundos; -1 = vazio ou nao e tempo.
double minutagem_texto_seg(const char *s);

// O link do App da Web ("" = nao configurado). 0 = recusado (nao e http/https).
const char *minutagem_url(void);
int         minutagem_definir_url(const char *url);

// Poe as marcas na fila de envio (e no disco). 1 = na fila, sai no proximo
// passo; 0 = episodio sem identificacao; -1 = sem link; -2 = nada marcado; -3 =
// algum fim antes do inicio. `durSeg` e a duracao do episodio (0 = nao se sabe),
// so informativa para o banco.
int minutagem_enviar(double durSeg);
int minutagem_enviando(void);
int minutagem_resultado(void);
// Uma vez por quadro, com o player aberto ou nao: grava o que mudou e anda a fila.
void minutagem_passo(unsigned agoraMs);
int  minutagem_na_fila(void);      // episodios esperando para ir ao banco
void minutagem_fila_agora(void);   // tenta os da fila ja, sem esperar a vez

// Exposto para o teste: monta o endereco do GET (base + parametros). 0 = nao
// coube ou sem link.
int minutagem_montar_url(char *dst, size_t n, const char *base, double durSeg);
#endif
