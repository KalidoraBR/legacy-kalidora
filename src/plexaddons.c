// Liga o Plex como origem extra de fontes do addons.c (um arquivo a parte para
// plex.c compilar e ser testado sem arrastar o modulo de addons).
#include "addons.h"
#include "plex.h"

// KALIDORA (06/12): a folha de fontes e montada AOS POUCOS, pelos avisos de
// cada origem; sem aviso, a fonte do Plex chegava depois e nao entrava na
// lista (o mesmo defeito achado no Jellyfin). Agora o Plex abre a propria
// linha (1 = buscando, 2 = pronto, 3 = sem fonte), e so quando o titulo esta
// no indice do servidor. Linha 157: longe dos scrapers dos plugins (0..n).
#define K_PLEX 157
static int avisar(int n, Stream **l, OrigemAviso aviso, void *avisoU) {
  if (aviso) aviso(avisoU, K_PLEX, "Plex", "Plex", n > 0 ? 2 : 3, n > 0 ? *l : NULL, n > 0 ? n : 0);
  return n;
}
static int origem(const char *id, const char *tipo, int (*cancelado)(void *), void *ctx,
                  OrigemAviso aviso, void *avisoU, void *saida) {
  Stream **l = (Stream **)saida;
  *l = NULL;
  if (!plex_tem_titulo(id, tipo)) return 0;
  if (aviso) aviso(avisoU, K_PLEX, "Plex", "Plex", 1, NULL, 0);
  return avisar(plex_consultar(id, tipo, cancelado, ctx, l), l, aviso, avisoU);
}

static void *preparoCapturar(void) { return plex_preparo_capturar(); }
static int preparoAtual(const void *p) { return plex_preparo_atual(p); }
static int preparoConsultar(const void *p, const char *id, const char *tipo,
                            int (*cancelado)(void *), void *ctx,
                            OrigemAviso aviso, void *avisoU, Stream **saida) {
  *saida = NULL;
  if (!plex_preparo_tem_titulo(p, id, tipo)) return 0;
  if (aviso) aviso(avisoU, K_PLEX, "Plex", "Plex", 1, NULL, 0);
  return avisar(plex_preparo_consultar(p, id, tipo, cancelado, ctx, saida), saida, aviso, avisoU);
}
static void preparoLiberar(void *p) { plex_preparo_liberar(p); }
void plex_ligar_aos_addons(void) {
  static const OrigemPreparoOps ops = { preparoCapturar, preparoAtual, preparoConsultar, preparoLiberar };
  addons_definir_origem_extra(origem, plex_casamento_ativo);
  addons_definir_origem_extra_preparo(origem, &ops);
}
