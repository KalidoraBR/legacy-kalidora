// CENAS PROPRIAS DAS OPCOES, lista 6 lote 1 (Conta e servicos + Reproducao):
// as opcoes que ainda caiam na cena generica da categoria (o "Trazer add-ons"
// mostrava perfis) ganham a sua. Incluido por ajustes_ux_cenas.inc depois de
// ajustes_ux_cenas_servicos.inc (usa ajcSvTr, ajcSvMarca, ajcSvServ...).
// Sem palavras: icones, numeros, siglas e nomes de marca.

// --- apoio ---------------------------------------------------------------------------
static float l1Mix(float a, float b, float t) { return a + (b - a) * t; }
static int l1Val(int op, int mx) { int v = valor[op]; return v < 0 ? 0 : v > mx ? mx : v; }
// O video tocando com o veu de baixo (onde moram os controles).
static void l1Video(float x, float y, float w, float h, float a) {
  ajc_video(x, y, w, h, 14, a);
  ajc_veu(x, y + h * 0.55f, w, h * 0.45f, 0, 0.75f * a);
}
// A barra de tempo: o trecho marcado (abertura, resumo, creditos) em claro.
static void l1Tempo(float x, float y, float w, float pos, float s0, float s1, float a) {
  if (pos < 0) pos = 0;
  if (pos > 1) pos = 1;
  ajc_ret(x, y, w, 5, 2.5f, 1, 1, 1, 0.18f * a);
  if (s1 > s0) ajc_ret(x + w * s0, y - 2, w * (s1 - s0), 9, 4.5f, 1, 1, 1, 0.38f * a);
  if (pos > 0.005f) ajc_acento_ret(x, y, w * pos, 5, 2.5f, a);
  ajc_bolinha(x + w * pos, y + 2.5f, 14, 1, 1, 1, a);
}
// A pilula de pular do player (o icone de avancar) com o foco.
static void l1PilulaPular(float x, float y, float a) {
  ajc_neutro(x, y, 120, 40, 20, a);
  ajc_icone("pl_skip-forward", x + 26, y + 20, 18, a);
  ajc_barra(x + 44, y + 17, 56, 0.75f * a);
  ajc_foco(x, y, 120, 40, 20, a);
}
// Uma linha de add-on (ou plugin): a cor dele, o icone e a barra do nome.
static void l1Addon(float x, float y, float w, int matiz, const char *icone, float a) {
  float r, g, b;
  if (a < 0.01f) return;
  ajc_neutro(x, y, w, 38, 10, a);
  ajc_matiz(matiz, &r, &g, &b);
  ajc_ret(x + 10, y + 9, 20, 20, 6, r, g, b, 0.9f * a);
  ajc_icone(icone, x + 20, y + 19, 12, 0.9f * a);
  ajc_barra(x + 40, y + 16, w * 0.45f, 0.6f * a);
}
// Os dois lados das cenas do Nuvio oficial: a conta (nuvem) e esta TV.
static void l1Lados(float a) {
  ajc_painel(30, 40, 250, 290, 18, a);
  ajcSvMarca("Nuvio", "aj_cloud", 46, 54, a);
  ajc_painel(360, 40, 250, 290, 18, a);
  ajcSvMarca("TV", "aj_tv-minimal-play", 376, 54, a);
  ajc_ret(290, 184, 60, 3, 1.5f, 1, 1, 1, 0.18f * a);
}
static float l1SlotY(int i) { return 104 + i * 44; }

// --- Conta e servicos: Nuvio oficial -------------------------------------------------
// Trazer add-ons (somar / substituir) e plugins: os do Nuvio voam para a TV.
// somar: entram embaixo dos que a TV ja tem; substituir: os da TV saem antes.
static void l1NvTrazer(int trocar, const char *icone) {
  float f = ajc_fase(6.0f), sai = trocar ? ajcSvTr(f, 0.08f, 0.25f) : 0;
  int i, nTv = 2, base = trocar ? 0 : nTv;
  l1Lados(1);
  for (i = 0; i < 3; i++) l1Addon(46, l1SlotY(i), 218, i, icone, 1);
  for (i = 0; i < nTv; i++) {   // o que a TV ja tinha
    float a = 1 - sai;
    l1Addon(376, l1SlotY(i), 218, 6 + i, icone, a);
    if (trocar && sai > 0.01f && sai < 0.99f) ajc_icone("aj_x", 580, l1SlotY(i) + 19, 16, sai * (1 - sai) * 4);
  }
  for (i = 0; i < 3; i++) {   // os do Nuvio chegando, um de cada vez
    float t0 = 0.28f + i * 0.14f, t = ajcSvTr(f, t0, t0 + 0.16f);
    float x = l1Mix(46, 376, t), y = l1Mix(l1SlotY(i), l1SlotY(base + i), t);
    if (t > 0.01f) {
      l1Addon(x, y, 218, i, icone, t < 0.99f ? 0.9f : 1);
      if (t < 0.99f) ajc_foco(x, y, 218, 38, 10, 0.8f);
    }
  }
  if (f > 0.8f) ajcSelo(trocar ? "3" : "+3", 560, 300, 14, 1, ajcSvTr(f, 0.8f, 0.86f));
}
// Restaurar: o que veio do Nuvio sai e a pilha de antes volta do historico.
static void l1NvRestaurar(void) {
  float f = ajc_fase(6.0f), sai = ajcSvTr(f, 0.15f, 0.35f);
  int i;
  ajc_painel(30, 40, 250, 290, 18, 1);
  ajc_ladrilho("aj_rotate-ccw-clock", 64, 72, 40, 0, 1);
  ajc_painel(360, 40, 250, 290, 18, 1);
  ajcSvMarca("TV", "aj_tv-minimal-play", 376, 54, 1);
  for (i = 0; i < 2; i++) l1Addon(46, l1SlotY(i), 218, 6 + i, "aj_puzzle", 0.55f);
  for (i = 0; i < 3; i++) l1Addon(376, l1SlotY(i), 218, i, "aj_puzzle", 1 - sai);
  for (i = 0; i < 2; i++) {
    float t0 = 0.4f + i * 0.15f, t = ajcSvTr(f, t0, t0 + 0.18f);
    float x = l1Mix(46, 376, t), y = l1SlotY(i);
    if (t > 0.01f) { l1Addon(x, y, 218, 6 + i, "aj_puzzle", 1); if (t < 0.99f) ajc_foco(x, y, 218, 38, 10, 0.8f); }
  }
  ajc_ladrilho("aj_rotate-ccw-clock", 320, 186, 40, 1, 0.5f + 0.5f * ajc_onda(2.0f));
}
// Manter igual: o que muda no Nuvio (um add-on novo, um que sai) repete na TV.
static void l1NvSeguir(void) {
  float f = ajc_fase(6.0f), novo = ajcSvTr(f, 0.1f, 0.2f), copia = ajcSvTr(f, 0.3f, 0.42f);
  float sai = ajcSvTr(f, 0.55f, 0.65f), saiTv = ajcSvTr(f, 0.72f, 0.84f);
  int i;
  l1Lados(1);
  for (i = 0; i < 2; i++) {
    l1Addon(46, l1SlotY(i), 218, i, "aj_puzzle", i == 1 ? 1 - sai : 1);
    l1Addon(376, l1SlotY(i), 218, i, "aj_puzzle", i == 1 ? 1 - saiTv : 1);
  }
  l1Addon(46, l1Mix(l1SlotY(2), l1SlotY(1), sai), 218, 4, "aj_puzzle", novo);
  l1Addon(376, l1Mix(l1SlotY(2), l1SlotY(1), saiTv), 218, 4, "aj_puzzle", copia);
  if (novo > 0.01f && copia < 0.99f) ajc_foco(46, l1SlotY(2), 218, 38, 10, novo);
  { float mov = (f > 0.2f && f < 0.42f) ? (f - 0.2f) / 0.22f : (f > 0.65f && f < 0.84f) ? (f - 0.65f) / 0.19f : -1;
    if (mov >= 0) ajc_bolinha(290 + 60 * mov, 185.5f, 10, 1, 1, 1, 1); }
  ajc_ladrilho("aj_rotate-cw", 320, 140, 38, 1, 1);
}
// Perfil do Nuvio: escolher qual perfil da conta esta TV le.
static void l1NvPerfil(void) {
  int i, s = ajc_passo(1.6f, 3);
  ajc_painel(30, 40, 580, 290, 18, 1);
  ajcSvMarca("Nuvio", "aj_cloud", 46, 54, 1);
  for (i = 0; i < 3; i++) {
    float cx = 150 + i * 170, cy = 170;
    ajcSvAvatar(cx, cy, 96, i, i == s ? 1.0f : 0.5f);
    ajc_barra(cx - 36, cy + 66, 72, i == s ? 0.8f : 0.3f);
    if (i == s) ajc_foco(cx - 48, cy - 48, 96, 96, 48, 1);
  }
  { static const char *IC[3] = { "aj_puzzle", "aj_clock", "aj_bookmark" };
    for (i = 0; i < 3; i++) ajc_ladrilho(IC[i], 260 + i * 60, 290, 40, i == ajc_passo(0.8f, 3), 1); }
}

// --- Conta e servicos: os outros -------------------------------------------------
static void l1Infantil(int op) {   // ligado: so o que e livre para a idade aparece
  static const char *CL[6] = { "L", "10", "12", "14", "16", "18" };
  float k = ajcLig(op);
  int i;
  ajcSvAvatar(90, 110, 96, 2, 1);
  ajc_ladrilho("aj_shield-check", 128, 148, 34, 1, k);
  for (i = 0; i < 6; i++) {
    float x = 180 + (i % 3) * 140, y = i < 3 ? 40 : 196, adulto = i >= 3 ? k : 0;
    ajc_cartaz(x, y, 120, 140, i + 2, 1 - 0.8f * adulto);
    ajcSelo(CL[i], x + 8, y + 8, 12, i < 3 && k > 0.5f, 1 - 0.6f * adulto);
    if (adulto > 0.01f) ajc_icone("aj_eye-off", x + 60, y + 70, 30, adulto);
  }
  ajcChaveCanto(k);
}
// Link do banco de minutagem: o link entra e a barra do player ganha os trechos
// de abertura e creditos, com o pular pronto.
static void l1Minutagem(void) {
  float f = ajc_fase(6.0f), dig = ajcSvTr(f, 0.05f, 0.4f), conn = ajcSvTr(f, 0.45f, 0.6f);
  ajc_painel(30, 40, 290, 280, 18, 0.9f);
  ajc_ladrilho("aj_database", 70, 80, 48, 1, 1);
  ajc_barra(104, 72, 120, 0.7f);
  ajcSvCampo(46, 130, 258, 1, 1);
  ajc_icone("aj_link", 66, 147, 16, 0.8f);
  ajcSvDigita("https://", 88, 139, 14, dig, 1);
  ajc_barras(46, 196, 230, 3, 0.6f);
  ajcSvElo(f > 0.4f && f < 0.6f ? (f - 0.4f) / 0.2f : 0, 1);
  ajc_tv(372, 70, 236, 133, 1);
  ajc_video(378, 76, 224, 121, 8, 1);
  { float x = 392, w = 196, y = 176;
    ajc_ret(x, y, w, 5, 2.5f, 1, 1, 1, 0.18f);
    ajc_ret(x + w * 0.06f, y - 2, w * 0.12f, 9, 4.5f, C.ar, C.ag, C.ab, conn);
    ajc_ret(x + w * 0.86f, y - 2, w * 0.12f, 9, 4.5f, C.ar, C.ag, C.ab, conn); }
  if (conn > 0.01f) {
    ajc_icone("aj_music", 392 + 196 * 0.12f, 160, 14, conn);
    ajc_icone("aj_scroll-text", 392 + 196 * 0.92f, 160, 14, conn);
    l1PilulaPular(430, 240, conn);
  }
}
// Botoes do player: um botao some para o "..." e outro troca de lugar.
static void l1Botoes(void) {
  static const char *IC[6] = { "pl_captions", "pl_audio-lines", "pl_ratio", "pl_list-video", "pl_skip-forward", "aj_ellipsis" };
  static const int P[3][6] = { { 0, 1, 2, 3, 4, 5 }, { 0, 1, -1, 2, 3, 4 }, { 1, 2, -1, 0, 3, 4 } };
  static const int FOCO[3] = { 2, 3, 2 };
  float f = ajc_fase(7.5f) * 3.0f;
  int seg = (int)f % 3, de = seg, para = (seg + 1) % 3, i;
  float t = ajcSvTr(f - (int)f, 0.35f, 0.75f);
  l1Video(30, 30, 580, 300, 1);
  ajc_progresso(60, 248, 520, 0.42f, 1);
  ajc_bolinha(60 + 520 * 0.42f, 250.5f, 14, 1, 1, 1, 1);
  for (i = 0; i < 6; i++) {
    int s0 = P[de][i], s1 = P[para][i];
    float x0 = s0 < 0 ? 0 : 140 + s0 * 70, x1 = s1 < 0 ? 0 : 140 + s1 * 70, a0 = s0 < 0 ? 0 : 1, a1 = s1 < 0 ? 0 : 1;
    float xe0 = 140 + P[de][5] * 70, xe1 = 140 + P[para][5] * 70;
    float x, a;
    if (s0 < 0) x0 = xe0;   // o escondido mora dentro do "..."
    if (s1 < 0) x1 = xe1;
    x = l1Mix(x0, x1, t); a = l1Mix(a0, a1, t);
    if (a < 0.01f) continue;
    ajc_neutro(x, 270, 48, 48, 24, a);
    ajc_icone(IC[i], x + 24, 294, 22, a);
    if (i == FOCO[seg]) ajc_foco(x, 270, 48, 48, 24, a);
  }
}

// --- Reproducao: durante e depois ----------------------------------------------------
// Pular abertura / resumo / creditos: a agulha anda; no trecho marcado, ligado
// salta na hora, desligado mostra o botao de pular e segue.
static void l1Pular(int op, float s0, float s1, const char *icone) {
  float k = ajcLig(op), f = ajc_fase(6.0f), ini = s0 - 0.14f, fim = s1 + 0.12f;
  float p = l1Mix(ini, fim, f), pos = p;
  int dentro = p >= s0 && p < s1;
  if (ini < 0) { ini = 0; p = l1Mix(ini, fim, f); pos = p; dentro = p >= s0 && p < s1; }
  if (k > 0.5f && p >= s0) pos = s1 + (p - s0) * 0.25f;   // ligado: saltou o trecho
  l1Video(30, 30, 580, 300, 1);
  ajc_icone(icone, 60 + 520 * (s0 + s1) * 0.5f, 268, 18, 0.9f);
  l1Tempo(60, 290, 520, pos, s0, s1, 1);
  if (k > 0.5f) {
    float z = p >= s0 ? 1.0f - (p - s0) / 0.12f : 0;
    if (z > 0) ajc_ladrilho("aj_zap", 320, 150, 64, 1, z > 1 ? 1 : z);
  } else if (dentro) l1PilulaPular(460, 206, 1);
  ajcChaveCanto(k);
}
// Tocar o proximo: nos creditos o cartao do proximo enche e troca (ligado) ou
// espera o OK (desligado).
static void l1ProximoAuto(int op) {
  float k = ajcLig(op), f = ajc_fase(6.0f), enche = ajcSvTr(f, 0.1f, 0.68f), troca = k > 0.5f ? ajcSvTr(f, 0.72f, 0.82f) : 0;
  l1Video(30, 30, 580, 300, 1);
  ajc_ret(30, 30, 580, 300, 14, 0, 0, 0, 0.5f);
  ajc_vidro(320, 150, 270, 160, 16, 1 - troca);
  ajc_cartaz(336, 166, 96, 128, 4, 1 - troca);
  ajc_barra(446, 180, 120, 0.85f * (1 - troca)); ajc_barra(446, 198, 80, 0.4f * (1 - troca));
  if (k > 0.5f) ajc_anel(500, 256, 22, enche, 1 - troca);
  else { ajc_play(500, 256, 40, 0.9f); ajc_foco(480, 236, 40, 40, 20, 0.5f + 0.5f * ajc_onda(2.0f)); }
  if (troca > 0.01f) { ajc_cartaz(30, 30, 580, 300, 4, troca); ajc_progresso(60, 290, 520, 0.02f, troca); }
  ajcChaveCanto(k);
}
static void l1Contagem(void) {   // o anel do proximo com os segundos escolhidos
  int s = valor[AJ_PROXIMO_CONTAGEM] < 1 ? 1 : valor[AJ_PROXIMO_CONTAGEM] > 60 ? 60 : valor[AJ_PROXIMO_CONTAGEM];
  float per = s < 4 ? 4.0f : s > 12 ? 12.0f : (float)s, f = ajc_fase(per + 1.0f) * (per + 1.0f) / per;
  int resta = f >= 1 ? 0 : (int)ceilf(s * (1 - f));
  char t[8];
  l1Video(30, 30, 580, 300, 1);
  ajc_ret(30, 30, 580, 300, 14, 0, 0, 0, 0.55f);
  ajc_cartaz(110, 90, 130, 180, 4, 1);
  ajc_anel(400, 180, 70, f > 1 ? 1 : f, 1);
  snprintf(t, sizeof t, "%d", resta);
  ajcTexto(t, 44, 1, 400 - ajcLargura(t, 44, 1) * 0.5f, 152, 1);
  ajcSelo("s", 390, 270, 12, 0, 0.7f);
}
// A tela de abertura do video (enquanto a fonte carrega), desenhada inteira em
// 640x360: estilo (Cinema / Detalhada), lugar (centro / canto), fundo e o add-on.
static void l1AberturaTela(int tela, int fundo, int canto, float addon, float f) {
  float X = 46, Y = 36, W = 548, H = 276, cx, cy;
  ajc_tv(40, 30, 560, 288, 1);
  if (fundo == 1) { float r, g, b; ajc_matiz(2, &r, &g, &b);   // a arte, nitida
                    ajc_ret(X, Y, W, H, 8, r * 0.8f, g * 0.8f, b * 0.8f, 1);
                    ajc_luz(X, Y, W, H, 8, 160, 40, 260, r + (1 - r) * 0.4f, g + (1 - g) * 0.4f, b + (1 - b) * 0.4f, 0.7f);
                    ajc_ret(X + 330, Y + 60, 150, 190, 8, 0, 0, 0, 0.25f); }
  else if (fundo == 2) { ajc_ret(X, Y, W, H, 8, 0.36f, 0.24f, 0.26f, 1); ajc_luz(X, Y, W, H, 8, 140, 80, 300, 0.85f, 0.55f, 0.4f, 0.5f);
                         ajc_luz(X, Y, W, H, 8, 440, 220, 260, 0.4f, 0.3f, 0.7f, 0.5f); }
  else ajc_ret(X, Y, W, H, 8, 0.03f, 0.03f, 0.04f, 1);
  if (fundo) ajc_ret(X, Y, W, H, 8, 0, 0, 0, 0.4f);
  cx = canto ? X + 40 : X + W * 0.5f - 110; cy = canto ? Y + H - (tela ? 150 : 100) : Y + H * 0.5f - (tela ? 70 : 40);
  ajc_ret(cx, cy, 220, 34, 10, 1, 1, 1, 0.9f);   // o logo do titulo
  if (tela == 1) {   // detalhada: a linha do episodio, os selos e o progresso
    ajc_barra(cx, cy + 48, 180, 0.6f);
    ajcSelo("4K", cx, cy + 66, 11, 0, 1); ajcSelo("HDR", cx + 40, cy + 66, 11, 0, 1);
    ajc_progresso(cx, cy + 100, 220, f, 1);
  } else ajc_progresso(cx + 50, cy + 52, 120, f, 1);
  if (addon > 0.01f) {
    float ax = canto ? X + W - 170 : X + W * 0.5f - 65, ay = Y + H - 48;
    ajc_neutro(ax, ay, 130, 30, 15, addon);
    ajc_icone("aj_puzzle", ax + 18, ay + 15, 14, addon);
    ajc_barra(ax + 34, ay + 12, 76, 0.6f * addon);
  }
}
// Duas ou tres telas lado a lado (como a cena do Fundo), a escolhida em foco.
static void l1AberturaLado(int n, int sel, int qual) {
  int tela = l1Val(AJ_TELA_ABERTURA, 1), fundo = l1Val(AJ_ABERTURA_FUNDO, 2), canto = l1Val(AJ_ABERTURA_ESTILO, 1), i;
  float addon = ajcLig(AJ_ABERTURA_ADDON), f = ajc_fase(4.0f), s = n == 2 ? 0.47f : 0.31f, passo = n == 2 ? 312 : 206;
  for (i = 0; i < n; i++) {
    float x = (640 - (n - 1) * passo - 640 * s) * 0.5f + i * passo, y = n == 2 ? 92 : 112;
    ajc_sub(x, y, s);
    l1AberturaTela(qual == 0 ? i : tela, qual == 2 ? i : fundo, qual == 1 ? i : canto, addon, f);
    ajc_sub_fim();
    if (i == sel) ajc_foco(x + 40 * s, y + 30 * s, 560 * s, 288 * s, 10, 1);
    ajc_ret(x + 320 * s - 26, y + 340 * s + 26, 52, 6, 3, 1, 1, 1, i == sel ? 0 : 0.3f);
    if (i == sel) ajc_acento_ret(x + 320 * s - 26, y + 340 * s + 26, 52, 6, 3, 1);
  }
}
static void l1Abertura(int op) {
  if (op == AJ_TELA_ABERTURA) { l1AberturaLado(2, l1Val(op, 1), 0); return; }
  if (op == AJ_ABERTURA_ESTILO) { l1AberturaLado(2, l1Val(op, 1), 1); return; }
  if (op == AJ_ABERTURA_FUNDO) { l1AberturaLado(3, l1Val(op, 2), 2); return; }
  { float k = ajcLig(op), canto = l1Val(AJ_ABERTURA_ESTILO, 1);   // Mostrar addon: o selo do add-on embaixo
    float ax = canto ? 46 + 548 - 170 : 46 + 548 * 0.5f - 65, ay = 36 + 276 - 48;
    l1AberturaTela(l1Val(AJ_TELA_ABERTURA, 1), l1Val(AJ_ABERTURA_FUNDO, 2), (int)canto, 0.25f + 0.75f * k, ajc_fase(4.0f));
    if (k > 0.5f) ajc_foco(ax, ay, 130, 30, 15, 0.5f + 0.5f * ajc_onda(2.2f));
    else ajc_icone("aj_eye-off", ax + 65, ay - 22, 22, 0.8f);
    ajcChaveCanto(k); }
}
// Brilho da interface em HDR: o video brilhante e o painel por cima; automatico
// abaixa o branco do painel, desligado deixa ofuscar.
static void l1HdrUi(void) {
  float auto_ = 1.0f - ajcValor(AJ_HDR_UI), luz = l1Mix(1.0f, 0.62f, auto_);
  rTelaHdr(30, 30, 580, 300, 1, 0.75f, 1);
  ajc_vidro(150, 90, 340, 160, 18, 1);
  ajc_ret(176, 116, 180, 18, 6, luz, luz, luz, 1);
  ajc_ret(176, 146, 260, 8, 4, luz, luz, luz, 0.6f);
  ajc_ret(176, 164, 200, 8, 4, luz, luz, luz, 0.6f);
  ajc_luz(150, 90, 340, 160, 18, 170, 80, 200, 1, 1, 1, 0.35f * (1 - auto_));
  ajc_icone("aj_sun-dim", 190, 214, 20, 0.9f);
  ajc_progresso(210, 212, 200, luz, 1);
  ajcSelo("HDR", 520, 60, 13, 1, 1);
  if (auto_ > 0.5f) ajc_icone("aj_wand", 440, 214, 18, 0.9f);
}
// Estatisticas ao vivo: o painel de numeros sobre o video, no tamanho e no lado.
static void l1Estat(int op) {
  static const char *L[6] = { "4K", "HDR10", "24 Mb/s", "60 fps", "E-AC3", "5.1" };
  int tam = l1Val(AJ_ESTAT_TAMANHO, 3), n, i;
  float lado = ajcValor(AJ_ESTAT_LADO), w, h, x;
  if (tam == 0) tam = 1 + ajc_passo(1.6f, 3);   // lembrar o ultimo: mostra os tres
  n = tam == 1 ? 6 : tam == 2 ? 3 : 1;
  w = tam == 3 ? 150 : 200; h = tam == 3 ? 36 : 24 + n * 30;
  l1Video(30, 30, 580, 300, 1);
  x = l1Mix(610 - 20 - w, 50, lado);
  ajc_ret(x, 50, w, h, 12, 0.05f, 0.05f, 0.06f, 0.82f);
  if (tam == 3) { ajcTexto("24 Mb/s", 13, 1, x + 14, 60, 1); ajc_bolinha(x + w - 18, 68, 8, 0.4f, 0.85f, 0.5f, 1); }
  else for (i = 0; i < n; i++) {
    ajc_barra(x + 14, 66 + i * 30, 50, 0.4f);
    ajcTexto(L[i], 13, 1, x + w - 14 - ajcLargura(L[i], 13, 1), 60 + i * 30, 1);
  }
  ajc_foco(x, 50, w, h, 12, op == AJ_ESTAT_LADO ? 0.5f + 0.5f * ajc_onda(2.2f) : 0.0f);
  if (l1Val(AJ_ESTAT_TAMANHO, 3) == 0) ajc_icone("aj_rotate-ccw-clock", x + w * 0.5f, 50 + h + 22, 18, 0.7f);
}
static void l1Traduzir(int op, int deepl) {   // a critica em ingles vira portugues
  float k = deepl ? 1.0f : ajcLig(op), f = ajc_fase(5.0f), vira = k > 0.5f ? ajcSvTr(f, 0.35f, 0.5f) : 0;
  float x = deepl ? 340 : 140, w = deepl ? 270 : 360;
  int i;
  if (deepl) {
    float dig = ajcSvTr(f, 0.02f, 0.25f);
    ajc_painel(30, 60, 270, 240, 18, 0.9f);
    ajcSvMarca("DeepL", "aj_languages", 46, 74, 1);
    ajcSvCampo(46, 140, 238, 1, 1);
    ajc_icone("aj_key-round", 66, 157, 16, 0.8f);
    ajcSvPontos(88, 157, 10, dig, 1);
    ajc_barras(46, 204, 200, 3, 0.5f);
  }
  ajc_vidro(x, 70, w, 220, 18, 1);
  ajcSvAvatar(x + 46, 116, 52, 1, 1);
  ajc_barra(x + 82, 106, 100, 0.8f);
  ajc_icone("aj_quote", x + 30, 170, 20, 0.8f);
  for (i = 0; i < 4; i++) {
    float wa = (i == 3 ? 0.5f : 0.85f - 0.1f * (i % 2)) * (w - 80), wb = (i == 3 ? 0.35f : 0.75f + 0.12f * (i % 2)) * (w - 80);
    ajc_barra(x + 50, 162 + i * 22, l1Mix(wa, wb, vira), 0.6f);
  }
  ajcSelo(vira > 0.5f ? "PT" : "EN", x + w - 60, 96, 13, vira, 1);
  if (vira > 0.01f && vira < 0.99f) ajc_ladrilho("aj_languages", x + w * 0.5f, 180, 50, 1, 1);
  if (!deepl) ajcChaveCanto(k);
}

// --- Reproducao: som e video desta TV ----------------------------------------------
static void l1Buffer(void) {   // quanto do video fica guardado a frente da agulha
  static const char *T[3] = { "64", "128", "256" };
  int v = l1Val(AJ_BUFFER, 3), i;
  float tam = v == 0 ? 0.16f + 0.14f * ajc_onda(4.0f) : v == 1 ? 0.08f : v == 2 ? 0.16f : 0.32f;
  float pos = 0.2f + 0.12f * ajc_fase(9.0f), sx = 196;
  l1Video(30, 30, 580, 240, 1);
  ajc_ret(60, 236, 520, 5, 2.5f, 1, 1, 1, 0.18f);
  ajc_ret(60 + 520 * pos, 236, 520 * tam, 5, 2.5f, 1, 1, 1, 0.5f);
  ajc_acento_ret(60, 236, 520 * pos, 5, 2.5f, 1);
  ajc_bolinha(60 + 520 * pos, 238.5f, 14, 1, 1, 1, 1);
  ajc_ladrilho("aj_memory-stick", 140, 314, 44, 0, 1);
  for (i = 0; i < 3; i++) sx += ajcSelo(T[i], sx, 302, 14, v == i + 1, v == i + 1 ? 1.0f : 0.5f) + 10;
  ajcSelo("MB", sx + 4, 302, 14, 0, 0.5f);
  if (v == 0) ajc_ladrilho("aj_wand", 520, 314, 40, 1, 1);
}
static void l1Retomada(int op) {   // voltar ao video: na hora (ligado) ou carregando
  float k = ajcLig(op), f = ajc_fase(6.0f), titulo = ajcSvTr(f, 0.25f, 0.32f) * (1 - ajcSvTr(f, 0.55f, 0.6f));
  float carga = k > 0.5f ? 1.0f : ajcSvTr(f, 0.6f, 0.9f), volta = f > 0.58f ? 1.0f : 0.0f;
  ajc_tv(70, 30, 500, 282, 1);
  l1Video(76, 36, 488, 270, 1 - titulo);
  if (titulo > 0.01f) {
    ajc_ret(76, 36, 488, 270, 8, 0.06f, 0.06f, 0.08f, titulo);
    ajc_cartaz(100, 60, 140, 210, 3, titulo);
    ajc_ret(266, 80, 200, 24, 8, 1, 1, 1, 0.85f * titulo);
    ajc_barras(266, 120, 260, 3, titulo);
    ajc_acento_ret(266, 220, 120, 34, 17, titulo);
    ajc_icone_tinta("aj_play", 290, 237, 14, titulo);
  }
  if (volta > 0 && carga < 0.99f) { ajc_ret(76, 36, 488, 270, 8, 0.03f, 0.03f, 0.04f, 1); ajc_anel(320, 171, 34, carga, 1); }
  if (volta > 0 && k > 0.5f) { float z = 1 - ajcSvTr(f, 0.6f, 0.75f); if (z > 0.01f) ajc_ladrilho("aj_zap", 320, 171, 60, 1, z); }
  ajcChaveCanto(k);
}
static void l1Manter(void) {   // quanto tempo o video pausado fica pronto
  static const char *T[4] = { "2", "5", "10", "30" };
  int v = l1Val(AJ_MANTER_PRAZO, 4), i;
  float f = ajc_fase(5.0f), sx = 150;
  ajc_tv(60, 30, 300, 170, 1);
  l1Video(66, 36, 288, 158, 1);
  ajc_ladrilho("aj_pause", 210, 115, 48, 0, 0.9f);
  ajc_anel(490, 115, 62, v == 4 ? 1.0f : 1.0f - f, 1);
  ajc_icone("aj_clock", 490, 115, 40, 0.9f);
  for (i = 0; i < 4; i++) sx += ajcSelo(T[i], sx, 262, 15, v == i, v == i ? 1.0f : 0.5f) + 12;
  ajcSelo("min", sx, 262, 15, 0, 0.5f);
  sx += ajcLargura("min", 15, 1) + 40;
  ajc_neutro(sx, 258, 50, 36, 18, 1);
  if (v == 4) ajc_acento_ret(sx, 258, 50, 36, 18, 1);
  if (v == 4) ajc_icone_tinta("aj_rotate-cw", sx + 25, 276, 18, 1); else ajc_icone("aj_rotate-cw", sx + 25, 276, 18, 0.5f);
}
static void l1Recarregar(int op) {   // pausa longa: o link venceu; ligado recarrega
  float k = ajcLig(op), f = ajc_fase(6.0f), tempo = ajcSvTr(f, 0.05f, 0.5f), depois = ajcSvTr(f, 0.55f, 0.65f);
  ajc_tv(60, 40, 340, 192, 1);
  l1Video(66, 46, 328, 180, 1);
  ajc_ret(66, 46, 328, 180, 8, 0, 0, 0, 0.4f * (1 - depois * k));
  if (depois < 0.5f || k < 0.5f) ajc_ladrilho("aj_pause", 230, 136, 50, 0, 0.9f);
  ajc_anel(510, 136, 56, tempo, 1);
  ajc_icone("aj_clock", 510, 136, 36, 0.9f);
  if (depois > 0.01f) {
    if (k > 0.5f) { ajc_ladrilho("aj_rotate-cw", 510, 270, 50, 1, depois); ajc_progresso(86, 206, 288, 0.55f, depois); }
    else ajc_ladrilho("aj_triangle-alert", 510, 270, 50, 0, depois);
  }
  ajcChaveCanto(k);
}
static void l1Tunel(void) {   // o video vai direto do decodificador a tela, sem passar pelo app
  int v = l1Val(AJ_TUNNELING, 2);
  float k = v ? 1.0f : 0.0f, f = ajc_fase(2.4f);
  ajc_ladrilho("aj_cpu", 110, 200, 72, 0, 1);
  ajc_ladrilho("aj_layers", 320, 200, 72, 0, 1 - 0.6f * k);
  ajc_ladrilho("aj_tv-minimal-play", 530, 200, 72, 1, 1);
  ajc_ret(150, 199, 130, 3, 1.5f, 1, 1, 1, 0.18f * (1 - k) + 0.05f);
  ajc_ret(360, 199, 130, 3, 1.5f, 1, 1, 1, 0.18f * (1 - k) + 0.05f);
  if (k > 0.5f) {
    ajc_ret(108, 110, 424, 6, 3, C.ar, C.ag, C.ab, 0.5f);
    ajc_ret(108, 110, 6, 54, 3, C.ar, C.ag, C.ab, 0.5f);
    ajc_ret(526, 110, 6, 54, 3, C.ar, C.ag, C.ab, 0.5f);
    ajc_bolinha(111 + 418 * f, 113, 14, 1, 1, 1, 1);
  } else ajc_bolinha(150 + 340 * f + (f > 0.38f ? 80 : 0) * 0, 200.5f, 12, 1, 1, 1, f > 0.38f && f < 0.62f ? 0.2f : 1.0f);
  if (v == 2) ajc_ladrilho("aj_wand", 320, 300, 36, 1, 1);
  ajcChaveCanto(k);
}
static void l1Dv7(int op) {   // o perfil 7 do disco convertido para o 8.1 que a TV toca
  float k = ajcLig(op), f = ajc_fase(4.0f), c = k > 0.5f ? ajcSvTr(f, 0.2f, 0.6f) : 0;
  rTelaHdr(30, 70, 250, 150, 0, 0.45f, 1);
  rTelaHdr(360, 70, 250, 150, k, 0.30f + 0.5f * ajc_onda(2.6f) * k, 1);
  ajcSelo("P7", 130, 244, 15, 0, 1);
  ajc_icone("aj_chevron-right", 320, 145, 24, 0.6f);
  if (k > 0.5f) ajc_bolinha(290 + 60 * c, 145, 10, 1, 1, 1, c < 0.99f ? 1.0f : 0.0f);
  ajcSelo("P8.1", 452, 244, 15, k, 1);
  if (k < 0.5f) ajc_icone("aj_x", 485, 145, 30, 0.6f);
  ajcChaveCanto(k);
}
static void l1AudioOffset(void) {   // a onda do som adiantada ou atrasada em relacao a imagem
  int ms = valor[AJ_AUDIO_OFFSET], i;
  float d = (float)ms / 500.0f * 150.0f, pico = 320 + d, f = ajc_fase(3.0f);
  char t[24];
  ajc_tv(60, 30, 520, 150, 1);
  l1Video(66, 36, 508, 138, 1);
  ajc_ladrilho("aj_clapperboard", 320, 105, 50, 0, 0.6f + 0.4f * (f < 0.2f));
  ajc_ret(319, 30, 2, 290, 1, C.ar, C.ag, C.ab, 0.7f);
  for (i = 0; i < 40; i++) {
    float x = 66 + i * 13, e = (x - pico) / 28.0f, h = 8 + 70 * expf(-e * e) + 6 * ajc_onda(0.7f + 0.05f * i);
    ajc_ret(x, 260 - h * 0.5f, 7, h, 3.5f, 1, 1, 1, 0.55f);
  }
  ajc_icone("aj_volume-2", 40, 260, 20, 0.8f);
  snprintf(t, sizeof t, "%+d ms", ms);
  ajcSelo(t, 320 - ajcLargura(t, 14, 1) * 0.5f - 10, 316, 14, ms != 0, 1);
}
static void l1Player(int op) {   // qual player abre: interno, outro app ou perguntar
  static const char *IC[3] = { "aj_tv-minimal-play", "aj_layers", "aj_list-ordered" };
  int v = l1Val(op, 2), i;
  float f = ajc_fase(4.0f), anda = ajcSvTr(f, 0.2f, 0.5f);
  ajc_cartaz(50, 60, 150, 220, op == AJ_PLAYER_ANIME ? 7 : 1, 1);
  if (op == AJ_PLAYER_ANIME) ajc_ladrilho("aj_sparkles", 90, 96, 40, 1, 1);
  ajc_play(125, 230, 40, 1);
  for (i = 0; i < 3; i++) {
    float y = 50 + i * 92;
    ajc_ladrilho(IC[i], 470, y + 40, 72, i == v, i == v ? 1.0f : 0.45f);
    if (i == v) ajc_foco(434, y + 4, 72, 72, 20, anda);
  }
  ajc_ret(230, 229, 180, 3, 1.5f, 1, 1, 1, 0.18f);
  if (anda > 0.01f && anda < 0.99f) ajc_bolinha(230 + 180 * anda, 230.5f + (50 + v * 92 + 40 - 230) * anda, 12, 1, 1, 1, 1);
}
// Fonte: preferir o idioma do audio / servidor pessoal primeiro. Ligado, a
// linha certa sobe para o topo da lista.
static void l1FonteSobe(int op, int servidor) {
  float k = ajcLig(op), sobe = k;
  float y0 = rYL(0) + 10, y1 = rYL(1) + 10;
  int i;
  for (i = 0; i < 3; i++) {
    float y = i == 0 ? l1Mix(y0, y1, sobe) : i == 1 ? l1Mix(y1, y0, sobe) : rYL(2) + 10;
    float a = (i == 1 && k > 0.5f) || (i == 0 && k < 0.5f) ? 1.0f : 0.6f;
    if (i == 1 && servidor) {
      ajc_neutro(40, y, 520, 52, 12, a);
      ajc_ladrilho("aj_server", 66, y + 26, 34, 1, a);
      ajc_barra(96, y + 16, 150, 0.75f * a); ajc_barra(96, y + 30, 90, 0.35f * a);
      ajcSelo("1080p", 470, y + 14.6f, 12, 0, a);
    } else {
      rAtivo2 = i == 1 && !servidor ? k : 0;
      rLinha(40, y, 520, 52, i == 0 ? "4K" : "1080p", servidor ? NULL : (i == 1 ? "PT" : "EN"), i, a);
    }
  }
  ajc_foco(40, y0, 520, 52, 12, 0.5f + 0.5f * ajc_onda(2.2f));
  ajcChaveCanto(k);
}

// --- despacho ------------------------------------------------------------------------
static int ajcNovaLote1(int sec, int op) {
  (void)sec;
  switch (op) {
    case AJ_NV_ENTRAR: ajcSvServ(SV_CODIGO, "Nuvio", "aj_cloud", "", 5, 0, ""); return 1;
    case AJ_NV_SAIR: ajcSvServ(SV_SAIR, "Nuvio", "aj_cloud", "", 5, 0, ""); return 1;
    case AJ_NV_PERFIL: l1NvPerfil(); return 1;
    case AJ_NV_ADD_SOMAR: l1NvTrazer(0, "aj_puzzle"); return 1;
    case AJ_NV_ADD_TROCAR: l1NvTrazer(1, "aj_puzzle"); return 1;
    case AJ_NV_PLUGINS: l1NvTrazer(0, "aj_plug"); return 1;
    case AJ_NV_ADD_RESTAURAR: l1NvRestaurar(); return 1;
    case AJ_NV_SEGUIR: l1NvSeguir(); return 1;
    case AJ_PERFIL_INFANTIL: l1Infantil(op); return 1;
    case AJ_MINUTAGEM_URL: case AJ_MINUTAGEM_BUSCAR: l1Minutagem(); return 1;
    case AJ_BOTOES_PLAYER: l1Botoes(); return 1;
    case AJ_PULAR_ABERTURA: l1Pular(op, 0.22f, 0.40f, "aj_music"); return 1;
    case AJ_PULAR_RESUMO: l1Pular(op, 0.10f, 0.28f, "aj_rotate-ccw-clock"); return 1;
    case AJ_PULAR_CREDITOS: l1Pular(op, 0.70f, 0.86f, "aj_scroll-text"); return 1;
    case AJ_PROXIMO_AUTO: l1ProximoAuto(op); return 1;
    case AJ_PROXIMO_CONTAGEM: l1Contagem(); return 1;
    case AJ_TELA_ABERTURA: case AJ_ABERTURA_ADDON: case AJ_ABERTURA_FUNDO: case AJ_ABERTURA_ESTILO: l1Abertura(op); return 1;
    case AJ_HDR_UI: l1HdrUi(); return 1;
    case AJ_ESTAT_TAMANHO: case AJ_ESTAT_LADO: l1Estat(op); return 1;
    case AJ_TRADUZ_CRITICAS: l1Traduzir(op, 0); return 1;
    case AJ_DEEPL_CHAVE: l1Traduzir(op, 1); return 1;
    case AJ_BUFFER: l1Buffer(); return 1;
    case AJ_RETOMADA_MORNA: l1Retomada(op); return 1;
    case AJ_MANTER_PRAZO: l1Manter(); return 1;
    case AJ_RECARREGA_PAUSA: l1Recarregar(op); return 1;
    case AJ_TUNNELING: l1Tunel(); return 1;
    case AJ_DV7: l1Dv7(op); return 1;
    case AJ_AUDIO_OFFSET: l1AudioOffset(); return 1;
    case AJ_PLAYER_EXTERNO: case AJ_PLAYER_ANIME: l1Player(op); return 1;
    case AJ_FONTE_IDIOMA_AUDIO: l1FonteSobe(op, 0); return 1;
    case AJ_FONTE_SRV_PRIMEIRO: l1FonteSobe(op, 1); return 1;
  }
  return 0;
}
