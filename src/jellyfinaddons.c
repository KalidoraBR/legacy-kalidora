// KALIDORA: liga o Jellyfin/Emby como origem extra de fontes do addons.c, como
// plexaddons.c faz com o Plex: um filme/serie aberto por QUALQUER catalogo e
// casado com o servidor por IMDb/TMDB e as fontes dele somam na lista. Arquivo
// a parte para jellyfin.c compilar e ser testado sem o modulo de addons.
#include "addons.h"
#include "ajustes.h"
#include "jellyfin.h"
#include <stdlib.h>
#include <string.h>

static int ativa(void) {
  return ajustes_jellyfin_ligado() && (jellyfin_casamento_ativo() || emby_casamento_ativo());
}

// Linhas proprias na folha de progresso de addons.c (progMarcarEx): as ULTIMAS
// do bloco de origens extras, longe dos scrapers dos plugins (que usam 0..n).
#define K_JELLYFIN 159
#define K_EMBY     158

// Uma instancia: so entra na folha (aviso 1 = buscando, 2 = pronto) quando o
// titulo existe no servidor; titulo que o servidor nao tem nao vira linha.
static int umServidor(int k, const char *nome, int (*tem)(const char *, const char *),
                      int (*cons)(const char *, const char *, int (*)(void *), void *, Stream **),
                      const char *id, const char *tipo, int (*cancelado)(void *), void *ctx,
                      OrigemAviso aviso, void *avisoU, Stream **l) {
  int n;
  *l = NULL;
  if (!tem(id, tipo)) return 0;
  if (cancelado && cancelado(ctx)) return -1;
  if (aviso) aviso(avisoU, k, nome, nome, 1, NULL, 0);
  n = cons(id, tipo, cancelado, ctx, l);
  if (aviso) aviso(avisoU, k, nome, nome, n > 0 ? 2 : 3, n > 0 ? *l : NULL, n > 0 ? n : 0);
  return n;
}

static int origem(const char *id, const char *tipo, int (*cancelado)(void *), void *ctx,
                  OrigemAviso aviso, void *avisoU, void *saida) {
  Stream *a = NULL, *b = NULL, **out = (Stream **)saida;
  int na = 0, nb = 0;
  *out = NULL;
  if (jellyfin_casamento_ativo())
    na = umServidor(K_JELLYFIN, "Jellyfin", jellyfin_tem_titulo, jellyfin_consultar,
                    id, tipo, cancelado, ctx, aviso, avisoU, &a);
  if (na < 0) { free(a); return -1; }
  if (cancelado && cancelado(ctx)) { free(a); return -1; }
  if (emby_casamento_ativo())
    nb = umServidor(K_EMBY, "Emby", emby_tem_titulo, emby_consultar,
                    id, tipo, cancelado, ctx, aviso, avisoU, &b);
  if (nb < 0) nb = 0;
  if (na > 0 && nb > 0) {
    Stream *l = realloc(a, sizeof(Stream) * (size_t)(na + nb));
    if (!l) { free(b); *out = a; return na; }
    memcpy(l + na, b, sizeof(Stream) * (size_t)nb);
    free(b);
    *out = l;
    return na + nb;
  }
  if (na > 0) { free(b); *out = a; return na; }
  free(a);
  *out = b;
  return nb;
}

// Consulta preparada (busca antecipada de addons.c): a copia guarda so QUAIS
// servidores estavam conectados; a conta em si e lida na hora pelo jellyfin.c,
// que ja descarta resposta de outra geracao (perfil/servidor trocado).
typedef struct { int jf, em; } Preparo;
static void *preparoCapturar(void) {
  Preparo *p = malloc(sizeof *p);
  if (p) { p->jf = jellyfin_casamento_ativo(); p->em = emby_casamento_ativo(); }
  return p;
}
static int preparoAtual(const void *u) {
  const Preparo *p = u;
  return p && p->jf == jellyfin_casamento_ativo() && p->em == emby_casamento_ativo();
}
static int preparoConsultar(const void *u, const char *id, const char *tipo,
                            int (*cancelado)(void *), void *ctx,
                            OrigemAviso aviso, void *avisoU, Stream **saida) {
  (void)u;
  return origem(id, tipo, cancelado, ctx, aviso, avisoU, saida);
}
static void preparoLiberar(void *u) { free(u); }

void jellyfin_ligar_aos_addons(void) {
  static const OrigemPreparoOps ops = { preparoCapturar, preparoAtual, preparoConsultar, preparoLiberar };
  addons_definir_origem_extra(origem, ativa);
  addons_definir_origem_extra_preparo(origem, &ops);
}
