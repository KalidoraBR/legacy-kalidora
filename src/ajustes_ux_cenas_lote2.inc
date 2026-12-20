// CENAS PROPRIAS DAS OPCOES, lote 2 (as demais categorias): legendas, tela
// inicial, pagina do titulo, aparencia, esta TV, fontes, TV ao vivo e sobre.
// Incluido por ajustes_ux_cenas.inc depois do lote 1 (usa l1Video, l1Mix,
// l1Val, ajcSv*). Sem palavras: icones, numeros, siglas e marcas.

// --- apoio ---------------------------------------------------------------------------
// Uma fileira de escolhas em ladrilhos (a escolhida no acento, com o foco).
static void l2Ladrilhos(const char *const *ic, int n, int sel, float cy, float d) {
  int i;
  float passo = d + 28, x0 = 320 - (n - 1) * passo * 0.5f;
  for (i = 0; i < n; i++) {
    ajc_ladrilho(ic[i], x0 + i * passo, cy, d, i == sel, i == sel ? 1.0f : 0.45f);
    if (i == sel) ajc_foco(x0 + i * passo - d * 0.5f, cy - d * 0.5f, d, d, d * 0.28f, 0.5f + 0.5f * ajc_onda(2.2f));
  }
}
// Pontinhos de "qual das N".
static void l2Pontos(int n, int sel, float y) {
  int i;
  float x0 = 320 - (n - 1) * 9.0f;
  for (i = 0; i < n; i++) {
    if (i == sel) ajc_acento_ret(x0 + i * 18 - 8, y - 3, 16, 6, 3, 1);
    else ajc_bolinha(x0 + i * 18, y, 6, 1, 1, 1, 0.3f);
  }
}
// O valor da opcao num selo (so para numeros e siglas).
static void l2SeloValor(int op, float x, float y, float px) {
  char b[40];
  uxValorTexto(op, valor[op], b, sizeof b);
  if ((b[0] < '0' || b[0] > '9') && b[0] != '-' && b[0] != '+') return;   // palavras nao entram na cena
  ajcSelo(b, x, y, px, 1, 1);
}

// --- legendas ------------------------------------------------------------------------
static const float L2COR[6][3] = { { 1, 1, 1 }, { 1, 0.9f, 0.2f }, { 0.4f, 0.9f, 0.4f },
                                   { 0.4f, 0.7f, 1 }, { 1, 0.35f, 0.3f }, { 0.1f, 0.1f, 0.1f } };
static const int L2BORDA[6] = { 5, 0, 1, 2, 3, 4 };   // Cor da borda (Preto, Branco...) na tabela L2COR
// A legenda com borda colorida e negrito: a borda sao copias deslocadas.
static void l2Leg(float cx, float yb, float esc, float fundo, const float *c, float borda, const float *cb, float neg, float a) {
  static const float D[8][2] = { { -2, 0 }, { 2, 0 }, { 0, -2 }, { 0, 2 }, { -1.5f, -1.5f }, { 1.5f, 1.5f }, { -1.5f, 1.5f }, { 1.5f, -1.5f } };
  int i;
  ajc_legenda(cx, yb, esc, fundo, c[0], c[1], c[2], 0, a);
  if (borda > 0.01f) for (i = 0; i < 8; i++) ajc_legenda(cx + D[i][0], yb + D[i][1], esc, 0, cb[0], cb[1], cb[2], 0, a * borda);
  ajc_legenda(cx, yb, esc, 0, c[0], c[1], c[2], 0, a);
  if (neg > 0.01f) { ajc_legenda(cx + 1.2f, yb, esc, 0, c[0], c[1], c[2], 0, a * neg); ajc_legenda(cx - 1.2f, yb, esc, 0, c[0], c[1], c[2], 0, a * neg); }
}
static void l2Legenda(int op) {
  int seg = op == AJ_LEG2_FONTE || op == AJ_LEG2_OPACIDADE || op == AJ_LEG2_POSICAO || op == AJ_LEG2_ATRASO ||
            op == AJ_LEG2_NEGRITO || op == AJ_LEG2_COR_BORDA || op == AJ_LEG2_RESTAURAR;
  int c = l1Val(AJ_LEG1_COR, 5), cbI = L2BORDA[l1Val(AJ_LEG1_COR_BORDA, 5)], i;
  float esc = valor[AJ_LEG1_TAMANHO] >= 50 && valor[AJ_LEG1_TAMANHO] <= 300 ? valor[AJ_LEG1_TAMANHO] / 100.0f : 1.0f;
  float fundo = l1Val(AJ_LEG1_FUNDO, 4) * 0.25f, alfa = 1.0f - 0.25f * l1Val(AJ_LEG1_OPACIDADE, 3);
  float borda = l1Val(AJ_LEG1_BORDA, 2) ? 1.0f : 0.0f, neg = valor[AJ_LEG1_NEGRITO] == 0 ? 1.0f : 0.0f;
  float yb = 330 - l1Val(AJ_LEG1_POSICAO, 7) * 22.0f, f = ajc_fase(5.0f), o = ajc_onda(2.6f);
  const float *cor = L2COR[c], *cb = L2COR[cbI];
  if (esc > 1.6f) esc = 1.6f;
  ajc_video(0, 0, 640, 360, 0, 1);
  ajc_veu(0, 200, 640, 160, 0, 0.4f);
  switch (op) {
    case AJ_LEG1_TAMANHO: esc *= 0.85f + 0.3f * o; break;
    case AJ_LEG1_OPACIDADE: alfa = 0.25f + 0.75f * o; break;
    case AJ_LEG1_POSICAO: yb = 330 - 150 * o; break;
    case AJ_LEG2_OPACIDADE: alfa = 0.25f + 0.75f * o; break;
    case AJ_LEG1_FUNDO: fundo = 0.15f + 0.8f * o; break;
    case AJ_LEG1_BORDA: borda = 0.2f + 0.8f * o; break;
    case AJ_LEG1_NEGRITO: neg = ajcLig(op); break;
    case AJ_LEG2_NEGRITO: neg = o; break;
    case AJ_LEG1_COR_BORDA: case AJ_LEG2_COR_BORDA: if (borda < 0.5f) borda = 1; break;
    case AJ_LEG1_RESTAURAR: case AJ_LEG2_RESTAURAR: {   // o estilo mexido volta ao padrao
      static const float AM[3] = { 1, 0.9f, 0.2f }, BR[3] = { 1, 1, 1 };
      float t = ajcSvTr(f, 0.35f, 0.65f), mix[3];
      for (i = 0; i < 3; i++) mix[i] = l1Mix(AM[i], BR[i], t);
      if (!seg) l2Leg(320, l1Mix(200, 330, t), l1Mix(1.5f, 1.0f, t), l1Mix(0.9f, 0.45f, t), mix, 1, L2COR[5], 0, 1);
      else { ajc_legenda(320, 330, 1.0f, 0.45f, 1, 1, 1, 0, 0.6f); l2Leg(320, l1Mix(200, 90, t), l1Mix(1.3f, 0.9f, t), l1Mix(0.9f, 0.3f, t), mix, 0, L2COR[5], 0, 1); }
      ajc_ladrilho("aj_rotate-ccw-clock", 580, 50, 44, 1, 1);
      return; }
    default: break;
  }
  if (seg) {   // a principal embaixo, esmaecida; a segunda em cima, com a peca da opcao
    float y2 = op == AJ_LEG2_POSICAO ? 60 + 120 * o : 90;
    ajc_legenda(320, yb, esc, fundo, cor[0], cor[1], cor[2], borda, 0.5f);
    l2Leg(320, y2, 0.9f, 0.3f, L2COR[0], op == AJ_LEG2_COR_BORDA ? 1.0f : 0.0f, L2COR[L2BORDA[ajc_passo(1.2f, 6)]],
          op == AJ_LEG2_NEGRITO ? neg : 0, op == AJ_LEG2_OPACIDADE ? alfa : 1);
    ajc_foco(320 - 110, y2 - 34, 220, 34, 6, 0.4f + 0.6f * ajc_onda(2.0f));
    if (op == AJ_LEG2_POSICAO) ajc_icone("aj_arrow-up-down", 470, y2 - 16, 24, 0.9f);
  } else l2Leg(320, yb, esc, fundo, cor, borda, cb, neg, alfa);
  if (op == AJ_LEG1_COR || op == AJ_LEG1_COR_BORDA || op == AJ_LEG2_COR_BORDA) {   // a paleta, a escolhida em foco
    int sel = op == AJ_LEG1_COR ? c : op == AJ_LEG1_COR_BORDA ? l1Val(op, 5) : ajc_passo(1.2f, 6);
    ajc_vidro(400, 24, 220, 50, 16, 1);
    for (i = 0; i < 6; i++) {
      const float *k = L2COR[op == AJ_LEG1_COR ? i : L2BORDA[i]];
      ajc_bolinha(424 + i * 34, 49, 22, k[0], k[1], k[2], 1);
      if (i == sel) ajc_foco(413 + i * 34, 38, 22, 22, 11, 1);
    }
  }
  if (op == AJ_LEG1_NEGRITO || op == AJ_LEG2_NEGRITO || op == AJ_LEG1_BORDA) {   // a amostra grande ao lado
    ajc_vidro(470, 24, 140, 70, 16, 1);
    if (op == AJ_LEG1_BORDA) {
      static const float DD[8][2] = { { -2, 0 }, { 2, 0 }, { 0, -2 }, { 0, 2 }, { -2, -2 }, { 2, 2 }, { -2, 2 }, { 2, -2 } };
      int k;
      for (k = 0; k < 8; k++) ajcTextoVivoRGB("Aa", 32, 1, 512 + DD[k][0] * borda, 36 + DD[k][1] * borda, 0, 0, 0, borda);
    }
    ajcTextoVivo("Aa", 32, op == AJ_LEG1_BORDA ? 1 : neg > 0.5f, 512, 36, 1);
  }
  if (op == AJ_LEG1_FONTE || op == AJ_LEG2_FONTE) {
    ajc_vidro(470, 24, 140, 70, 16, 1);
    ajcTexto("Aa", 30 + 6 * o, 1, 510, 38, 1);
    ajc_icone("aj_type", 494, 59, 18, 0.7f);
  }
  if (op == AJ_LEG1_POSICAO) ajc_icone("aj_arrow-up-down", 470, yb - 18, 24, 0.9f);
  if (op == AJ_LEG1_ATRASO || op == AJ_LEG2_ATRASO) {   // a fala e a legenda na linha do tempo
    float d = valor[op] / 3000.0f * 120.0f, py = seg ? 140 : 24;
    ajc_vidro(40, py, 300, 80, 16, 1);
    ajc_icone("aj_audio-lines", 64, py + 26, 18, 0.9f);
    ajc_ret(90, py + 20, 90, 12, 6, 1, 1, 1, 0.6f);
    ajc_icone("aj_captions", 64, py + 56, 18, 0.9f);
    ajc_acento_ret(90 + d, py + 50, 90, 12, 6, 1);
    l2SeloValor(op, 220, py + 46, 12);
  }
  if (op == AJ_LEG1_OPACIDADE || op == AJ_LEG1_TAMANHO) l2SeloValor(op, 560, 30, 13);
  if (op == AJ_LEG1_NEGRITO) ajcChaveCanto(ajcLig(op));
}
static void l2LegMostrar(int op) {   // so os meus idiomas x todas as faixas no menu de legendas
  static const char *L[5] = { "PT", "EN", "ES", "FR", "JA" };
  int todas = l1Val(op, 1), i;
  l1Video(30, 30, 580, 300, 1);
  ajc_vidro(370, 50, 220, 250, 18, 1);
  ajc_icone("aj_captions", 400, 76, 20, 0.9f);
  for (i = 0; i < 5; i++) {
    float y = 100 + i * 38;
    if (i >= 2 && !todas) continue;
    ajc_neutro(386, y, 188, 30, 10, 1);
    ajcSelo(L[i], 398, y + 6, 11, i == 0, 1);
    ajc_barra(440, y + 12, 100, 0.5f);
  }
  ajc_foco(386, 100, 188, 30, 10, 1);
  if (!todas) ajc_icone("aj_eye-off", 480, 230, 26, 0.5f);
}
static void l2Ia(int op) {   // a legenda em ingles traduzida pela IA na hora
  float f = ajc_fase(5.0f), vira = ajcSvTr(f, 0.35f, 0.55f), k = op == AJ_IA_AUTO ? ajcLig(op) : 1.0f;
  ajc_video(0, 0, 640, 360, 0, 1);
  ajc_veu(0, 200, 640, 160, 0, 0.4f);
  if (op == AJ_IA_CHAVE) {
    ajc_vidro(40, 30, 300, 120, 18, 1);
    ajc_ladrilho("aj_key-round", 80, 70, 40, 1, 1);
    ajcSvCampo(110, 54, 210, 1, 1);
    ajcSvPontos(130, 71, 9, ajcSvTr(f, 0.02f, 0.3f), 1);
    ajc_barras(60, 110, 240, 2, 0.5f);
  } else if (op == AJ_IA_SERVICO) {
    static const char *IC[2] = { "aj_sparkles", "aj_zap" };
    int i, v = l1Val(op, 1);
    for (i = 0; i < 2; i++) {
      ajc_ladrilho(IC[i], 230 + i * 180, 90, 64, i == v, i == v ? 1.0f : 0.45f);
      if (i == v) ajc_foco(198 + i * 180, 58, 64, 64, 18, 0.5f + 0.5f * ajc_onda(2.2f));
    }
  }
  if (k > 0.5f) {
    ajc_legenda(320, 330, 1.0f, 0.45f, 1, 1, 1, 0, 1 - vira);
    ajc_legenda(320, 330, 0.95f, 0.45f, 1, 1, 1, 0, vira);
    ajcSelo(vira > 0.5f ? "PT" : "EN", 480, 260, 13, vira, 1);
    if (vira > 0.01f && vira < 0.99f) ajc_ladrilho("aj_sparkles", 320, 200, 50, 1, 1);
  } else { ajc_legenda(320, 330, 1.0f, 0.45f, 1, 1, 1, 0, 1); ajcSelo("EN", 480, 260, 13, 0, 1); }
  if (op == AJ_IA_AUTO) ajcChaveCanto(k);
}
static void l2Ass(int op) {   // ASS com estilo: cor, lugar e contorno do arquivo; desligado, a legenda comum
  float k = ajcLig(op);
  ajc_video(0, 0, 640, 360, 0, 1);
  ajc_veu(0, 200, 640, 160, 0, 0.4f);
  if (k > 0.5f) {
    static const float AM[3] = { 1, 0.85f, 0.3f }, RX[3] = { 0.75f, 0.55f, 1 }, PR[3] = { 0.1f, 0.1f, 0.1f };
    l2Leg(200, 90, 0.8f, 0, AM, 1, PR, 1, 1);
    l2Leg(420, 330, 1.0f, 0, RX, 1, PR, 0, 1);
    ajcSelo("ASS", 40, 30, 13, 1, 1);
  } else { ajc_legenda(320, 330, 1.0f, 0.45f, 1, 1, 1, 0, 1); ajc_legenda(320, 270, 1.0f, 0.45f, 1, 1, 1, 0, 0.8f); }
  ajcChaveCanto(k);
}

// --- tela inicial: o destaque ----------------------------------------------------------
typedef struct { float genero, ano, dur, notas, sin, sinEsc, logoEsc, heroEsc, selos, pasta; int linhas, foco; } L2Hero;
static L2Hero l2HeroPadrao(void) {
  static const int LS[5] = { 3, 4, 5, 6, 8 };
  L2Hero h;
  memset(&h, 0, sizeof h);
  h.genero = valor[AJ_HERO_GENERO] == 0; h.ano = valor[AJ_HERO_ANO] == 0; h.dur = valor[AJ_HERO_DURACAO] == 0;
  h.notas = valor[AJ_HERO_NOTAS] == 0; h.sin = valor[AJ_HERO_SINOPSE] == 0;
  h.sinEsc = 1.0f + 0.2f * l1Val(AJ_HERO_SINOPSE_TAM, 2);
  h.logoEsc = 0.8f + 0.1f * l1Val(AJ_LOGO_TAMANHO, 12);
  h.heroEsc = 1.0f + 0.12f * l1Val(AJ_HERO_TAMANHO, 2);
  h.selos = valor[AJ_SELOS_STREAMING] == 0;
  h.linhas = LS[l1Val(AJ_HERO_SIN_LINHAS, 4)];
  return h;
}
static void l2Hero(const L2Hero *h) {
  float H = 200 * h->heroEsc, lw = 150 * (h->logoEsc > 1.6f ? 1.6f : h->logoEsc), lh = lw * 0.28f;
  float y = 36, x = 40, mx;
  int i;
  ajc_video(0, 0, 640, H + 60, 0, 1);
  ajc_veu(0, 0, 360, H + 60, 3, 0.85f);
  ajc_veu(0, H - 20, 640, 80, 0, 0.9f);
  ajc_ret(x, y, lw, lh, 8, 1, 1, 1, 0.92f);
  if (h->foco == 6) ajc_foco(x - 6, y - 6, lw + 12, lh + 12, 10, 0.5f + 0.5f * ajc_onda(2.2f));
  y += lh + 14; mx = x;
  if (h->genero > 0.01f) { ajc_barra(mx, y + 6, 60, 0.75f * h->genero); if (h->foco == 1) ajc_foco(mx - 6, y - 2, 72, 22, 8, 1); mx += 70 * h->genero; }
  if (h->ano > 0.01f) { float w = ajcSelo("2024", mx, y, 11, 0, h->ano); if (h->foco == 2) ajc_foco(mx - 4, y - 4, w + 8, 30, 10, 1); mx += (w + 8) * h->ano; }
  if (h->dur > 0.01f) { float w = ajcSelo("2h 04", mx, y, 11, 0, h->dur); if (h->foco == 3) ajc_foco(mx - 4, y - 4, w + 8, 30, 10, 1); mx += (w + 8) * h->dur; }
  if (h->selos > 0.01f) { float r, g, b; ajc_matiz(4, &r, &g, &b); ajc_ret(mx, y + 1, 30, 20, 5, r, g, b, h->selos);
    if (h->foco == 7) ajc_foco(mx - 4, y - 3, 38, 28, 8, 1); }
  y += 30;
  if (h->notas > 0.01f) { float w = ajcSelo("IMDb", x, y, 11, 1, h->notas); ajcTexto("7,5", 12, 1, x + w + 6, y + 3, h->notas);
    if (h->foco == 4) ajc_foco(x - 4, y - 4, w + 46, 30, 10, 1); y += 30 * h->notas; }
  if (h->pasta > 0.01f) { ajc_icone("aj_folders", x + 10, y + 10, 16, h->pasta); ajc_barra(x + 26, y + 6, 90, 0.6f * h->pasta);
    if (h->foco == 9) ajc_foco(x - 4, y - 4, 130, 28, 10, 1); y += 28 * h->pasta; }
  if (h->sin > 0.01f) {
    float lh2 = 6 * h->sinEsc, gap = 13 * h->sinEsc, y0 = y + 4, larg = 0.85f + 0.15f * h->sinEsc;
    for (i = 0; i < h->linhas; i++) ajc_ret(x, y0 + i * gap, (i == h->linhas - 1 ? 140 : 230) * larg, lh2, lh2 * 0.5f, 1, 1, 1, 0.5f * h->sin);
    if (h->foco == 5) ajc_foco(x - 6, y0 - 6, 250 * larg + 12, h->linhas * gap + 6, 10, 0.5f + 0.5f * ajc_onda(2.2f));
  }
  for (i = 0; i < 6; i++) ajc_cartaz(40 + i * 102, H + 40, 92, 130, i + 1, 1);
  if (h->foco == 8) ajc_foco(2, 2, 636, H + 30, 12, 0.5f + 0.5f * ajc_onda(2.2f));
}
static void l2HeroOp(int op) {
  L2Hero h = l2HeroPadrao();
  float k = ajcLig(op), o = ajc_onda(3.0f);
  int chave = 1;
  switch (op) {
    case AJ_HERO_GENERO: h.genero = k; h.foco = 1; break;
    case AJ_HERO_ANO: h.ano = k; h.foco = 2; break;
    case AJ_HERO_DURACAO: h.dur = k; h.foco = 3; break;
    case AJ_HERO_NOTAS: h.notas = k; h.foco = 4; break;
    case AJ_HERO_SINOPSE: h.sin = k; h.foco = 5; break;
    case AJ_SELOS_STREAMING: h.selos = k; h.foco = 7; break;
    case AJ_HERO_PASTA_DETALHES: h.pasta = k; h.foco = 9; break;
    case AJ_HERO_EXPANDIDO: h.heroEsc = l1Mix(1.0f, 1.45f, k); h.foco = 8; break;
    case AJ_HERO_SINOPSE_TAM: case AJ_HERO_SIN_LINHAS: h.foco = 5; h.sin = 1; chave = 0; break;
    case AJ_HERO_TAMANHO: h.foco = 8; chave = 0; h.heroEsc *= 0.97f + 0.03f * o; break;
    case AJ_LOGO_TAMANHO: h.foco = 6; chave = 0; break;
    default: break;
  }
  l2Hero(&h);
  if (chave) ajcChaveCanto(k);
  else l2SeloValor(op, 540, 24, 13);
}
// Sinopse e logo nas outras telas: a tela (titulo, pausa, descanso, player) e a
// peca no tamanho escolhido.
static void l2SinTela(int op) {
  static const int LS[5] = { 3, 4, 5, 6, 8 };
  int linhas = op == AJ_SIN_DETALHE_LINHAS ? LS[l1Val(op, 4)] : 4, i;
  float esc = op == AJ_SIN_DETALHE_LINHAS ? 1.0f : 1.0f + 0.22f * l1Val(op, 2), larg = 0.9f + 0.1f * esc;
  const char *ic = op == AJ_SIN_PAUSA_TAM ? "aj_pause" : op == AJ_SIN_DESCANSO_TAM ? "aj_moon" : "aj_film";
  if (op == AJ_SIN_PAUSA_TAM) { ajc_video(0, 0, 640, 360, 0, 1); ajc_ret(0, 0, 640, 360, 0, 0, 0, 0, 0.5f); ajc_vidro(30, 60, 360, 240, 18, 1); }
  else if (op == AJ_SIN_DESCANSO_TAM) { ajc_cartaz(0, 0, 640, 360, 6, 1); ajc_ret(0, 0, 640, 360, 0, 0, 0, 0, 0.55f); }
  else { ajc_cartaz(260, 0, 380, 360, 3, 1); ajc_veu(0, 0, 640, 360, 3, 0.85f); }
  ajc_ret(50, 80, 160, 36, 8, 1, 1, 1, 0.9f);
  for (i = 0; i < linhas; i++) ajc_ret(50, 136 + i * 14 * esc, (i == linhas - 1 ? 150 : 300) * larg, 6.5f * esc, 3 * esc, 1, 1, 1, 0.55f);
  ajc_foco(42, 128, 300 * larg + 16, linhas * 14 * esc + 10, 10, 0.5f + 0.5f * ajc_onda(2.2f));
  ajc_ladrilho(ic, 590, 40, 44, 1, 1);
  l2SeloValor(op, 470, 26, 13);
}
static void l2LogoTela(int op) {
  float esc = 0.8f + 0.1f * l1Val(op, 12), w = 150 * esc, h = w * 0.3f;
  if (op == AJ_LOGO_TAM_PLAYER) { l1Video(0, 0, 640, 360, 1); ajc_progresso(40, 318, 560, 0.4f, 1); }
  else { ajc_cartaz(240, 0, 400, 360, 3, 1); ajc_veu(0, 0, 640, 360, 3, 0.85f); ajc_barras(50, 90 + h + 30, 260, 4, 1); }
  ajc_ret(50, 70, w, h, 8, 1, 1, 1, 0.92f);
  ajc_foco(44, 64, w + 12, h + 12, 10, 0.5f + 0.5f * ajc_onda(2.2f));
  ajc_ladrilho(op == AJ_LOGO_TAM_PLAYER ? "aj_play" : "aj_film", 590, 40, 44, 1, 1);
  l2SeloValor(op, 470, 26, 13);
}

// --- tela inicial: fileiras, colecoes, Dinamica ---------------------------------------
static void l2Abas(int op) {   // o estilo das abas do topo da home
  int v = l1Val(op, 4), i;
  ajc_ret(0, 0, 640, 360, 0, 0.05f, 0.05f, 0.06f, 1);
  for (i = 0; i < 4; i++) ajc_cartaz(40 + i * 150, 200, 136, 130, i + 2, 1);
  switch (v) {
    case 0: for (i = 0; i < 4; i++) { ajc_neutro(40 + i * 110, 60, 96, 34, 17, 1); ajc_barra(58 + i * 110, 74, 60, 0.7f); }
            ajc_foco(40, 60, 96, 34, 17, 1); break;
    case 1: ajc_neutro(40, 60, 200, 36, 12, 1); ajc_barra(56, 75, 120, 0.8f); ajc_icone("aj_chevrons-down", 220, 78, 16, 0.9f);
            ajc_vidro(40, 102, 200, 90, 12, 0.9f); ajc_barras(56, 118, 150, 3, 1); break;
    case 2: ajc_neutro(170, 50, 300, 40, 20, 1); for (i = 0; i < 3; i++) ajc_barra(196 + i * 90, 66, 60, i == 1 ? 0.95f : 0.45f);
            ajc_acento_ret(286, 82, 60, 4, 2, 1); break;
    case 3: for (i = 0; i < 4; i++) ajc_bolinha(290 + i * 20, 170, 8, 1, 1, 1, i == 0 ? 1.0f : 0.3f);
            ajc_ret(40, 64, 200, 12, 6, 1, 1, 1, 0.9f); ajc_icone("aj_chevron-right", 610, 120, 22, 0.6f); break;
    default: ajc_ret(0, 0, 640, 44, 0, 0.1f, 0.1f, 0.12f, 1); for (i = 0; i < 4; i++) ajc_barra(40 + i * 100, 18, 70, i == 0 ? 0.95f : 0.45f);
             ajc_acento_ret(40, 38, 70, 3, 1.5f, 1); break;
  }
  l2Pontos(5, v, 348);
}
static void l2Amigos(int op) {   // os estilos da fileira de amigos
  int v = l1Val(op, 5), i;
  switch (v) {
    case 1: ajc_cartaz(40, 50, 360, 220, 4, 1); ajc_bolinha(70, 80, 14, 1, 0.3f, 0.3f, 0.6f + 0.4f * ajc_onda(1.2f));
            ajcSvAvatar(80, 240, 44, 1, 1); for (i = 0; i < 2; i++) ajc_cartaz(420, 50 + i * 115, 180, 105, i + 6, 1);
            ajc_foco(40, 50, 360, 220, 10, 1); break;
    case 2: for (i = 0; i < 5; i++) { ajcSvAvatar(80 + i * 120, 90, 72, i, 1);
              gfx_anel(ajc_r(80 + i * 120 - 40, 50, 80, 80), 0.5f, ajc_px(3), C.ar, C.ag, C.ab, C.a);
              ajc_cartaz(40 + i * 120, 150, 80, 120, i + 2, 1); } break;
    case 3: for (i = 0; i < 7; i++) { ajcSvAvatar(60 + i * 80, 160, 52, i, 1); ajc_bolinha(80 + i * 80, 180, 12, 0.3f, 0.9f, 0.4f, i % 2 ? 1.0f : 0.0f); } break;
    default: for (i = 0; i < 3; i++) { ajc_neutro(30 + i * 200, 60, 186, 240, 16, 1); ajc_cartaz(42 + i * 200, 72, 162, 120, i + 3, 1);
               ajcSvAvatar(62 + i * 200, 222, 34, i, 1); ajc_barra(86 + i * 200, 216, 90, 0.7f); ajc_barra(42 + i * 200, 250, 130, 0.4f); }
             ajc_foco(30, 60, 186, 240, 16, 1); break;
  }
  l2Pontos(6, v, 340);
}
static void l2Colecao(int op) {   // como a pasta de colecao abre: grade, linha do tempo, ranking...
  int v = l1Val(op, 7), auto0 = v == 0, i, j;
  char n[4];
  if (auto0) v = 1 + ajc_passo(1.6f, 7);   // automatico: cada pasta no jeito que combina
  switch (v) {
    case 2: ajc_ret(40, 210, 560, 3, 1.5f, 1, 1, 1, 0.3f);
            for (i = 0; i < 5; i++) { ajc_cartaz(50 + i * 112, 60, 96, 130, i + 1, 1); ajc_bolinha(98 + i * 112, 211, 12, C.ar, C.ag, C.ab, 1); } break;
    case 3: for (i = 0; i < 4; i++) { snprintf(n, sizeof n, "%d", i + 1); ajcTexto(n, 60, 1, 40 + i * 150, 120, 0.35f);
              ajc_cartaz(80 + i * 150, 80, 90, 135, i + 1, 1); } break;
    case 4: for (i = 0; i < 4; i++) { ajc_cartaz(40 + i * 150, 90, 110, 160, i + 1, 1); if (i < 3) ajc_icone("aj_chevron-right", 165 + i * 150, 170, 18, 0.6f); } break;
    case 5: { static const char *D[3] = { "80", "90", "00" };
              for (i = 0; i < 3; i++) { ajcSelo(D[i], 40, 70 + i * 96, 14, i == 0, 1);
                for (j = 0; j < 5; j++) ajc_cartaz(110 + j * 100, 40 + i * 96, 88, 84, i * 5 + j, 1); } } break;
    case 6: { static const float HH[6] = { 150, 100, 130, 110, 160, 90 };
              for (i = 0; i < 6; i++) { ajc_cartaz(30 + i * 100, 24, 92, HH[i], i, 1); ajc_cartaz(30 + i * 100, 34 + HH[i], 92, 280 - HH[i], i + 6, 1); } } break;
    case 7: ajc_cartaz(30, 40, 360, 280, 3, 1); for (i = 0; i < 4; i++) ajc_cartaz(410 + (i % 2) * 105, 40 + (i / 2) * 145, 95, 135, i + 4, 1); break;
    default: for (i = 0; i < 12; i++) ajc_cartaz(40 + (i % 6) * 95, 40 + (i / 6) * 145, 85, 130, i, 1); break;
  }
  l2Pontos(8, auto0 ? 0 : v, 345);
  if (auto0) ajc_ladrilho("aj_wand", 600, 30, 36, 1, 1);
}
static void l2Curadoria(void) {   // o endereco da curadoria vira fileiras prontas na home
  float f = ajc_fase(6.0f), dig = ajcSvTr(f, 0.05f, 0.35f);
  int i, j;
  ajc_painel(30, 30, 580, 70, 18, 0.9f);
  ajc_icone("aj_link", 60, 65, 18, 0.8f);
  ajcSvCampo(80, 48, 500, 1, 1);
  ajcSvDigita("https://10.0.0.9/curadoria.json", 100, 57, 14, dig, 1);
  for (i = 0; i < 2; i++) {
    float y = 130 + i * 112, a = ajcSvTr(f, 0.45f + i * 0.1f, 0.65f + i * 0.1f);
    ajc_barra(40, y, 130, 0.8f * a);
    for (j = 0; j < 6; j++) ajc_cartaz(40 + j * 96, y + 14, 86, 88, i * 6 + j, a);
  }
}
static void l2Srv(int op) {   // as fileiras do Jellyfin na home
  float k = ajcLig(op);
  int i;
  for (i = 0; i < 6; i++) ajc_cartaz(40 + i * 96, 30, 86, 120, i, 1);
  ajc_ladrilho("aj_server", 54, 186, 28, 1, k);
  ajc_barra(76, 180, 120, 0.8f * k);
  for (i = 0; i < 6; i++) ajc_cartaz(40 + i * 96, 208, 86, 120, i + 6, k);
  if (k < 0.5f) ajc_icone("aj_eye-off", 320, 268, 30, 0.5f);
  ajcChaveCanto(k);
}
// Fundo da Dinamica: quatro telas (Cinza, Cor, Imersivo, Cinza escuro) como o Fundo.
static void l2FundoDinTela(int m, float x, float y, float w, float h) {
  float r, g, b;
  int i;
  if (m == 1) { ajc_matiz(l1Val(AJ_FUNDO_DIN_COR, 16), &r, &g, &b); ajc_ret(x, y, w, h, 8, r * 0.45f, g * 0.45f, b * 0.45f, 1); }
  else if (m == 2) { ajc_ret(x, y, w, h, 8, 0.12f, 0.08f, 0.1f, 1);
                     ajc_luz(x, y, w, h, 8, w * (0.3f + 0.4f * ajc_onda(6.0f)), h * 0.3f, w * 0.8f, 0.8f, 0.4f, 0.3f, 0.5f); }
  else if (m == 3) ajc_ret(x, y, w, h, 8, 0.04f, 0.04f, 0.045f, 1);
  else ajc_ret(x, y, w, h, 8, 0.17f, 0.17f, 0.19f, 1);
  ajc_cartaz(x + w * 0.5f, y + 6, w * 0.5f - 6, h * 0.55f, 2, 0.8f);
  ajc_ret(x + 8, y + h * 0.2f, w * 0.3f, h * 0.08f, 3, 1, 1, 1, 0.8f);
  for (i = 0; i < 4; i++) ajc_cartaz(x + 8 + i * (w - 16) / 4, y + h * 0.66f, (w - 16) / 4 - 4, h * 0.28f, i + 3, 0.9f);
}
static void l2FundoDin(int op) {
  int atual = l1Val(AJ_FUNDO_DIN, 3), i;
  if (op == AJ_FUNDO_DIN_COR) {   // a cor escolhida em tela grande e a paleta
    ajc_tv(120, 30, 400, 225, 1);
    l2FundoDinTela(1, 126, 36, 388, 213);
    for (i = 0; i < 17; i++) {
      float r, g, b;
      ajc_matiz(i, &r, &g, &b);
      ajc_bolinha(48 + i * 32.5f, 310, 22, r * 0.8f, g * 0.8f, b * 0.8f, 1);
      if (i == l1Val(op, 16)) ajc_foco(37 + i * 32.5f, 299, 22, 22, 11, 1);
    }
    return;
  }
  for (i = 0; i < 4; i++) {
    float x = 22 + i * 152, y = 100, w = 140, h = 79;
    ajc_tv(x, y, w, h, 1);
    l2FundoDinTela(i, x + 4, y + 4, w - 8, h - 8);
    if (i == atual) ajc_foco(x, y, w, h, 12, 1);
    ajc_ret(x + w * 0.5f - 26, y + h + 30, 52, 6, 3, 1, 1, 1, i == atual ? 0 : 0.3f);
    if (i == atual) ajc_acento_ret(x + w * 0.5f - 26, y + h + 30, 52, 6, 3, 1);
  }
}

// --- pagina do titulo e cartazes ----------------------------------------------------------
static void l2Episodios(int op) {
  int i;
  ajc_cartaz(0, 0, 640, 140, 3, 0.6f);
  ajc_veu(0, 0, 640, 140, 0, 0.8f);
  if (op == AJ_EP_ESTILO && l1Val(op, 1) == 0) {   // Destaque: um episodio grande com a sinopse ao lado
    ajc_cartaz(40, 120, 300, 170, 4, 1); ajc_foco(40, 120, 300, 170, 10, 1);
    ajc_barra(360, 140, 180, 0.9f); ajc_barras(360, 166, 240, 4, 1);
    for (i = 0; i < 4; i++) ajc_cartaz(40 + i * 150, 304, 140, 50, i + 5, 0.6f);
    l2Pontos(2, 0, 20);
    return;
  }
  { float esc = op == AJ_EP_TAMANHO ? 0.8f + 0.2f * l1Val(op, 2) : 1.0f, w = 170 * esc, h = w * 9 / 16;
    int nota = op == AJ_NT_EP ? l1Val(op, 4) : 0;
    for (i = 0; i < 4; i++) {
      float x = 40 + i * (w + 16);
      if (x > 640) break;
      ajc_cartaz(x, 140, w, h, i + 4, 1);
      ajc_barra(x, 150 + h, w * 0.7f, 0.8f); ajc_barra(x, 166 + h, w * 0.5f, 0.4f);
      if (op == AJ_NT_EP && nota != 4) { float sw = ajcSelo(nota == 2 ? "TMDB" : "IMDb", x + 6, 146, 10, 1, 1); if (nota == 3) ajcSelo("TMDB", x + 12 + sw, 146, 10, 0, 1); }
      if (i == 0) ajc_foco(x, 140, w, h, 8, 1);
    }
    if (op == AJ_EP_ESTILO) l2Pontos(2, 1, 20);
    if (op == AJ_EP_TAMANHO) l2SeloValor(op, 540, 300, 13);
    if (op == AJ_NT_EP && nota == 4) ajc_icone("aj_eye-off", 600, 40, 22, 0.7f); }
}
static void l2NtOrdem(void) {   // as notas trocam de lugar na linha do titulo
  static const char *N[3] = { "IMDb", "TMDB", "MAL" };
  float f = ajc_fase(6.0f), t = ajcSvTr(f, 0.3f, 0.6f) * (1 - ajcSvTr(f, 0.8f, 0.95f));
  int i;
  ajc_cartaz(240, 0, 400, 360, 3, 1); ajc_veu(0, 0, 640, 360, 3, 0.85f);
  ajc_ret(50, 80, 170, 40, 8, 1, 1, 1, 0.9f);
  for (i = 0; i < 3; i++) {
    int p = i == 0 ? 1 : i == 1 ? 0 : 2;
    float x = l1Mix(50 + i * 90, 50 + p * 90, t), w = ajcSelo(N[i], x, 150, 13, i == 0, 1);
    if (i == 0) ajc_foco(x - 4, 146, w + 8, 32, 10, 1);
  }
  ajc_barras(50, 200, 300, 4, 1);
  ajc_icone("aj_list-ordered", 590, 40, 24, 0.8f);
}
static void l2Mural(int op) {   // o Mural com ou sem o nome embaixo de cada cartaz
  float k = ajcLig(op);
  int i;
  for (i = 0; i < 10; i++) {
    float x = 30 + (i % 5) * 120, y = 30 + (i / 5) * 160;
    ajc_cartaz(x, y, 104, 140 - 24 * k, i, 1);
    ajc_barra(x + 4, y + 124, 80, 0.75f * k);
  }
  ajc_foco(30, 30, 104, 140 - 24 * k, 8, 1);
  ajcChaveCanto(k);
}
static void l2MenuCartaz(int op) {   // segurar OK: o menu com a ficha do titulo (ligado) ou so as acoes
  float k = ajcLig(op), f = ajc_fase(5.0f), ab = ajcSvTr(f, 0.2f, 0.4f) * (1 - ajcSvTr(f, 0.85f, 0.95f));
  int i;
  for (i = 0; i < 5; i++) ajc_cartaz(30 + i * 120, 60, 104, 150, i, i == 1 ? 1.0f : 1 - 0.5f * ab);
  ajc_foco(150, 60, 104, 150, 8, 1 - ab);
  ajc_ret(0, 0, 640, 360, 0, 0, 0, 0, 0.5f * ab);
  if (k > 0.5f) {
    ajc_vidro(120, 50, 400, 260, 18, ab);
    ajc_cartaz(140, 70, 130, 190, 1, ab); ajc_barra(290, 80, 160, 0.9f * ab); ajc_barras(290, 104, 200, 3, ab);
    ajcSelo("IMDb", 290, 150, 11, 1, ab);
    for (i = 0; i < 3; i++) { ajc_neutro(290, 196 + i * 34, 200, 28, 14, ab); ajc_barra(306, 207 + i * 34, 90, 0.7f * ab); }
  } else {
    ajc_vidro(200, 70, 240, 220, 18, ab);
    for (i = 0; i < 3; i++) { ajc_neutro(220, 90 + i * 64, 200, 48, 14, ab); ajc_barra(240, 110 + i * 64, 110, 0.7f * ab); }
  }
  ajcChaveCanto(k);
}

// --- aparencia ---------------------------------------------------------------------------
static void l2TituloFil(int op) {   // os quatro estilos do nome das fileiras
  int v = l1Val(op, 3), i, j;
  for (i = 0; i < 4; i++) {
    float y = 20 + i * 84, a = i == v ? 1.0f : 0.4f;
    switch (i) {
      case 0: ajc_barra(40, y + 6, 120, 0.85f * a); break;
      case 1: ajc_neutro(32, y, 150, 22, 11, a); ajc_barra(46, y + 8, 110, 0.85f * a); break;
      case 2: ajc_barra(40, y, 50, 0.4f * a); ajc_ret(40, y + 8, 170, 9, 4.5f, 1, 1, 1, 0.9f * a); break;
      default: ajc_bolinha(46, y + 9, 10, C.ar, C.ag, C.ab, a); ajc_barra(58, y + 6, 120, 0.85f * a); break;
    }
    for (j = 0; j < 7; j++) ajc_cartaz(40 + j * 86, y + 28, 78, 46, i * 7 + j, a);
    if (i == v) ajc_foco(26, y - 6, 600, 84, 10, 0.5f + 0.5f * ajc_onda(2.2f));
  }
}
static void l2Escala(int op) {   // texto e componentes juntos (85% a 130%); espaco entre as fileiras
  float e = op == AJ_ESCALA_TEXTO ? 0.85f + 0.09f * l1Val(op, 5) : 1.0f;
  float esp = op == AJ_DET_ESPACO ? 10 + 14 * l1Val(op, 2) : 20;
  int i, j;
  for (i = 0; i < 3; i++) {
    float y = 20 + i * ((18 + 78) * e + esp + 10);
    ajc_ret(40, y, 140 * e, 9 * e, 4.5f * e, 1, 1, 1, 0.85f);
    for (j = 0; j < 7; j++) ajc_cartaz(40 + j * 92 * e, y + 18 * e, 84 * e, 78 * e, i * 7 + j, 1);
    if (op == AJ_DET_ESPACO && i < 2) ajc_acento_ret(612, y + 96 * e + 2, 4, esp + 6, 2, 0.8f);
  }
  ajc_foco(40, 20 + 18 * e, 84 * e, 78 * e, 8, 1);
  l2SeloValor(op, 520, 322, 13);
}
static void l2ArteTom(int op) {   // vivido x claro: a mesma arte com a cor cheia ou clareada
  int v = l1Val(op, 1), i;
  for (i = 0; i < 2; i++) {
    float x = 40 + i * 300;
    ajc_cartaz(x, 70, 260, 180, 2, 1);
    if (i == 1) ajc_ret(x, 70, 260, 180, 10, 1, 1, 1, 0.22f);
    else ajc_luz(x, 70, 260, 180, 10, 80, 40, 200, 1, 0.5f, 0.2f, 0.35f);
    if (i == v) ajc_foco(x, 70, 260, 180, 10, 1);
  }
  l2Pontos(2, v, 300);
}
static void l2Palco(int op) {   // o fundo do Palco nos sete jeitos
  int v = l1Val(op, 6), i;
  switch (v) {
    case 0: ajc_ret(0, 0, 640, 360, 0, 0.04f, 0.04f, 0.05f, 1); ajc_cartaz(140, 0, 500, 220, 2, 1); ajc_veu(0, 0, 640, 220, 3, 0.8f); break;
    case 1: ajc_video(0, 0, 640, 360, 0, 1); break;
    case 2: ajc_cartaz(0, 0, 640, 360, 2, 1); break;
    case 3: ajc_ret(0, 0, 640, 360, 0, 0, 0, 0, 1); break;
    case 4: ajc_ret(0, 0, 640, 360, 0, 0.1f, 0.06f, 0.08f, 1); ajc_luz(0, 0, 640, 360, 0, 320, 120, 380, 0.85f, 0.4f, 0.3f, 0.55f); break;
    case 5: for (i = 0; i < 3; i++) ajc_cartaz(-20 + i * 225, 0, i == 1 ? 240 : 200, 200, i + 1, 1); break;
    default: ajc_cartaz(0, 0, 640, 360, 4, 1); ajc_ret(120, 50, 400, 130, 12, 1, 1, 1, 0.85f); break;
  }
  if (v != 3) ajc_ret(0, 220, 640, 140, 0, 0, 0, 0, 0.5f);
  if (v != 6) ajc_ret(220, 90, 200, 50, 10, 1, 1, 1, 0.9f);
  for (i = 0; i < 5; i++) ajc_cartaz(40 + i * 116, 240, 104, 100, i + 5, 1);
  ajc_foco(156, 240, 104, 100, 8, 1);
  l2Pontos(7, v, 228);
}
static void l2Degrade(int op) {   // degrade em faixas (desligado) x liso (forte / automatico)
  int v = l1Val(op, 2), i;
  if (v == 2) for (i = 0; i < 12; i++) ajc_ret(40 + i * 46.6f, 60, 47, 200, 0, 0.05f + i * 0.02f, 0.06f + i * 0.015f, 0.12f + i * 0.03f, 1);
  else { ajc_ret(40, 60, 560, 200, 0, 0.05f, 0.06f, 0.12f, 1); ajc_luz(40, 60, 560, 200, 0, 560, 100, 560, 0.27f, 0.23f, 0.48f, 1.0f); }
  ajc_ladrilho(v == 0 ? "aj_wand" : v == 1 ? "aj_droplet" : "aj_x", 320, 310, 44, v != 2, 1);
}
static void l2Modo(int op) {   // TV (controle e foco) x Mobile (toque) x automatico
  static const char *IC[3] = { "aj_tv-minimal-play", "aj_smartphone", "aj_wand" };
  int v = l1Val(op, 2), i;
  ajc_tv(140, 20, 360, 202, 1);
  for (i = 0; i < 4; i++) ajc_cartaz(160 + i * 84, 60, 76, 110, i, 1);
  if (v == 1) ajc_icone("aj_mouse-pointer", 290 + 20 * ajc_onda(2.0f), 150, 30, 1);
  else ajc_foco(160 + 84 * ajc_passo(1.2f, 4), 60, 76, 110, 8, 1);
  l2Ladrilhos(IC, 3, v, 290, 56);
}
static void l2Teclado(int op) {   // o teclado do app (grade na tela) x o do sistema (embaixo)
  static const char *IC[3] = { "aj_wand", "aj_keyboard", "aj_smartphone" };
  int v = l1Val(op, 2), i;
  ajc_tv(120, 20, 400, 225, 1);
  ajcSvCampo(150, 40, 340, 1, 1);
  ajc_icone("aj_search", 172, 57, 16, 0.8f);
  if (v != 2) for (i = 0; i < 24; i++) {
    ajc_neutro(160 + (i % 8) * 40, 90 + (i / 8) * 40, 34, 34, 8, 1);
    if (i == ajc_passo(0.5f, 24)) ajc_foco(160 + (i % 8) * 40, 90 + (i / 8) * 40, 34, 34, 8, 1);
  } else {
    ajc_ret(126, 150, 388, 89, 8, 0.2f, 0.21f, 0.24f, 1);
    for (i = 0; i < 20; i++) ajc_ret(134 + (i % 10) * 37.5f, 158 + (i / 10) * 38, 32, 30, 6, 0.4f, 0.41f, 0.45f, 1);
  }
  l2Ladrilhos(IC, 3, v, 300, 50);
}

// --- esta TV --------------------------------------------------------------------------------
static void l2Ampliar(int op) {   // a tela desenhada pequena e esticada pela TV, ou ja em 4K pelo app
  static const char *IC[3] = { "aj_tv-minimal-play", "aj_cpu", "aj_wand" };
  int v = l1Val(op, 2), i;
  ajc_tv(140, 20, 360, 202, 1);
  ajc_cartaz(146, 26, 348, 190, 3, 1);
  if (v == 0) for (i = 1; i < 9; i++) ajc_ret(146 + i * 38.6f, 26, 1, 190, 0, 0, 0, 0, 0.3f);
  ajcSelo(v == 1 ? "4K" : "1080p", 160, 34, 12, v == 1, 1);
  l2Ladrilhos(IC, 3, v, 290, 56);
}
static void l2Algo(int op) {   // a borda ampliada: borrada (Bilinear) ou nitida (os outros)
  int v = l1Val(AJ_AMPLIACAO_ALGO, 5), i, j;
  float nit = op == AJ_AMPLIACAO_NITIDEZ ? l1Val(op, 4) / 4.0f : 0.5f;
  ajc_neutro(40, 70, 240, 240, 16, 1);
  for (i = 0; i < 6; i++) for (j = 0; j < 6; j++) if (i + j < 6) ajc_ret(60 + i * 33, 90 + j * 33, 33, 33, 0, 0.9f, 0.9f, 0.9f, 1);
  ajc_icone("aj_chevron-right", 320, 190, 26, 0.6f);
  ajc_neutro(360, 70, 240, 240, 16, 1);
  if (v == 5 && op == AJ_AMPLIACAO_ALGO) ajc_luz(360, 70, 240, 240, 16, 20, 20, 260, 0.9f, 0.9f, 0.9f, 0.9f);
  else for (i = 0; i < 40; i++) ajc_ret(380 + i * 5, 90, 5, 198 - i * 5, 0, 0.9f, 0.9f, 0.9f, 0.7f + 0.3f * nit);
  l2SeloValor(op, 40, 24, 13);
}
static void l2HdrUi(int op) {   // a interface tambem em HDR: os brancos sobem junto com o video
  int v = l1Val(op, 2);
  float k = v ? 1.0f : 0.0f;
  rTelaHdr(30, 30, 580, 300, 1, 0.7f, 1);
  ajc_vidro(150, 100, 340, 140, 18, 1);
  ajc_ret(176, 126, 200, 18, 6, 1, 1, 1, 0.75f + 0.25f * k);
  ajc_barras(176, 160, 280, 3, 1);
  if (k > 0.5f) ajc_luz(150, 100, 340, 140, 18, 200, 120, 260, 1, 1, 1, 0.3f);
  ajcSelo("HDR", 520, 60, 13, k, 1);
  if (v == 2) ajc_icone("aj_wand", 560, 110, 18, 0.9f);
  ajcChaveCanto(k);
}
static void l2Cache(void) {   // as imagens guardadas saem e o espaco volta
  float f = ajc_fase(5.0f), sai = ajcSvTr(f, 0.3f, 0.6f);
  int i;
  ajc_neutro(60, 120, 520, 60, 16, 1);
  for (i = 0; i < 10; i++) ajc_cartaz(68 + i * 51, 128, 46, 44, i, 1 - ajcSvTr(f, 0.3f + i * 0.02f, 0.45f + i * 0.02f));
  ajc_progresso(60, 210, 520, 0.85f * (1 - sai) + 0.05f, 1);
  ajc_ladrilho("aj_delete", 320, 280, 56, 1, f > 0.25f && f < 0.6f ? 1.0f : 0.5f);
}

// --- fontes -------------------------------------------------------------------------------
static void l2Falha(int op) {   // a primeira fonte falha e a proxima entra sozinha (ligado)
  int chave = op == AJ_FALHA_PROVEDORES || op == AJ_FALHA_ADDONS, ordem = !chave;
  int prov = op == AJ_FALHA_PROVEDORES || op == AJ_FALHA_PROVEDOR_ORDEM, i;
  float k = chave ? ajcLig(op) : 1.0f, f = ajc_fase(5.0f);
  float falha = ajcSvTr(f, 0.2f, 0.35f), troca = k > 0.5f ? ajcSvTr(f, 0.45f, 0.6f) : 0;
  for (i = 0; i < 3; i++) {
    float y = rYL(i) + 10, a = i == 0 ? 1 - 0.5f * falha : 1;
    if (prov) { ajc_neutro(40, y, 420, 52, 12, a);
                ajc_ladrilho(i == 0 ? "aj_download" : i == 1 ? "aj_package" : "aj_sparkle", 66, y + 26, 34, 0, a);
                ajc_barra(96, y + 16, 150, 0.75f * a); ajc_barra(96, y + 30, 90, 0.35f * a); }
    else rLinha(40, y, 420, 52, i == 0 ? "4K" : "1080p", NULL, i, a);
    if (ordem) { char n[4]; snprintf(n, sizeof n, "%d", i + 1); ajcSelo(n, 474, y + 14, 13, i == 0, 1); }
  }
  if (falha > 0.01f) ajc_icone("aj_x", 440, rYL(0) + 36, 20, falha);
  ajc_foco(40, l1Mix(rYL(0), rYL(1), troca) + 10, 420, 52, 12, 1);
  if (troca > 0.99f) ajc_play(560, rYL(1) + 36, 44, 1);
  else if (k < 0.5f && falha > 0.5f) ajc_ladrilho("aj_triangle-alert", 560, rYL(0) + 36, 44, 0, 1);
  if (chave) ajcChaveCanto(k);
}
static void l2Limite(int op) {   // quantos links deste add-on entram antes de passar ao proximo
  int n = valor[op] < 1 ? 1 : valor[op] > 8 ? 8 : valor[op], i;
  rLinha(40, 40, 560, 52, NULL, NULL, 0, 1);
  for (i = 0; i < 8; i++) {
    float x = 45 + i * 70, a = i < n ? 1.0f : 0.25f;
    ajc_neutro(x, 130, 60, 80, 10, a);
    ajc_icone("aj_link", x + 30, 160, 18, a);
    if (i < n) ajc_acento_ret(x + 14, 190, 32, 5, 2.5f, 1);
  }
  l2SeloValor(op, 300, 250, 16);
}
static void l2Escopo(int op) {   // provedores iguais para todos os perfis ou um jeito por perfil
  static const char *IC[3] = { "aj_download", "aj_package", "aj_sparkle" };
  int v = l1Val(op, 1), i;
  for (i = 0; i < 3; i++) {
    float cx = 140 + i * 180;
    ajcSvAvatar(cx, 90, 70, i, 1);
    ajc_ret(cx - 1, 128, 2, 44, 1, 1, 1, 1, 0.25f);
    ajc_ladrilho(v == 0 ? IC[0] : IC[i], cx, 200, 50, 1, 1);
  }
  if (v == 0) ajc_ret(165, 199, 310, 3, 1.5f, C.ar, C.ag, C.ab, 0.6f);
  ajc_ladrilho(v == 0 ? "aj_tv-minimal-play" : "aj_users", 320, 300, 44, 0, 1);
}
static void l2Filtros(void) {   // o funil: o que nao passa no filtro sai da lista
  static const char *Q[4] = { "4K", "CAM", "1080p", "480p" };
  float f = ajc_fase(5.0f), sai = ajcSvTr(f, 0.3f, 0.5f), sobe = ajcSvTr(f, 0.5f, 0.65f);
  int i;
  ajc_ladrilho("aj_funnel", 570, 70, 56, 1, 1);
  for (i = 0; i < 4; i++) {
    int ruim = i == 1 || i == 3;
    float y = 40 + i * 66;
    if (i == 2) y = l1Mix(y, 40 + 66, sobe);
    if (ruim && sai > 0.99f) continue;
    rLinha(40, y, 460, 52, Q[i], NULL, i, ruim ? 1 - sai : 1);
    if (ruim && sai > 0.01f) ajc_icone("aj_x", 520, y + 26, 18, 1 - sai * 0.5f);
  }
}

// --- TV ao vivo ------------------------------------------------------------------------------
static void l2Contas(int op) {   // as contas de TV ao vivo: Xtream, M3U, Stalker
  static const char *NM[3] = { "Xtream", "M3U", "Stalker" };
  static const char *IC[3] = { "aj_tv-minimal-play", "aj_list-video", "aj_monitor-cog" };
  float f = ajc_fase(5.0f), o = ajc_onda(2.2f);
  int foco = op == AJ_IPTV_LISTA_M3U || op == AJ_IPTV_ADD_M3U ? 1 : op == AJ_IPTV_LISTA_STALKER || op == AJ_IPTV_ADD_STALKER ? 2 : 0;
  int novo = op == AJ_IPTV_ADD_XTREAM || op == AJ_IPTV_ADD_M3U || op == AJ_IPTV_ADD_STALKER;
  int remove = op == AJ_IPTV_REMOVER || op == AJ_IPTV_EXCLUIR || (op == AJ_IPTV_ACOES && l1Val(op, 1) == 1), i;
  float ordem = op == AJ_IPTV_ORDEM ? ajcSvTr(f, 0.3f, 0.6f) * (1 - ajcSvTr(f, 0.8f, 0.95f)) : 0;
  for (i = 0; i < 3; i++) {
    int p = op == AJ_IPTV_ORDEM ? (i == 0 ? 1 : i == 1 ? 0 : 2) : i;
    float y = l1Mix(40 + i * 92, 40 + p * 92, ordem), a = 1, ent = novo && i == foco ? ajcSvTr(f, 0.15f, 0.4f) : 1, dx;
    if (remove && i == foco) a = 1 - ajcSvTr(f, 0.4f, 0.7f);
    if (op == AJ_IPTV_ATIVA && i == foco) a = 0.35f + 0.65f * ajcLig(op);
    a *= ent; dx = 40 * (1 - ent);
    if (a < 0.01f) continue;
    ajc_neutro(40 + dx, y, 400, 76, 16, a);
    ajc_ladrilho(IC[i], 82 + dx, y + 38, 44, i == foco, a);
    ajcTexto(NM[i], 15, 1, 120 + dx, y + 18, a);
    ajc_barra(120 + dx, y + 46, 150, 0.4f * a);
    if (i == foco) ajc_foco(40 + dx, y, 400, 76, 16, a);
    if (op == AJ_IPTV_ATIVA && i == foco) ajc_chave(370, y + 27, ajcLig(op), 1);
    if (op == AJ_XTREAM_CONEXOES && i == 0) {
      int k2;
      for (k2 = 0; k2 < 2; k2++) ajc_bolinha(370 + k2 * 18, y + 38, 12, C.ar, C.ag, C.ab, 1);
      ajc_bolinha(406, y + 38, 12, 1, 1, 1, 0.3f);
    }
  }
  if (novo) ajc_ladrilho("aj_plus", 530, 80, 56, 1, 1);
  if (remove) ajc_ladrilho("aj_delete", 530, 80, 56, 1, 1);
  if (op == AJ_IPTV_NOME) { ajcSvCampo(460, 60, 150, 1, 1); ajcSvDigita("Casa", 476, 69, 14, ajcSvTr(f, 0.1f, 0.5f), 1); }
  if (op == AJ_IPTV_SALVAR) ajc_ladrilho("aj_check", 530, 80, 56, 1, 0.5f + 0.5f * o);
  if (op == AJ_IPTV_CANCELAR) ajc_ladrilho("aj_x", 530, 80, 56, 0, 1);
  if (op == AJ_IPTV_ORDEM) ajc_icone("aj_arrow-up-down", 530, 130, 30, 0.9f);
  if (op == AJ_IPTV_ACOES && !remove) ajc_ladrilho("aj_pencil", 530, 80, 56, 1, 1);
  if (op == AJ_IPTV_ATIVA) ajcChaveCanto(ajcLig(op));
}
static void l2UrlLista(int op) {   // as listas e guias guardados por URL; a escolhida em foco
  int v = l1Val(op, 8), i;
  for (i = 0; i < 4; i++) {
    float y = 40 + i * 70;
    ajc_neutro(40, y, 440, 56, 14, 1);
    ajc_ladrilho(i % 2 ? "aj_calendar" : "aj_list-video", 76, y + 28, 36, i + 1 == v, 1);
    ajc_barra(104, y + 18, 220, 0.6f); ajc_barra(104, y + 32, 140, 0.35f);
    if (i + 1 == v) ajc_foco(40, y, 440, 56, 14, 1);
  }
  ajcSelo("M3U", 510, 60, 13, 1, 1);
  ajcSelo("XMLTV", 510, 100, 13, 0, 1);
}
static void l2Guia(int op) {   // a grade de canais com a peca da opcao
  int i, j, f = ajc_passo(1.5f, 4), esconde = op == AJ_GUIA_CATEGORIAS, sugere = op == AJ_LIVETV_SUGERIR;
  float agora = 200 + 80 * ajc_fase(8.0f), fr = ajc_fase(4.0f);
  if (sugere || esconde) {   // as categorias no topo
    static const char *IC[4] = { "aj_film", "aj_music", "aj_globe", "aj_heart" };
    for (i = 0; i < 4; i++) {
      float a = esconde && i == 2 ? 0.3f : 1.0f;
      ajc_neutro(30 + i * 140, 16, 128, 34, 17, a);
      ajc_icone(IC[i], 50 + i * 140, 33, 16, a);
      ajc_barra(66 + i * 140, 30, 70, 0.6f * a);
      if (esconde && i == 2) ajc_icone("aj_eye-off", 140 + i * 140, 33, 16, 0.9f);
      if (sugere && ajcLig(op) > 0.5f && i == ajc_passo(1.0f, 4)) ajc_icone("aj_sparkles", 140 + i * 140, 33, 16, 1);
    }
  }
  for (i = 0; i < 4; i++) {
    float y = 70 + i * 66;
    ajc_neutro(30, y, 120, 56, 10, 1);
    if (op == AJ_GUIA_ORDEM) { char n[4]; snprintf(n, sizeof n, "%d", l1Val(op, 1) ? 4 - i : i + 1); ajcTexto(n, 14, 1, 42, y + 18, 0.8f); }
    ajc_ladrilho("aj_tv-minimal-play", 96, y + 28, 30, i == f, 1);
    for (j = 0; j < 3; j++) {
      float x = 160 + j * 156 - (i % 2) * 40, a = op == AJ_GUIA_RECARREGAR ? ajcSvTr(fr, 0.4f + j * 0.08f, 0.6f + j * 0.08f) : 0.7f;
      if (op == AJ_EPG_MEMORIA && l1Val(op, 2) == 1 && j == 2) a = 0.15f;
      ajc_neutro(x, y, 148, 56, 10, a);
      ajc_barra(x + 12, y + 24, 90 - j * 10, 0.55f * a);
    }
    if (i == f) ajc_foco(30, y, 120, 56, 10, 1);
  }
  ajc_acento_ret(agora, 64, 3, 270, 1.5f, 1);
  if (op == AJ_GUIA_RECARREGAR) ajc_ladrilho("aj_rotate-cw", 590, 34, 40, 1, 1);
  if (op == AJ_GUIA_FONTE) {
    static const char *IC[5] = { "aj_layers", "aj_tv-minimal-play", "aj_list-video", "aj_monitor-cog", "aj_puzzle" };
    int v = l1Val(op, 4);
    ajc_vidro(460, 8, 172, 50, 14, 1);
    for (i = 0; i < 5; i++) ajc_ladrilho(IC[i], 484 + i * 31, 33, 26, i == v, i == v ? 1.0f : 0.45f);
  }
  if (op == AJ_EPG_MEMORIA) ajc_ladrilho(l1Val(op, 2) == 0 ? "aj_wand" : "aj_memory-stick", 590, 34, 40, 1, 1);
  if (op == AJ_GUIA_ORDEM) ajc_ladrilho(l1Val(op, 1) ? "aj_users" : "aj_tag", 590, 34, 40, 1, 1);
  if (sugere) ajcChaveCanto(ajcLig(op));
}

// --- sobre e ajuda ------------------------------------------------------------------------------
static void l2Sobre(int op) {
  float f = ajc_fase(4.0f);
  if (op == AJ_DICASCONTROLE) {   // o controle com as dicas acendendo nos botoes
    static const float BX[4][2] = { { 320, 108 }, { 282, 150 }, { 358, 150 }, { 320, 240 } };
    int i, s = ajc_passo(1.2f, 4);
    ajc_ret(270, 40, 100, 290, 40, 0.15f, 0.15f, 0.17f, 1);
    ajc_bolinha(320, 150, 96, 0.25f, 0.25f, 0.28f, 1);
    for (i = 0; i < 4; i++) ajc_bolinha(BX[i][0], BX[i][1], 22, 0.38f, 0.38f, 0.42f, 1);
    ajc_bolinha(BX[s][0], BX[s][1], 26, C.ar, C.ag, C.ab, 1);
    ajc_vidro(400, 90 + s * 30, 200, 60, 14, 1);
    ajc_barra(420, 110 + s * 30, 150, 0.8f); ajc_barra(420, 126 + s * 30, 100, 0.4f);
    return;
  }
#ifdef NV_ANDROID
  if (op == AJ_BAIXAR_REGISTRO) {   // o registro da sessao vira um arquivo de texto guardado
    float t = ajcSvTr(f, 0.2f, 0.7f);
    ajc_tv(60, 90, 220, 124, 1);
    ajc_barras(80, 110, 180, 5, 1);
    ajc_ret(300, 152, 100, 3, 1.5f, 1, 1, 1, 0.2f);
    if (t > 0.01f && t < 0.99f) ajc_bolinha(300 + 100 * t, 153.5f, 12, 1, 1, 1, 1);
    ajc_ladrilho("aj_hard-drive", 470, 150, 90, 1, 1);
    ajc_ladrilho("aj_file-text", 470, 260, 44, 0, t);
    return;
  }
#endif
  ajc_vidro(160, 40, 320, 280, 18, 1);   // aviso legal: o documento com o escudo
  ajc_ladrilho("aj_shield", 320, 90, 56, 1, 1);
  ajc_barras(190, 140, 260, 7, 1);
}

// --- despacho -------------------------------------------------------------------------------
static int ajcNovaLote2(int sec, int op) {
  (void)sec;
  switch (op) {
    case AJ_LEG1_TAMANHO: case AJ_LEG1_FONTE: case AJ_LEG1_COR: case AJ_LEG1_OPACIDADE: case AJ_LEG1_FUNDO:
    case AJ_LEG1_POSICAO: case AJ_LEG1_BORDA: case AJ_LEG1_ATRASO: case AJ_LEG1_NEGRITO: case AJ_LEG1_COR_BORDA:
    case AJ_LEG1_RESTAURAR: case AJ_LEG2_FONTE: case AJ_LEG2_OPACIDADE: case AJ_LEG2_POSICAO: case AJ_LEG2_ATRASO:
    case AJ_LEG2_NEGRITO: case AJ_LEG2_COR_BORDA: case AJ_LEG2_RESTAURAR:
      l2Legenda(op); return 1;
    case AJ_LEG_MOSTRAR: l2LegMostrar(op); return 1;
    case AJ_IA_AUTO: case AJ_IA_SERVICO: case AJ_IA_CHAVE: l2Ia(op); return 1;
    case AJ_LEG_ASS_APP: l2Ass(op); return 1;
    case AJ_HERO_GENERO: case AJ_HERO_SINOPSE: case AJ_HERO_NOTAS: case AJ_HERO_ANO: case AJ_HERO_DURACAO:
    case AJ_HERO_SINOPSE_TAM: case AJ_HERO_TAMANHO: case AJ_HERO_PASTA_DETALHES: case AJ_SELOS_STREAMING:
    case AJ_HERO_SIN_LINHAS: case AJ_HERO_EXPANDIDO: case AJ_LOGO_TAMANHO:
      l2HeroOp(op); return 1;
    case AJ_SIN_DETALHE_TAM: case AJ_SIN_PAUSA_TAM: case AJ_SIN_DESCANSO_TAM: case AJ_SIN_DETALHE_LINHAS: l2SinTela(op); return 1;
    case AJ_LOGO_TAM_TITULO: case AJ_LOGO_TAM_PLAYER: l2LogoTela(op); return 1;
    case AJ_ABAS_ESTILO: l2Abas(op); return 1;
    case AJ_AMIGOS_ESTILO: l2Amigos(op); return 1;
    case AJ_COLECAO_EXIBICAO: l2Colecao(op); return 1;
    case AJ_CURADORIA_URL: l2Curadoria(); return 1;
    case AJ_SRV_FILEIRAS: l2Srv(op); return 1;
    case AJ_FUNDO_DIN: case AJ_FUNDO_DIN_COR: l2FundoDin(op); return 1;
    case AJ_EP_TAMANHO: case AJ_EP_ESTILO: case AJ_NT_EP: l2Episodios(op); return 1;
    case AJ_NT_ORDEM: l2NtOrdem(); return 1;
    case AJ_MURAL_TITULOS: l2Mural(op); return 1;
    case AJ_MENU_CARTAZ: l2MenuCartaz(op); return 1;
    case AJ_TITULO_FIL: l2TituloFil(op); return 1;
    case AJ_ESCALA_TEXTO: case AJ_DET_ESPACO: l2Escala(op); return 1;
    case AJ_ARTE_TOM: l2ArteTom(op); return 1;
    case AJ_PALCO_FUNDO: l2Palco(op); return 1;
    case AJ_SUAVIZAR_DEGRADES: l2Degrade(op); return 1;
    case AJ_INTERFACE_MODO: l2Modo(op); return 1;
    case AJ_TECLADO_ANDROID: l2Teclado(op); return 1;
    case AJ_AMPLIAR_UI: l2Ampliar(op); return 1;
    case AJ_AMPLIACAO_ALGO: case AJ_AMPLIACAO_NITIDEZ: l2Algo(op); return 1;
    case AJ_HDR_INTERFACE: l2HdrUi(op); return 1;
    case AJ_LIMPAR_CACHE: l2Cache(); return 1;
    case AJ_FALHA_PROVEDORES: case AJ_FALHA_PROVEDOR_ORDEM: case AJ_FALHA_ADDONS: case AJ_FALHA_ADDON_ORDEM: l2Falha(op); return 1;
    case AJ_FALHA_ADDON_LIMITE: l2Limite(op); return 1;
    case AJ_PROVEDORES_ESCOPO: l2Escopo(op); return 1;
    case AJ_FILTROS_FONTES: l2Filtros(); return 1;
    case AJ_URL_M3U_ADD: case AJ_M3U_URL: ajcSvServ(SV_URL, "M3U", "aj_list-video", "10.0.0.9/lista.m3u", 4, 1, ""); return 1;
    case AJ_URL_XMLTV_ADD: case AJ_M3U_EPG: ajcSvServ(SV_URL, "XMLTV", "aj_calendar", "10.0.0.9/guia.xml", 5, 1, ""); return 1;
    case AJ_URL_REM: case AJ_M3U_LIMPAR: ajcSvServ(SV_LIMPAR, "M3U", "aj_list-video", "", 4, 1, ""); return 1;
    case AJ_URL_LISTA: l2UrlLista(op); return 1;
    case AJ_IPTV_CONTA: case AJ_IPTV_ADD_XTREAM: case AJ_IPTV_ADD_M3U: case AJ_IPTV_ADD_STALKER: case AJ_IPTV_NOME:
    case AJ_IPTV_ATIVA: case AJ_IPTV_REMOVER: case AJ_IPTV_LISTA_XTREAM: case AJ_IPTV_LISTA_M3U: case AJ_IPTV_LISTA_STALKER:
    case AJ_IPTV_ACOES: case AJ_IPTV_EXCLUIR: case AJ_IPTV_SALVAR: case AJ_IPTV_CANCELAR: case AJ_IPTV_ORDEM: case AJ_XTREAM_CONEXOES:
      l2Contas(op); return 1;
    case AJ_GUIA_FONTE: case AJ_GUIA_RECARREGAR: case AJ_GUIA_ORDEM: case AJ_EPG_MEMORIA: case AJ_GUIA_CATEGORIAS: case AJ_LIVETV_SUGERIR:
      l2Guia(op); return 1;
    case AJ_AVISO_LEGAL: case AJ_DICASCONTROLE: l2Sobre(op); return 1;
#ifdef NV_ANDROID
    case AJ_BAIXAR_REGISTRO: l2Sobre(op); return 1;
#endif
    default: break;
  }
  return 0;
}
