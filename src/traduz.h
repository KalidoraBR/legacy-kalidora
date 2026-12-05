// KALIDORA: TRADUCAO DE TEXTO CURTO (criticas do Trakt no painel de pausa).
//
// Sem chave, usa o MyMemory (gratis, sem cadastro, cerca de 5 mil letras por
// dia). Com a chave da DeepL API Free (digitada em Ajustes, fica em deepl.txt
// nesta TV), usa a DeepL. Cada traducao fica guardada em traducoes.txt: o
// mesmo texto nunca vai duas vezes para a rede.
#ifndef NV_TRADUZ_H
#define NV_TRADUZ_H
#include <stddef.h>

// Le a chave da DeepL e o cache do disco. Chamar uma vez, no arranque.
void traduz_carregar(void);

// BLOQUEIA (rede): chamar so de um fio. `de` = idioma do texto ("en", "" =
// detectar); `para` = idioma da interface ("pt"). 1 quando `dst` tem a
// traducao (do cache ou da rede); 0 sem rede, sem cota ou texto ja no idioma.
int traduz_texto(const char *src, const char *de, const char *para,
                 char *dst, size_t n);

// Chave da DeepL: vazio apaga. Mascarada para a tela ("····abcd").
void traduz_definir_chave_deepl(const char *txt);
const char *traduz_chave_deepl_mascarada(void);
int traduz_tem_chave_deepl(void);

#endif
