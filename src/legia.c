// KALIDORA (R2): traducao de legenda por IA. Ver legia.h.
#include "legia.h"
#include "legenda.h"
#include "dados.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LEGIA_MAX      4000    // falas guardadas (memoria e disco)
#define LEGIA_TXT       768
#define LEGIA_LOTE       20    // falas por pedido
#define LEGIA_FRENTE     40    // quantas falas a frente o fio olha
#define LEGIA_PEDIDOS    16
#define LEGIA_ARQ "legia_traducoes.txt"

typedef struct { uint64_t h; char *txt; } LgItem;

static pthread_mutex_t M = PTHREAD_MUTEX_INITIALIZER;
static LgItem itens[LEGIA_MAX];
static int nItens, proxItem, carregado, sujo;
static char chave[2][128];
static int ativa, servico, fioVivo, prontasSessao;
static double tAgora = -1.0;
static char pedTxt[LEGIA_PEDIDOS][LEGIA_TXT];
static uint64_t pedH[LEGIA_PEDIDOS];
static int nPed;
static char estado[160], aviso[200];
// Contexto da obra (titulo, episodio, sinopse) e as ultimas falas enviadas,
// para o modelo traduzir o SENTIDO e manter nomes e tom (ver promptMontar).
static char contexto[1600];
static char anteriores[4][LEGIA_TXT];
static int nAnteriores;
static int avisoNovo;
static Uint32 gravadoEm;

// --- utilidades ---------------------------------------------------------------
static uint64_t hashTxt(const char *s) {
  uint64_t h = 1469598103934665603ULL;
  for (; *s; s++) { h ^= (unsigned char)*s; h *= 1099511628211ULL; }
  return h ? h : 1;
}

static void chaveLimpa(const char *txt, char *dst, size_t n) {
  size_t j = 0;
  for (; txt && *txt && j + 1 < n; txt++)
    if ((unsigned char)*txt > ' ' && *txt != '"' && *txt != '\\') dst[j++] = *txt;
  dst[j] = 0;
}

static const char *arqChave(int s) { return s == LEGIA_GROQ ? "ia_chave_groq.txt" : "ia_chave_gemini.txt"; }

// Fala com letra? "♪♪" e "..." nao vao para a rede: ficam como estao.
static int temLetra(const char *s) {
  for (; *s; s++) {
    unsigned char c = (unsigned char)*s;
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c >= 0xC3) return 1;
  }
  return 0;
}

static int achaLocked(uint64_t h) {
  int i;
  for (i = 0; i < nItens; i++) if (itens[i].h == h) return i;
  return -1;
}

static void guardarLocked(uint64_t h, const char *txt) {
  int i = achaLocked(h);
  char *c = strdup(txt);
  if (!c) return;
  if (i >= 0) { free(itens[i].txt); itens[i].txt = c; sujo = 1; return; }
  if (nItens < LEGIA_MAX) i = nItens++;
  else { i = proxItem; proxItem = (proxItem + 1) % LEGIA_MAX; free(itens[i].txt); }
  itens[i].h = h; itens[i].txt = c;
  sujo = 1;
}

// Uma linha por fala: "<hash hex>\t<texto>", com \n escrito como "\\n".
// MONTA o arquivo com a trava e devolve o texto; quem chama GRAVA depois de
// soltar a trava (legia_trocar roda no fio de desenho e nao pode esperar o
// disco).
static char *montarLocked(int forca) {
  size_t cap = 64, n = 0;
  char *buf;
  int i;
  if (!sujo) return NULL;
  if (!forca && SDL_GetTicks() - gravadoEm < 60000u) return NULL;
  for (i = 0; i < nItens; i++) cap += 20 + strlen(itens[i].txt) * 2 + 2;
  buf = malloc(cap);
  if (!buf) return NULL;
  for (i = 0; i < nItens; i++) {
    const char *t = itens[i].txt;
    n += (size_t)snprintf(buf + n, cap - n, "%016llx\t", (unsigned long long)itens[i].h);
    for (; *t && n + 3 < cap; t++) {
      if (*t == '\n') { buf[n++] = '\\'; buf[n++] = 'n'; }
      else if (*t == '\\') { buf[n++] = '\\'; buf[n++] = '\\'; }
      else if (*t != '\r' && *t != '\t') buf[n++] = *t;
    }
    buf[n++] = '\n';
  }
  buf[n] = 0;
  sujo = 0;
  gravadoEm = SDL_GetTicks();
  return buf;
}
static void gravarFora(char *buf) {
  if (!buf) return;
  dados_gravar(LEGIA_ARQ, buf);
  free(buf);
}

void legia_carregar(void) {
  char *t, *p;
  int s;
  pthread_mutex_lock(&M);
  if (carregado) { pthread_mutex_unlock(&M); return; }
  carregado = 1;
  for (s = 0; s < 2; s++) {
    t = dados_ler(arqChave(s));
    chaveLimpa(t, chave[s], sizeof chave[s]);
    free(t);
  }
  t = dados_ler(LEGIA_ARQ);
  for (p = t; p && *p;) {
    char *fim = strchr(p, '\n'), *tab, txt[LEGIA_TXT];
    size_t j = 0;
    if (fim) *fim = 0;
    tab = strchr(p, '\t');
    if (tab) {
      uint64_t h = strtoull(p, NULL, 16);
      const char *q;
      for (q = tab + 1; *q && j + 1 < sizeof txt; q++) {
        if (*q == '\\' && q[1] == 'n') { txt[j++] = '\n'; q++; }
        else if (*q == '\\' && q[1] == '\\') { txt[j++] = '\\'; q++; }
        else txt[j++] = *q;
      }
      txt[j] = 0;
      if (h) guardarLocked(h, txt);
    }
    if (!fim) break;
    p = fim + 1;
  }
  free(t);
  sujo = 0;
  pthread_mutex_unlock(&M);
}

void legia_definir_chave(int s, const char *txt) {
  if (s != LEGIA_GROQ) s = LEGIA_GEMINI;
  legia_carregar();
  pthread_mutex_lock(&M);
  chaveLimpa(txt, chave[s], sizeof chave[s]);
  dados_gravar(arqChave(s), chave[s]);
  pthread_mutex_unlock(&M);
}

int legia_tem_chave(int s) {
  legia_carregar();
  return chave[s == LEGIA_GROQ ? 1 : 0][0] != 0;
}

const char *legia_chave_mascarada(int s) {
  static char m[2][24];
  const char *c;
  size_t n;
  s = s == LEGIA_GROQ ? 1 : 0;
  legia_carregar();
  c = chave[s];
  n = strlen(c);
  if (!n) return "nenhuma";
  snprintf(m[s], sizeof m[s], "····%s", n > 4 ? c + n - 4 : "");
  return m[s];
}

static void avisar(const char *txt) {
  pthread_mutex_lock(&M);
  if (strcmp(aviso, txt)) { snprintf(aviso, sizeof aviso, "%s", txt); avisoNovo = 1; }
  pthread_mutex_unlock(&M);
}

int legia_aviso_pegar(char *dst, size_t tam) {
  int r = 0;
  pthread_mutex_lock(&M);
  if (avisoNovo) { snprintf(dst, tam, "%s", aviso); avisoNovo = 0; r = 1; }
  pthread_mutex_unlock(&M);
  return r;
}

void legia_estado(char *dst, size_t tam) {
  pthread_mutex_lock(&M);
  snprintf(dst, tam, "%s", estado);
  pthread_mutex_unlock(&M);
}

// --- JSON minimo ---------------------------------------------------------------
static void jsonEscapar(const char *s, char *dst, size_t n) {
  size_t j = 0;
  for (; *s && j + 7 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '"' || c == '\\') { dst[j++] = '\\'; dst[j++] = (char)c; }
    else if (c == '\n') { dst[j++] = '\\'; dst[j++] = 'n'; }
    else if (c == '\r' || c == '\t') dst[j++] = ' ';
    else if (c < 0x20) continue;
    else dst[j++] = (char)c;
  }
  dst[j] = 0;
}

static size_t utf8De(unsigned cp, char *o) {
  if (cp < 0x80) { o[0] = (char)cp; return 1; }
  if (cp < 0x800) { o[0] = (char)(0xC0 | (cp >> 6)); o[1] = (char)(0x80 | (cp & 0x3F)); return 2; }
  if (cp < 0x10000) { o[0] = (char)(0xE0 | (cp >> 12)); o[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
                      o[2] = (char)(0x80 | (cp & 0x3F)); return 3; }
  o[0] = (char)(0xF0 | (cp >> 18)); o[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
  o[2] = (char)(0x80 | ((cp >> 6) & 0x3F)); o[3] = (char)(0x80 | (cp & 0x3F)); return 4;
}

// `p` aponta para a aspa de abertura. Devolve o ponteiro depois da aspa de
// fechamento (NULL se a cadeia nao fecha). `dst` pode ser NULL (so pula).
static const char *jsonCadeia(const char *p, char *dst, size_t n) {
  size_t j = 0;
  if (*p != '"') return NULL;
  for (p++; *p && *p != '"'; p++) {
    char tmp[4];
    size_t k = 1;
    tmp[0] = *p;
    if (*p == '\\') {
      p++;
      switch (*p) {
        case 'n': tmp[0] = '\n'; break;
        case 't': tmp[0] = ' '; break;
        case 'r': tmp[0] = ' '; break;
        case 'b': case 'f': tmp[0] = ' '; break;
        case 'u': {
          unsigned cp = (unsigned)strtoul((char[5]){ p[1], p[2], p[3], p[4], 0 }, NULL, 16);
          p += 4;
          if (cp >= 0xD800 && cp < 0xDC00 && p[1] == '\\' && p[2] == 'u') {
            unsigned lo = (unsigned)strtoul((char[5]){ p[3], p[4], p[5], p[6], 0 }, NULL, 16);
            if (lo >= 0xDC00 && lo < 0xE000) { cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00); p += 6; }
          }
          k = utf8De(cp, tmp);
          break; }
        case 0: return NULL;
        default: tmp[0] = *p; break;
      }
    }
    if (dst && j + k < n) { memcpy(dst + j, tmp, k); j += k; }
  }
  if (dst && n) dst[j < n ? j : n - 1] = 0;
  return *p == '"' ? p + 1 : NULL;
}

// Valor de cadeia da PRIMEIRA chave `nome` no texto (busca simples, basta para
// as respostas do Gemini e do Groq).
static int jsonValor(const char *txt, const char *nome, char *dst, size_t n) {
  char alvo[40];
  const char *p;
  snprintf(alvo, sizeof alvo, "\"%s\"", nome);
  p = strstr(txt, alvo);
  if (!p) return 0;
  p += strlen(alvo);
  while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t' || *p == ':') p++;
  return jsonCadeia(p, dst, n) != NULL;
}

// A resposta do modelo: um array JSON de cadeias (as vezes dentro de ```json).
static int lerArray(const char *txt, char saida[][LEGIA_TXT], int max) {
  const char *p = strchr(txt, '[');
  int n = 0;
  if (!p) return -1;
  for (p++;;) {
    while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t' || *p == ',') p++;
    if (*p == ']') return n;
    if (*p != '"' || n >= max) return -1;
    p = jsonCadeia(p, saida[n], LEGIA_TXT);
    if (!p) return -1;
    n++;
  }
}

// --- o pedido ------------------------------------------------------------------
static const char *MODELOS_GEMINI[] = { "gemini-flash-latest", "gemini-2.5-flash", "gemini-2.0-flash" };
static const char *MODELOS_GROQ[]   = { "llama-3.3-70b-versatile", "llama-3.1-8b-instant" };
static int modeloGemini, modeloGroq;

// O PEDIDO AO MODELO. Escrito para traducao de legenda de verdade (o padrao
// das legendas profissionais no Brasil), nao literal: com o contexto da obra,
// as falas anteriores e regras de legenda. Nao usa busca na web: o contexto
// vai junto (titulo, episodio, sinopse), o que e mais rapido e nao gasta a
// cota extra de "pesquisa" do Gemini; o modelo ja conhece as obras conhecidas.
static void promptMontar(char *p, size_t tam, const char *lista, int n) {
  char ctx[1600], ant[4 * LEGIA_TXT + 64];
  int i, na;
  size_t k = 0;
  pthread_mutex_lock(&M);
  snprintf(ctx, sizeof ctx, "%s", contexto);
  na = nAnteriores;
  ant[0] = 0;
  for (i = 0; i < na; i++) {
    k += (size_t)snprintf(ant + k, sizeof ant - k, "- %s\n", anteriores[i]);
    if (k >= sizeof ant) break;
  }
  pthread_mutex_unlock(&M);
  snprintf(p, tam,
    "Você é um tradutor profissional de legendas para o português do Brasil, com o padrão de "
    "qualidade das legendas de streaming no Brasil.\n\n"
    "%s%s%s"
    "%s%s%s"
    "Regras:\n"
    "1. Traduza o SENTIDO, não palavra por palavra. O texto tem de soar como português brasileiro "
    "natural e falado. Adapte gírias, expressões idiomáticas, piadas e trocadilhos para equivalentes "
    "que funcionem no Brasil.\n"
    "2. Use o que você sabe desta obra: nomes de personagens, lugares, organizações, apelidos e termos "
    "próprios como ficaram conhecidos no Brasil (legendas e dublagem oficiais), quando existirem. "
    "Nomes de pessoas não se traduzem.\n"
    "3. Mantenha o tom e o jeito de falar de cada personagem (formal, informal, técnico, irônico). "
    "Palavrões na mesma intensidade, sem suavizar nem exagerar.\n"
    "4. Cuide da concordância de gênero e número e do tratamento (você, o senhor, a senhora) de acordo "
    "com quem fala e com quem.\n"
    "5. Legenda é curta: frases enxutas, fáceis de ler, no máximo cerca de 42 caracteres por linha. "
    "Mantenha as quebras de linha (\\n) onde existirem.\n"
    "6. Traduza também sons e indicações entre colchetes ou parênteses, como [risos] ou (suspira). "
    "Mantenha símbolos como ♪ e itálicos marcados.\n"
    "7. Cada item do array é uma fala separada: não junte, não divida e não pule falas. "
    "Mesma ordem e mesma quantidade.\n\n"
    "Responda SOMENTE com um array JSON de %d strings, sem explicações.\n\n"
    "Falas para traduzir (array JSON):\n%s",
    ctx[0] ? "Contexto da obra:\n" : "", ctx, ctx[0] ? "\n\n" : "",
    ant[0] ? "Falas anteriores (só contexto, NÃO traduza):\n" : "", ant, ant[0] ? "\n" : "",
    n, lista);
}

// 1 ok, 0 resposta ruim (tentar lote menor), -1 erro de rede/servico (esperar),
// -2 chave recusada (parar).
static int pedir(int s, const char *chv, char textos[][LEGIA_TXT], int n, char saida[][LEGIA_TXT]) {
  size_t cap = 4096 + (size_t)n * LEGIA_TXT * 2;
  char *lista = malloc(cap), *corpo = malloc(cap + 2048), *resp, *modeloTxt;
  char esc[LEGIA_TXT * 2], cabA[200], url[256];
  const char *cab[3];
  size_t j = 0;
  int i, st = 0, r = -1;
  if (!lista || !corpo) { free(lista); free(corpo); return -1; }
  lista[j++] = '[';
  for (i = 0; i < n; i++) {
    jsonEscapar(textos[i], esc, sizeof esc);
    j += (size_t)snprintf(lista + j, cap - j, "%s\"%s\"", i ? "," : "", esc);
  }
  snprintf(lista + j, cap - j, "]");
  {
    // O prompt vai em TEXTO puro e e escapado uma vez so, inteiro.
    size_t tp = cap + 8192;
    char *prompt = malloc(tp), *pesc = malloc(tp * 2);
    if (!prompt || !pesc) { free(prompt); free(pesc); free(lista); free(corpo); return -1; }
    promptMontar(prompt, tp, lista, n);
    jsonEscapar(prompt, pesc, tp * 2);
    free(corpo);
    corpo = malloc(strlen(pesc) + 1024);
    if (!corpo) { free(prompt); free(pesc); free(lista); return -1; }
    if (s == LEGIA_GROQ) {
      snprintf(url, sizeof url, "https://api.groq.com/openai/v1/chat/completions");
      snprintf(cabA, sizeof cabA, "Authorization: Bearer %s", chv);
      sprintf(corpo, "{\"model\":\"%s\",\"temperature\":0.3,\"messages\":[{\"role\":\"user\",\"content\":\"%s\"}]}",
              MODELOS_GROQ[modeloGroq], pesc);
    } else {
      snprintf(url, sizeof url, "https://generativelanguage.googleapis.com/v1beta/models/%s:generateContent",
               MODELOS_GEMINI[modeloGemini]);
      snprintf(cabA, sizeof cabA, "x-goog-api-key: %s", chv);
      sprintf(corpo, "{\"contents\":[{\"parts\":[{\"text\":\"%s\"}]}],"
                     "\"generationConfig\":{\"temperature\":0.3,\"responseMimeType\":\"application/json\"}}", pesc);
    }
    free(prompt); free(pesc);
  }
  cab[0] = cabA; cab[1] = "Content-Type: application/json"; cab[2] = NULL;
  resp = rede_postar_st(url, 30, cab, corpo, &st);
  free(lista); free(corpo);
  if (!resp) { printf("[legia] sem resposta (rede)\n"); return -1; }
  if (st == 404) {
    // Modelo saiu do ar: tenta o seguinte da lista.
    if (s == LEGIA_GROQ && modeloGroq + 1 < (int)(sizeof MODELOS_GROQ / sizeof *MODELOS_GROQ)) modeloGroq++;
    else if (s != LEGIA_GROQ && modeloGemini + 1 < (int)(sizeof MODELOS_GEMINI / sizeof *MODELOS_GEMINI)) modeloGemini++;
    printf("[legia] modelo indisponivel (404), trocando\n");
    free(resp);
    return -1;
  }
  if (st == 401 || st == 403 || (st == 400 && (strstr(resp, "API key") || strstr(resp, "API_KEY") || strstr(resp, "invalid_api_key")))) {
    printf("[legia] chave recusada (%d)\n", st);
    free(resp);
    return -2;
  }
  if (st == 429) { printf("[legia] limite (429)\n"); free(resp); return -3; }
  if (st < 200 || st >= 300) { printf("[legia] servico respondeu %d\n", st); free(resp); return -1; }
  modeloTxt = malloc((size_t)n * LEGIA_TXT * 2 + 1024);
  if (modeloTxt && jsonValor(resp, s == LEGIA_GROQ ? "content" : "text", modeloTxt, (size_t)n * LEGIA_TXT * 2 + 1024)) {
    int k = lerArray(modeloTxt, saida, n);
    r = k == n ? 1 : 0;
    if (r == 0) printf("[legia] resposta com %d de %d falas\n", k, n);
  } else r = 0;
  free(modeloTxt);
  free(resp);
  return r;
}

// --- o fio -----------------------------------------------------------------------
static void *fio(void *u) {
  static char textos[LEGIA_LOTE][LEGIA_TXT], saida[LEGIA_LOTE][LEGIA_TXT];
  LegendaCue *frente = malloc(sizeof(LegendaCue) * LEGIA_FRENTE);
  int lote = LEGIA_LOTE, falhasSeguidas = 0;
  Uint32 esperarAte = 0;
  (void)u;
  for (;;) {
    int n = 0, i, s, r, nf = 0;
    double t;
    char chv[128];
    uint64_t hs[LEGIA_LOTE];
    pthread_mutex_lock(&M);
    if (!ativa) { char *g = montarLocked(1); fioVivo = 0; pthread_mutex_unlock(&M); gravarFora(g); break; }
    s = servico; t = tAgora;
    snprintf(chv, sizeof chv, "%s", chave[s]);
    // 1) o que o player pediu agora (fala na tela sem traducao)
    for (i = 0; i < nPed && n < lote; i++)
      if (achaLocked(pedH[i]) < 0) { snprintf(textos[n], LEGIA_TXT, "%s", pedTxt[i]); hs[n++] = pedH[i]; }
    nPed = 0;
    pthread_mutex_unlock(&M);
    if (SDL_GetTicks() < esperarAte || !frente) { SDL_Delay(250); continue; }
    // 2) as proximas falas a partir do ponto do video
    if (t >= 0.0) nf = legenda_cues_perto(t, 1, frente, LEGIA_FRENTE, NULL);
    pthread_mutex_lock(&M);
    for (i = 0; i < nf && n < lote; i++) {
      uint64_t h;
      int k, rep = 0;
      if (!frente[i].texto[0]) continue;
      h = hashTxt(frente[i].texto);
      if (achaLocked(h) >= 0) continue;
      if (!temLetra(frente[i].texto)) { guardarLocked(h, frente[i].texto); continue; }
      for (k = 0; k < n; k++) if (hs[k] == h) rep = 1;
      if (rep) continue;
      snprintf(textos[n], LEGIA_TXT, "%s", frente[i].texto);
      hs[n++] = h;
    }
    pthread_mutex_unlock(&M);
    if (!n) { SDL_Delay(300); continue; }
    if (!chv[0]) { avisar("Tradução da legenda: falta a chave da IA em Ajustes."); pthread_mutex_lock(&M); ativa = 0; pthread_mutex_unlock(&M); continue; }
    r = pedir(s, chv, textos, n, saida);
    if (r == 1) {
      falhasSeguidas = 0;
      pthread_mutex_lock(&M);
      for (i = 0; i < n; i++) guardarLocked(hs[i], saida[i][0] ? saida[i] : textos[i]);
      // As ultimas falas deste lote viram contexto do proximo.
      nAnteriores = 0;
      for (i = n > 4 ? n - 4 : 0; i < n; i++) snprintf(anteriores[nAnteriores++], LEGIA_TXT, "%s", textos[i]);
      prontasSessao += n;
      snprintf(estado, sizeof estado, "Traduzindo para português · %d falas prontas", prontasSessao);
      { char *g = montarLocked(0);
        pthread_mutex_unlock(&M);
        gravarFora(g); }
      if (lote < LEGIA_LOTE) lote *= 2;
      if (lote > LEGIA_LOTE) lote = LEGIA_LOTE;
    } else if (r == 0) {
      // O modelo devolveu outra quantidade: lote menor. Com uma fala so e
      // ainda assim ruim, ela fica no original (nao insiste para sempre).
      if (n == 1) { pthread_mutex_lock(&M); guardarLocked(hs[0], textos[0]); pthread_mutex_unlock(&M); }
      lote = lote > 1 ? lote / 2 : 1;
    } else if (r == -2) {
      avisar("Tradução da legenda: a chave da IA foi recusada. Confira em Ajustes.");
      pthread_mutex_lock(&M);
      snprintf(estado, sizeof estado, "Chave recusada pelo serviço");
      ativa = 0;
      pthread_mutex_unlock(&M);
    } else {
      falhasSeguidas++;
      if (r == -3) {
        avisar("Tradução da legenda: limite gratuito da IA atingido. Legenda original mantida.");
        pthread_mutex_lock(&M); snprintf(estado, sizeof estado, "Limite gratuito atingido, tentando de novo em 1 min"); pthread_mutex_unlock(&M);
        esperarAte = SDL_GetTicks() + 60000u;
      } else {
        if (falhasSeguidas == 2) avisar("Tradução da legenda: sem conexão com a IA. Legenda original mantida.");
        pthread_mutex_lock(&M); snprintf(estado, sizeof estado, "Sem conexão com a IA, tentando de novo"); pthread_mutex_unlock(&M);
        esperarAte = SDL_GetTicks() + (falhasSeguidas < 3 ? 5000u : 20000u);
      }
    }
  }
  free(frente);
  return NULL;
}

int legia_ligar(int s) {
  pthread_t th;
  legia_carregar();
  s = s == LEGIA_GROQ ? 1 : 0;
  if (!chave[s][0]) {
    avisar(s ? "Cadastre a chave do Groq em Ajustes > Idiomas e legendas."
             : "Cadastre a chave do Gemini em Ajustes > Idiomas e legendas.");
    return 0;
  }
  pthread_mutex_lock(&M);
  servico = s;
  ativa = 1;
  prontasSessao = 0;
  snprintf(estado, sizeof estado, "Traduzindo para português…");
  if (!fioVivo) {
    fioVivo = 1;
    if (pthread_create(&th, NULL, fio, NULL) == 0) pthread_detach(th);
    else { fioVivo = 0; ativa = 0; snprintf(estado, sizeof estado, "Não foi possível iniciar a tradução"); }
  }
  pthread_mutex_unlock(&M);
  return ativa;
}

void legia_desligar(void) {
  pthread_mutex_lock(&M);
  ativa = 0;
  nPed = 0;
  estado[0] = 0;
  pthread_mutex_unlock(&M);
}

int legia_ativa(void) {
  int a;
  pthread_mutex_lock(&M);
  a = ativa;
  pthread_mutex_unlock(&M);
  return a;
}

void legia_encerrar(void) {
  char *g;
  legia_desligar();
  pthread_mutex_lock(&M);
  tAgora = -1.0;
  g = montarLocked(1);
  pthread_mutex_unlock(&M);
  gravarFora(g);
}

void legia_contexto(const char *txt) {
  pthread_mutex_lock(&M);
  if (strcmp(contexto, txt ? txt : "")) nAnteriores = 0;
  snprintf(contexto, sizeof contexto, "%s", txt ? txt : "");
  pthread_mutex_unlock(&M);
}

void legia_instante(double t) {
  pthread_mutex_lock(&M);
  tAgora = t;
  pthread_mutex_unlock(&M);
}

int legia_trocar(char *texto, size_t tam) {
  uint64_t h;
  int i, r = 0;
  if (!texto || !texto[0]) return 0;
  h = hashTxt(texto);
  pthread_mutex_lock(&M);
  if (!ativa) { pthread_mutex_unlock(&M); return 0; }
  i = achaLocked(h);
  if (i >= 0) {
    if (strcmp(itens[i].txt, texto)) { snprintf(texto, tam, "%s", itens[i].txt); r = 1; }
  } else {
    int k, tem = 0;
    for (k = 0; k < nPed; k++) if (pedH[k] == h) tem = 1;
    if (!tem && nPed < LEGIA_PEDIDOS) {
      pedH[nPed] = h;
      snprintf(pedTxt[nPed], LEGIA_TXT, "%s", texto);
      nPed++;
    }
  }
  pthread_mutex_unlock(&M);
  return r;
}
