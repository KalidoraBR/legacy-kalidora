// Fork Kalidora: "Adicionar addon" em Ajustes > Addons.
//
// O Nuvio Legacy so LE os addons da conta (#360, mao unica): quem cadastra e o
// site/celular do Nuvio oficial. Num servidor proprio nao ha site, entao a TV
// precisa poder cadastrar. Este modulo confere o manifesto e grava o addon na
// conta pela RPC `sync_add_addon` (ver o SQL do fork); a lista da TV volta pelo
// pull de sempre (sync_manual_addons), sem mexer na regra da mao unica.
//
// Tudo de rede roda num fio proprio: a tela so pergunta o resultado.
#ifndef NV_ADDONCONTA_H
#define NV_ADDONCONTA_H

enum {
  ADDONCONTA_NADA = 0,       // nada terminou desde a ultima pergunta
  ADDONCONTA_ADICIONADO,     // entrou na conta
  ADDONCONTA_JA_EXISTIA,     // ja estava na conta (foi religado)
  ADDONCONTA_URL_INVALIDA,   // nao e http(s)
  ADDONCONTA_SEM_MANIFESTO,  // o endereco nao respondeu um manifesto de addon
  ADDONCONTA_SEM_CONTA,      // sem login
  ADDONCONTA_FALHA_SERVIDOR, // a conta recusou ou nao respondeu
  ADDONCONTA_REMOVIDO,       // saiu da conta
  ADDONCONTA_NAO_ACHOU,      // a conta nao tem esse addon (ja tinha saido?)
  ADDONCONTA_MOVIDO,         // KALIDORA: mudou de posicao na conta
  ADDONCONTA_NA_PONTA        // KALIDORA: ja era o primeiro/ultimo
};

// KALIDORA: sobe (delta -1) ou desce (+1) o addon na ordem da conta
// (RPC sync_move_addon). Mesmo contrato de addonconta_remover.
int addonconta_mover(const char *base, const char *nome, int delta);

// Remove da conta o addon com esta base (addons_base) e este nome. Mesmo
// contrato de addonconta_adicionar: 1 = saiu, 0 = ja ha um pedido em curso.
int addonconta_remover(const char *base, const char *nome);

// Comeca a adicionar. 1 = saiu (o resultado chega depois); 0 = ja ha um em
// curso; o resultado de URL invalida/sem conta tambem chega por _resultado().
int addonconta_adicionar(const char *texto);
// 1 enquanto o fio esta conferindo/gravando.
int addonconta_rodando(void);
// Resultado do ultimo pedido terminado (consome: a proxima chamada da NADA).
int addonconta_resultado(void);
// Nome do addon do ultimo resultado (do manifesto), "" se nao houver.
const char *addonconta_nome(void);

#endif
