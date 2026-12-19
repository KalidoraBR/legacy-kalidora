#ifndef NV_POSTERLOC_H
#define NV_POSTERLOC_H
// KALIDORA (18/12, dono: "a biblioteca esta com os posteres em ingles"):
// cartaz NO IDIOMA do app, pelo TMDB (/find?language=). A Biblioteca guarda o
// poster do metahub/Cinemeta, que e sempre o ingles. Aqui o pedido vai para
// um fio proprio, um por vez; ate a resposta chegar (ou se o TMDB nao tiver
// cartaz no idioma) volta `orig`. Resultado guardado em memoria e em disco
// (poster-idioma.txt), por idioma. Chamada barata, no fio de desenho.
const char *posterloc_url(const char *imdb, const char *tipo, const char *orig);
#endif
