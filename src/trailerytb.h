// TRAILER DO YOUTUBE NO PLAYER NATIVO (KALIDORA, 27/12/2026).
//
// O mesmo caminho do Nuvio (InAppYouTubeExtractor.kt, extractSingleUrl): pergunta
// ao player do YouTube pelo id e toca o HLS que ele devolve, com video e audio
// numa URL so. O id vem do TMDB (extras.c), ja ordenado pelo idioma da pessoa.
//
// POUCOS PEDIDOS: so quando a pessoa vai ver o trailer, um id por vez, resposta
// guardada na memoria ate perto de vencer. Se o YouTube recusar (429 ou pedido
// de login), para por 15 min; nao insiste nem tenta contornar.
#ifndef NV_TRAILERYTB_H
#define NV_TRAILERYTB_H

#ifndef NV_TRAILER_YTB
#ifdef NV_ANDROID
#define NV_TRAILER_YTB 1
#else
#define NV_TRAILER_YTB 0
#endif
#endif

// Pede em fio proprio. Idempotente.
void        trailerytb_pedir(const char *id);
// A URL do HLS, ou NULL. Leva no fim "#nvtrailer=<idioma>,<altura>", que o
// NvPlayer.kt le (audio dublado e teto de definicao) e que nao vai a rede.
const char *trailerytb_url(const char *id);
// 1 quando a resposta ja veio, com ou sem trailer. 0 em voo ou nunca pedido.
int         trailerytb_respondeu(const char *id);
// O player recusou esta URL: conta como sem trailer nesta sessao.
void        trailerytb_falhou(const char *id);
#endif
