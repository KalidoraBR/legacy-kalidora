// KALIDORA (10/12/2026): "Nuvio Sync" SO LEITURA, com a conta OFICIAL do Nuvio
// (https://api.nuvio.tv, API publica documentada em nuvio.tv/docs/server-api).
//
// O QUE FAZ: vincula a conta oficial do Nuvio a um perfil desta TV, le os
// perfis de la, le o progresso e os vistos (fonte "Nuvio oficial" do Continuar
// assistindo) e le a lista de add-ons para trazer para a conta PROPRIA.
//
// O QUE NUNCA FAZ: escrever no Nuvio. Nenhuma chamada sync_push_*, nenhum
// delete, nem logout. Os unicos pedidos sao: /auth/v1/token (senha e
// refresh), rpc/sync_pull_profiles, rpc/sync_pull_watch_progress,
// rpc/sync_pull_watched_items e GET /rest/v1/addons. A senha so vai ao Nuvio
// no login e e apagada da memoria; no disco ficam so os tokens, num arquivo
// proprio por perfil (nuviooficial-p<N>.txt, 0600), nunca no ajustes.txt.
//
// O uso do servico hospedado do Nuvio por terceiros nao e licenciado pelo
// projeto; o dono do fork aceitou isso para uso pessoal e so de leitura.
#ifndef NV_NUVIOSYNC_H
#define NV_NUVIOSYNC_H
#include "catalogo.h"

enum { NVS_DESLIGADO = 0, NVS_ENTRANDO, NVS_LIGADO, NVS_ERRO, NVS_EXPIROU };

// 1 quando este perfil tem vinculo (token) com a conta oficial.
int nuviosync_ativo(void);
int nuviosync_estado(void);
const char *nuviosync_erro(void);    // texto curto em portugues
const char *nuviosync_email(void);

// Login por e-mail e senha, num fio. `senha` e apagada (memset) aqui dentro.
void nuviosync_entrar(const char *email, char *senha);
// Apaga o vinculo deste perfil (so o arquivo local; nada vai ao Nuvio).
void nuviosync_desvincular(void);

// Perfis do Nuvio. O indice escolhido e o que este perfil local le.
int  nuviosync_perfis_carregando(void);
void nuviosync_perfis_recarregar(void);   // num fio
int  nuviosync_perfis_n(void);
int  nuviosync_perfil_indice(void);       // 1..6; 0 sem vinculo
const char *nuviosync_perfil_nome(void);
void nuviosync_perfil_proximo(void);      // passa para o proximo perfil da lista

// CONTINUAR ASSISTINDO. BLOQUEIA (rede): so do fio de descoberta. Devolve os
// pausados (progresso real) e as sementes "a seguir" (progresso 0: o episodio
// depois do ultimo visto). `seeds` recebe os ids das sementes. Sem vinculo, 0.
int nuviosync_continuar(CatItem *saida, int max, char (*seeds)[64], int *nSeeds, int maxSeeds);

// ADD-ONS: trazer a lista do Nuvio para a conta propria.
enum { NVA_NADA = 0, NVA_LENDO, NVA_PRONTO, NVA_APLICANDO, NVA_FEITO, NVA_ERRO };
// Le as duas listas (num fio) e prepara o resumo. modo 0 = somar, 1 = substituir.
void nuviosync_addons_preparar(int modo);
int  nuviosync_addons_estado(void);
int  nuviosync_addons_modo(void);
const char *nuviosync_addons_resumo(void);
// Aplica o que foi preparado (num fio). Substituir guarda antes uma copia.
// Nunca aplica lista vazia do Nuvio.
void nuviosync_addons_aplicar(void);
// Volta a lista guardada antes do ultimo "substituir" (num fio).
void nuviosync_addons_restaurar(void);
int  nuviosync_addons_tem_copia(void);
const char *nuviosync_addons_copia_resumo(void);
void nuviosync_addons_soltar(void);   // volta o estado para NADA (desarmar)

// PLUGINS: tabela `plugins` do Nuvio (interna, nao documentada; so leitura).
// Somar: entram os repositorios que esta TV ainda nao tem; o sync os sobe
// para a conta propria.
void nuviosync_plugins_preparar(void);
int  nuviosync_plugins_estado(void);
const char *nuviosync_plugins_resumo(void);
void nuviosync_plugins_aplicar(void);

// MANTER IGUAL AO NUVIO: ligado, confere ao abrir e a cada 15 min e deixa os
// add-ons da conta propria e os plugins iguais aos do Nuvio (so le o Nuvio).
int  nuviosync_seguir(void);
int  nuviosync_seguir_ocupado(void);
const char *nuviosync_seguir_resumo(void);
void nuviosync_seguir_alternar(void);
void nuviosync_passo(unsigned agoraMs);   // a cada quadro; barato

#endif
