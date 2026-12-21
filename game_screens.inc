/* ---------- menu inicial no estilo 8 Ball Pool: barra no topo, cartoes coloridos, mesa embaixo ---------- */
static const int MENU_ORD[9] = { 1, 7, 8, 2, 6, 3, 4, 5, 0 };      /* ordem dos cartoes da esquerda p/ direita (indices dos itens) */
static int menuSlot(int sel)
{
    int k;
    for (k = 0; k < 9; k++) if (MENU_ORD[k] == sel) return k;
    return 0;
}

static void textCF(float cx, float y, float sc, u64 c, const char *t, float maxw)    /* centralizado, encolhe para caber */
{
    float w = tw(sc, t);
    if (w > maxw && w > 0.0f) sc *= maxw / w;
    text(cx - tw(sc, t) * 0.5f, y, sc, c, t);
}

static void drawMenuTop(void)                                        /* barra do topo: jogador, musica e moedas */
{
    char tb[40];
    const char *mn;
    float ax1 = 9.0f, ay1 = 3.0f, ax2 = 49.0f, ay2 = 43.0f, acx = (ax1 + ax2) * 0.5f;
    rect(0, 0, 640, 46, CA(14, 8, 32, 0x74));
    rect(0, 0, 640, 2, CA(255, 255, 255, 0x12));
    rect(0, 46, 640, 48, CA(255, 205, 60, 0x80));
    rect(236, 5, 237, 41, CA(255, 205, 60, 0x40));
    rect(424, 5, 425, 41, CA(255, 205, 60, 0x40));
    /* jogador */
    cham(ax1 - 2.5f, ay1 - 2.5f, ax2 + 2.5f, ay2 + 2.5f, 4.5f, COL(112, 72, 8));
    cham(ax1 - 2.0f, ay1 - 2.0f, ax2 + 2.0f, ay2 + 2.0f, 4.0f, COL(228, 174, 46));
    cham(ax1, ay1, ax2, ay2, 3.0f, COL(40, 78, 128));
    discN(acx, ay1 + 16.0f, 16.0f, CA(255, 255, 255, 0x0c), 14);
    drawChar(charSel[0], acx, ay1 + 26.0f, 0.36f, 0, menuT, 0);
    textFit(60, 7, 0.4f, COL(255, 235, 110), pnames[0], 170.0f);
    sprintf(tb, "VITORIAS: %d", winsBot[0] + winsVs[0]);
    textFit(60, 27, 0.28f, COL(190, 200, 225), tb, 170.0f);
    /* musica */
    discN(254, 31, 4.0f, COL(255, 215, 70), 8);
    rect(257, 14, 259, 31, COL(255, 215, 70));
    rect(259, 14, 267, 18, COL(255, 215, 70));
    text(274, 6, 0.26f, COL(255, 215, 70), "MUSICA");
    mn = (musicState() == 1 && musicCur() >= 0) ? musicName(musicCur()) : musicStatus();
    textFit(274, 23, 0.3f, COL(200, 210, 225), mn, 144.0f);
    /* moedas */
    coinStack(446.0f, 27.0f);
    text(466, 6, 0.26f, COL(255, 215, 70), "MOEDAS");
    sprintf(tb, "%d", shCoins);
    textFit(466, 18, 0.5f, COL(255, 235, 120), tb, 160.0f);
}

static void drawMenuCard(int it, float x, float y, float w, float h, int sel)
{
    static const unsigned char CARD_C[9][6] = {        /* cor do topo (r,g,b) e da base (r,g,b) de cada item */
        {74, 104, 200, 40, 62, 142},                   /* 0 modo treino: azul */
        {92, 206, 60, 40, 140, 34},                    /* 1 jogar: verde */
        {150, 84, 226, 84, 44, 160},                   /* 2 torneio: roxo */
        {40, 196, 196, 18, 120, 134},                  /* 3 player: azul-petroleo */
        {255, 176, 40, 222, 108, 12},                  /* 4 loja: laranja */
        {112, 126, 150, 62, 72, 94},
        {240, 90, 160, 168, 36, 100},                  /* 6 personagem: rosa */
        {236, 70, 80, 142, 26, 64},                    /* 7 SINUCA RUN: vermelho carmim */
        {250, 205, 40, 30, 130, 60} };                 /* 8 LIGA: amarelo e verde (Brasil) */                 /* 5 opcoes: cinza-azulado */
    static const char *L1[9] = { "MODO", "JOGAR", "JOGAR", "PLAYER", "LOJA", "OPCOES", "CRIAR", "SINUCA", "LIGA" };
    static const char *L2[9] = { "TREINO", "PARTIDA", "TORNEIO", "DE MUSICAS", "DE ITENS", "E CREDITOS", "PERSONAGEM", "RUN", "DOS 21" };
    const unsigned char *c = CARD_C[it];
    float pul = 0.5f + 0.5f * sinf(menuT * 0.12f), cx = x + w * 0.5f, y1;
    int k, nb = 6;
    if (sel) {
        rect(x - 8, y - 8, x + w + 8, y + h + 8, CA(255, 225, 90, 0x12 + (int)(0x18 * pul)));
        outlineRect(x - 5, y - 5, x + w + 5, y + h + 5, CA(255, 236, 120, 0x68));
    }
    rect(x + 3, y + 5, x + w + 3, y + h + 6, CA(0, 0, 0, 0x38));                                 /* sombra */
    cham(x - 2, y - 2, x + w + 2, y + h + 2, 6.0f, sel ? COL(255, 236, 120) : COL(14, 12, 30));   /* borda */
    cham(x, y, x + w, y + h, 5.0f, COL(c[3] * 6 / 10, c[4] * 6 / 10, c[5] * 6 / 10));            /* aro escuro */
    for (k = 0; k < nb; k++) {                                                                   /* degrade do cartao */
        float u = k / (nb - 1.0f), ya = y + 3 + (h - 6) * k / nb, yb = y + 3 + (h - 6) * (k + 1) / nb + 1.0f;
        if (yb > y + h - 3) yb = y + h - 3;
        rect(x + 3, ya, x + w - 3, yb, COL(c[0] + (int)((c[3] - c[0]) * u), c[1] + (int)((c[4] - c[1]) * u), c[2] + (int)((c[5] - c[2]) * u)));
    }
    rect(x + 3, y + 3, x + w - 3, y + 3 + h * 0.22f, CA(255, 255, 255, 0x16));                   /* brilho no topo */
    frameR(x + 7, y + 7, x + w - 7, y + h - 7, 1.0f, CA(255, 255, 255, 0x30));                   /* moldura interna */
    if (it == 6) {                                                                              /* icone: bonequinho */
        discN(cx, y + h * 0.24f, sel ? 11.0f : 10.0f, COL(255, 214, 70), 16);
        cham(cx - 15.0f, y + h * 0.35f, cx + 15.0f, y + h * 0.50f, 7.0f, COL(255, 214, 70));
    } else menuIcon(it, cx, y + h * 0.32f, sel ? 1.5f : 1.3f, 1);
    y1 = y + h * 0.60f;
    rect(x + 4.0f, y1 - 5.0f, x + w - 4.0f, y1 + 31.0f, CA(0, 0, 0, 0x30));                     /* faixa escura atras do texto */
    rect(x + 4.0f, y1 - 5.0f, x + w - 4.0f, y1 - 4.0f, CA(255, 255, 255, 0x28));
    textCF(cx + 1.5f, y1 + 2.0f, 0.36f, CA(0, 0, 0, 0x70), L1[it], w - 10.0f);                  /* titulo: mesma fonte em todos os cartoes */
    textCF(cx, y1, 0.36f, COL(255, 255, 255), L1[it], w - 10.0f);
    textCF(cx, y1 + 19.0f, 0.215f, COL(235, 245, 255), L2[it], w - 10.0f);
    if (it == 7 || it == 8) {                                                                    /* etiqueta NOVO */
        cham(x + w - 33.0f, y + 6.0f, x + w - 6.0f, y + 19.0f, 3.0f, COL(255, 210, 60));
        textCF(x + w - 19.5f, y + 8.0f, 0.22f, COL(110, 30, 20), "NOVO", 24.0f);
    }
    if (!sel) rect(x + 3.0f, y + 3.0f, x + w - 3.0f, y + h - 3.0f, CA(0, 0, 20, 0x26));         /* os outros cartoes ficam um pouco mais escuros */
    else tri(cx - 7.0f, y + h + 7.0f, cx + 7.0f, y + h + 7.0f, cx, y + h + 15.0f, COL(255, 225, 90));   /* seta para a caixa de informacoes */
}

static void drawMenuScreen(void)
{
    static const char *ITEM[9] = { "MODO TREINO", "JOGAR", "TORNEIO", "PLAYER DE MUSICAS", "LOJA", "OPCOES", "CRIAR PERSONAGEM", "SINUCA RUN", "LIGA DOS 21" };
    static const char *DESC[9] = { "JOGUE SOZINHO NA MESA, SEM ADVERSARIO, TEMPO OU FALTAS",
                                   "BOLA 8, BRASILEIRA, MINI, SUBITA, CORRIDA E DUELO",
                                   "MATA-MATA COM 16 OU 8 JOGADORES - SO TACO CLASSICO",
                                   "OUCA AS MUSICAS DO SEU PEN DRIVE",
                                   "GASTE SUAS MOEDAS: GIZ, BOLAS, RASTROS, EFEITOS E MOLDURAS",
                                   "SOM, MUSICA, VOLUME, EFEITOS E CREDITOS",
                                   "MONTE O SEU PERSONAGEM: CHAPEU, ROUPA, CALCAO, SAPATO E CORES",
                                   "CORRIDA ROGUELIKE: 3 VIDAS, CARTAS E CHEFES CONTRA O BOT",
                                   "CAMPEONATO ESTILO BRASILEIRAO: 21 PERSONAGENS EM PONTOS CORRIDOS" };
    char buf[48];
    float s1 = sinf(menuT * 0.05f), s2 = sinf(menuT * 0.05f + 2.1f);

    drawBackdrop();

    if (state == S_SETUP) { drawSetupScreen(); return; }
    if (state == S_NAME)  { drawNameScreen();  return; }
    if (state == S_OPTS)  { drawOptionsScreen(); return; }
    if (state == S_BRACKET) { drawBracketScreen(); return; }
    if (state == S_SHOP) { drawShopScreen(); return; }

    if (state == S_CREDITS) {
        u64 pc = COL(255, 200 + (int)(40 * s1), 50 + (int)(30 * s2));
        panel(150, 100, 490, 372);
        uiTitle("CREDITOS");
        rect(200, 150, 440, 152, COL(60,110,90));
        textC(168, 0.42f, COL(190,200,225), "8 BALL REIS - PS2 EDITION");
        textC(214, 0.5f, COL(160,170,190), "CRIADOR");
        textC(236, 1.0f, pc, GAME_AUTHOR);
        rect(230, 286, 410, 288, COL(60,110,90));
        rect(230 + fmodf(menuT * 2.5f, 150.0f), 285, 270 + fmodf(menuT * 2.5f, 150.0f), 289, COL(240,240,200));
        textC(302, 0.5f, COL(160,170,190), "VERSAO");
        textC(324, 0.9f, COL(255,255,255), GAME_VERSION);
        {
            static const int fk[2] = { 0, 1 };
            static const char *const fl[2] = { "OK", "VOLTAR" };
            uiFoot(2, fk, fl);
        }
        return;
    }

    if (state == S_MENU && pScr == 1) { statsDraw(); return; }
    if (state == S_MENU && csEd) { uiTitle("MEU PERSONAGEM"); edDraw(); return; }

    drawMenuTop();

    /* logo */
    {
        float ty = 54.0f + 2.0f * sinf(menuT * 0.06f), sc = 1.0f;
        const char *tt = "8 BALL REIS";
        float x0 = 320.0f - tw(sc, tt) * 0.5f;
        u64 glow = GS_SETREG_RGBAQ(140, 70, 10, 0x40, 0x00);
        u64 tc = COL(255, 200 + (int)(45 * s1), 40 + (int)(30 * s2));
        int e;
        text(x0 + 4, ty + 5, sc, GS_SETREG_RGBAQ(0, 0, 0, 0x60, 0x00), tt);          /* sombra */
        text(x0 - 3, ty - 3, sc, glow, tt); text(x0 + 3, ty - 3, sc, glow, tt);
        text(x0 - 3, ty + 3, sc, glow, tt); text(x0 + 3, ty + 4, sc, glow, tt);
        text(x0, ty, sc, tc, tt);
        text(x0, ty - 1.5f, sc, GS_SETREG_RGBAQ(255, 250, 205, 0x30, 0x00), tt);      /* brilho metalico */
        for (e = 0; e < 2; e++) {                                                    /* bolas 8 nos lados */
            float ex = e ? x0 + tw(sc, tt) + 28.0f : x0 - 28.0f, ey = ty + 14.0f;
            discN(ex + 3, ey + 5, 15.0f, GS_SETREG_RGBAQ(0, 0, 0, 0x30, 0x00), 18);
            discN(ex, ey, 15.0f, COL(12, 12, 18), 18);
            discN(ex - 4.5f, ey - 5.5f, 4.0f, GS_SETREG_RGBAQ(255, 255, 255, 0x40, 0x00), 8);
            discN(ex, ey, 7.5f, COL(245, 245, 245), 14);
            text(ex - tw(0.45f, "8") * 0.5f + 1.0f, ey - 7.0f, 0.45f, COL(10, 10, 14), "8");
        }
        textC(ty + 40.0f, 0.3f, COL(255, 225, 150), "BY " GAME_AUTHOR);
    }

    /* cartoes dos modos + caixa de informacoes */
    {
        static const char *BUL[9][3] = {
            { "A AVENTURA CHEGA EM BREVE", "PERSONAGENS, MESAS E TACOS", "UMA CAMPANHA CONTRA RIVAIS" },
            { "CONTRA O BOT OU UM AMIGO", "6 MODOS DE JOGO", "18 PERSONAGENS, 28 MESAS" },
            { "MATA-MATA: 16 OU 8 JOGADORES", "OITAVAS, QUARTAS, SEMI, FINAL", "PERDEU, ESTA FORA!" },
            { "MP3 E WAV DO PEN DRIVE", "ORDEM ALEATORIA", "" },
            { "GIZ, BOLAS E RASTROS", "EFEITOS DE CACAPA", "TITULOS E MOLDURAS" },
            { "SOM, MUSICA E VOLUME", "EFEITOS E DICAS NA TELA", "CREDITOS DO JOGO" },
            { "CHAPEUS E ROUPAS", "ACESSORIOS", "10 CORES" },
            { "ESCOLHA 1 DE 3 CARTAS A CADA VITORIA", "UM CHEFE A CADA 3 VITORIAS", "O RIVAL APRENDE O SEU JEITO DE JOGAR" },
            { "TODOS CONTRA TODOS: 21 OU 42 RODADAS", "TABELA COM LIBERTADORES E REBAIXAMENTO", "ARTILHEIROS, PREMIOS E VARIAS TEMPORADAS" } };
        static const int fk[2] = { 7, 0 };
        static const char *const fl[2] = { "ESCOLHER", "CONFIRMAR" };
        char mb[160];
        int sl, q;
        const float CW = 64.0f, CG = 3.0f, CY = 136.0f, CH = 132.0f, CX0 = 20.0f;

        for (sl = 0; sl < 9; sl++) {                                  /* o selecionado por ultimo: fica por cima e maior */
            int it = MENU_ORD[sl];
            if (it != menuSel) drawMenuCard(it, CX0 + sl * (CW + CG), CY, CW, CH, 0);
        }
        sl = menuSlot(menuSel);
        drawMenuCard(menuSel, CX0 + sl * (CW + CG) - 4.0f, CY - 10.0f, CW + 8.0f, CH + 14.0f, 1);

        panel(36, 292, 604, 352);
        textCF(320.0f, 298.0f, 0.46f, COL(255, 215 + (int)(30 * s1), 70), ITEM[menuSel], 540.0f);
        textCF(320.0f, 322.0f, 0.3f, COL(150, 220, 255), DESC[menuSel], 540.0f);
        mb[0] = 0;
        for (q = 0; q < 3; q++) {
            char one[40];
            const char *bl = BUL[menuSel][q];
            if (menuSel == 3 && q == 2) { sprintf(one, "%d MUSICAS ENCONTRADAS", musicCount()); bl = one; }
            if (menuSel == 4 && q == 0) { sprintf(one, "VOCE TEM %d MOEDAS", shCoins); bl = one; }
            if (menuSel == 7 && q == 1 && runBest > 0) { sprintf(one, "RECORDE DA SESSAO: %d VITORIAS", runBest); bl = one; }
            if (!bl[0]) continue;
            if (mb[0]) strcat(mb, "  -  ");
            strcat(mb, bl);
        }
        textCF(320.0f, 337.0f, 0.26f, COL(190,200,215), mb, 540.0f);

        rect(36, 392, 604, 393, CA(80, 110, 100, 0x50));
        text(36, 400, 0.28f, COL(215,225,235), "CRIADOR: " GAME_AUTHOR);
        textCF(320.0f, 366.0f, 0.3f, COL(150,225,170), "TRIANGULO: ESTATISTICAS E CONQUISTAS", 500.0f);
        sprintf(buf, "VERSAO %s", GAME_VERSION);
        text(604.0f - tw(0.28f, buf), 400, 0.28f, COL(215,225,235), buf);
        uiFoot(2, fk, fl);
    }
}

/* ---------- pausa (START) ---------- */
static int paused, pauseSel, pauseView;          /* pauseView: 0 = lista, 1 = controles e dicas */
enum { PI_RESUME, PI_REPLAY, PI_SND, PI_MUS, PI_VOL, PI_FX, PI_TIPS, PI_CAM, PI_WB0, PI_GD0, PI_WB1, PI_GD1, PI_PLAYER, PI_CTRL, PI_RESTART, PI_MENU, NPI };

/* linhas visiveis do menu de pausa: as cores do jogador 2 so aparecem no versus */
static int pauseRows(int *v)
{
    int n = 0, k;
    for (k = 0; k < NPI; k++) {
        if (k == PI_WB0 || k == PI_WB1) continue;
        if ((tourney || runOn || lgOn) && k == PI_RESTART) continue;           /* torneio: nao da para reiniciar a partida */            /* cor da bola branca: so no menu Configurar partida */
        if (mode == 1 || k != PI_GD1) v[n++] = k;
    }
    return n;
}
static int plSel;                                /* cursor da lista de musicas */

static void pauseOpen(void) { paused = 1; pauseSel = 0; pauseView = 0; plSel = musicCur() > 0 ? musicCur() : 0; }

/* entrada do player de musicas; devolve 1 quando o jogador quer sair dele */
static int playerInput(u32 pr)
{
    int d = ((pr & PAD_RIGHT) ? 1 : 0) - ((pr & PAD_LEFT) ? 1 : 0);
    {
        int n = musicCount();
        if (pr & (PAD_CIRCLE | PAD_START)) return 1;
        if (n > 0) {
            if (pr & PAD_UP)   plSel = (plSel + n - 1) % n;
            if (pr & PAD_DOWN) plSel = (plSel + 1) % n;
            if (pr & PAD_CROSS)    { musOn = 1; musicSetEnabled(1); musicPlay(plSel); }
            if (pr & PAD_SQUARE)   { musicToggle(); musOn = (musicState() == 1); }
            if (pr & PAD_L1)       { musicNext(-1); plSel = musicCur() >= 0 ? musicCur() : plSel; }
            if (pr & PAD_R1)       { musicNext(1);  plSel = musicCur() >= 0 ? musicCur() : plSel; }
        }
        if (d) { volLvl += d; if (volLvl < 0) volLvl = 0; if (volLvl > 10) volLvl = 10; musicSetVolume(volLvl); }
        if (pr & PAD_TRIANGLE) { musicScan(); plSel = 0; }
    }
    return 0;
}

static void pauseInput(u32 pr)
{
    int d = ((pr & PAD_RIGHT) ? 1 : 0) - ((pr & PAD_LEFT) ? 1 : 0), tog = d || (pr & PAD_CROSS);
    if (pauseView == 1) {
        if (pr & (PAD_CROSS | PAD_CIRCLE | PAD_START)) pauseView = 0;
        return;
    }
    if (pauseView == 2) {                            /* player de musicas */
        if (playerInput(pr)) pauseView = 0;
        return;
    }
    int pv[NPI], pn = pauseRows(pv), row;
    if (pauseSel >= pn) pauseSel = 0;
    if (pr & PAD_UP)   pauseSel = (pauseSel + pn - 1) % pn;
    if (pr & PAD_DOWN) pauseSel = (pauseSel + 1) % pn;
    if (pr & (PAD_START | PAD_CIRCLE)) { paused = 0; return; }
    row = pv[pauseSel];
    switch (row) {
    case PI_GD0: case PI_GD1: if (tog) { int w = row == PI_GD0 ? 0 : 1, dd = d ? d : 1; gdSel[w] = (gdSel[w] + dd + NGD) % NGD; } break;
    case PI_SND:     if (tog) sndOn = !sndOn; break;
    case PI_MUS:     if (tog) { musOn = !musOn; musicSetEnabled(musOn); } break;
    case PI_VOL:     if (d) { volLvl += d; if (volLvl < 0) volLvl = 0; if (volLvl > 10) volLvl = 10; musicSetVolume(volLvl); } break;
    case PI_FX:      if (tog) fxOn = !fxOn; break;
    case PI_TIPS:    if (tog) tipsOn = !tipsOn; break;
    case PI_CAM:     if (tog) camMode = (camMode + (d ? d : 1) + 4) % 4; break;
    case PI_RESUME:  if (pr & PAD_CROSS) paused = 0; break;
    case PI_REPLAY:  if ((pr & PAD_CROSS) && repKeepN > 1) { paused = 0; repLaunch(state); } break;   /* rever a ultima bola que caiu */
    case PI_PLAYER:  if (pr & PAD_CROSS) pauseView = 2; break;
    case PI_CTRL:    if (pr & PAD_CROSS) pauseView = 1; break;
    case PI_RESTART: if (pr & PAD_CROSS) { paused = 0; rs += 7919 + menuT; vsBegin(mode); } break;
    case PI_MENU:    if (pr & PAD_CROSS) { paused = 0; if (tourney) tourneyExit(); menuInit(); state = S_MENU; } break;
    }
}

/* rodape de duas linhas (para telas com muitos botoes): barra mais alta, cada linha centralizada */
static void uiFootRow(float ky, float ty, int n, const int *ks, const char *const *ls)
{
    float tot = 0.0f, x;
    int i;
    for (i = 0; i < n; i++) tot += UIKW[ks[i]] + 6.0f + tw(0.3f, ls[i]) + (i + 1 < n ? 18.0f : 0.0f);
    x = 320.0f - tot * 0.5f;
    for (i = 0; i < n; i++) {
        uiKey(x, ky, ks[i]);
        x += UIKW[ks[i]] + 6.0f;
        text(x, ty, 0.3f, COL(185,195,210), ls[i]);
        x += tw(0.3f, ls[i]) + 18.0f;
    }
}

static void uiFoot2(int n1, const int *k1, const char *const *l1, int n2, const int *k2, const char *const *l2)
{
    rect(0, 398, 640, 448, CA(0, 0, 12, 0x58));
    rect(0, 398, 640, 399, CA(255, 205, 60, 0x44));
    uiFootRow(401, 404, n1, k1, l1);
    uiFootRow(425, 428, n2, k2, l2);
}

static int temBolas(void) { return gmode == GM_8BALL || gmode == GM_MINI || gmode == GM_BR || gmode == GM_PARIMPAR; }
static int tChooser(void)                      /* quem decide agora (0 ou 1) */
{
    if (toss < 3) return 0;
    if (toss == 3) return tWin;
    return (toss == 4 ? tSideDone : tBallDone) ? 1 - tWin : tWin;
}
static void tossFim(void)
{
    int i;
    toss = 0; cur = tWin; lastCur = cur; turnReset = 1; turnCur = -1; botTimer = 0; botPlanned = 0;
    if (brkRight) for (i = 0; i < 16; i++) if (b[i].in) b[i].x = TX0 + TX1 - b[i].x;
    ang = 0; autoAim();
    { char m[48]; sprintf(m, "%s COMECA", pname(cur)); setmsg(m); }
}
static void tossInput(u32 pr)
{
    int bot = mode == 0 && tChooser() == 1;
    if (toss > 3 && bot) { if (++botTimer < 60) return; tSel = rnd() & 1; pr = PAD_CROSS; }
    else if (toss == 3 && bot) { if (++botTimer < 60) return; tSel = temBolas() ? (rnd() & 1) : 0; pr = PAD_CROSS; }
    if (tAnim > 0) {                                  /* moeda no ar e resultado */
        { int oa = tAnim; tAnim += tAnim < 90 ? 2 : 3; if (oa < 90 && tAnim >= 90) SFX(SFX_OK, 80); }   /* cara ou coroa mais rapido: voo 2x e resultado 3x */
        if (tAnim < 170) return;
        tAnim = 0; toss = temBolas() ? 3 : 4; tSideDone = tBallDone = 0; tSel = 0;
        return;
    }
    if (pr & (PAD_LEFT | PAD_RIGHT)) tSel ^= 1;
    if (!(pr & PAD_CROSS)) return;
    botTimer = 0;
    if (toss == 2) {
        tWin = (int)(rnd() & 1) == tSel ? 0 : 1;      /* jogador 1 chama; acertou, ganha */
        tFirst = tSel; tAnim = 1; SFX(SFX_CHALK, 80);
        return;
    }
    else if (toss == 3) {                             /* o vencedor fica com uma escolha, o outro com a outra */
        if (tSel == 0) { tSideDone = 0; tBallDone = 1; toss = 4; }
        else           { tBallDone = 0; tSideDone = 1; toss = 5; }
    }
    else if (toss == 4) {
        brkRight = tSel;
        if (temBolas() && tBallDone) toss = 5; else { tossFim(); return; }
    }
    else {
        int who = tChooser();
        grp[who] = tSel; grp[1 - who] = 1 - tSel;
        if (tSideDone) toss = 4; else { tossFim(); return; }
    }
    tSel = 0;
}
/* ---------- MOEDA do CARA OU COROA: ouro com espessura, serrilha, aro de contas e relevo ----------
   k = largura da face (1 = de frente, perto de 0 = de lado), usada no giro. MR = raio na tela */
static void moFill(float cx, float cy, float k, float MR, const float *p, int n, u64 c)   /* poligono em leque a partir de (0,0) */
{
    int i;
    for (i = 0; i < n; i++) {
        int j = (i + 1) % n;
        tri(cx, cy, cx + p[2*i] * MR * k, cy + p[2*i+1] * MR, cx + p[2*j] * MR * k, cy + p[2*j+1] * MR, c);
    }
}

static void moCabeca(float cx, float cy, float k, float MR, u64 c)     /* CARA: perfil olhando para a esquerda */
{
    static const float P[] = {
         0.02f,-0.60f, -0.20f,-0.55f, -0.33f,-0.41f, -0.36f,-0.23f, -0.34f,-0.15f, -0.49f, 0.06f,
        -0.36f, 0.10f, -0.39f, 0.17f, -0.32f, 0.21f, -0.36f, 0.27f, -0.29f, 0.39f, -0.13f, 0.41f,
        -0.12f, 0.55f, -0.18f, 0.68f,  0.36f, 0.68f,  0.21f, 0.50f,  0.24f, 0.33f,  0.39f, 0.10f,
         0.42f,-0.19f,  0.30f,-0.47f };
    moFill(cx, cy, k, MR, P, (int)(sizeof(P) / sizeof(P[0]) / 2), c);
}

static void moCoroa(float cx, float cy, float k, float MR, u64 c)      /* COROA: faixa, tres pontas altas e duas baixas */
{
#define MX(v) (cx + (v) * MR * k)
#define MY(v) (cy + (v) * MR)
    static const float TX[5] = { -0.56f, -0.30f, 0.0f, 0.30f, 0.56f };
    static const float TY[5] = { -0.28f, -0.20f, -0.50f, -0.20f, -0.28f };
    int i;
    quad(MX(-0.46f), MY(0.08f), MX(0.46f), MY(0.08f), MX(0.44f), MY(0.24f), MX(-0.44f), MY(0.24f), c);
    for (i = 0; i < 5; i++) {
        float bx = -0.46f + 0.23f * i;                       /* base da ponta */
        tri(MX(bx - 0.15f < -0.46f ? -0.46f : bx - 0.15f), MY(0.09f), MX(TX[i]), MY(TY[i]),
            MX(bx + 0.15f > 0.46f ? 0.46f : bx + 0.15f), MY(0.09f), c);
        ell(MX(TX[i]), MY(TY[i]), 0.075f * MR * k, 0.075f * MR, c);
    }
    quad(MX(-0.46f), MY(0.30f), MX(0.46f), MY(0.30f), MX(0.46f), MY(0.42f), MX(-0.46f), MY(0.42f), c);
#undef MX
#undef MY
}

static void moEstrela(float x, float y, float r, u64 c)               /* brilho de 4 pontas */
{
    float w = r * 0.22f;
    quad(x, y - r, x + w, y, x, y + r, x - w, y, c);
    quad(x - r, y, x, y - w, x + r, y, x, y + w, c);
}

/* face: 0 = CARA, 1 = COROA. edge = deslocamento da borda (espessura) em pixels */
static void moDraw(float cx, float cy, float MR, float k, float edge, int face)
{
    int i, nb = MR > 40.0f ? 32 : 20;
    float o = MR * 0.028f;                                   /* deslocamento do relevo */
    if (k < 0.06f) k = 0.06f;
    for (i = 6; i >= 1; i--)                                 /* espessura: fatias da borda */
        ell(cx + edge * i / 6.0f, cy + MR * 0.07f * i / 6.0f, MR * k, MR, (i & 1) ? COL(150, 98, 18) : COL(176, 118, 24));
    for (i = -7; i <= 7; i++) {                              /* serrilha na lateral visivel */
        float yy = i / 8.0f, xx = sqrtf(1.0f - yy * yy) * MR * k * (edge < 0.0f ? -1.0f : 1.0f);
        line(cx + xx, cy + yy * MR, cx + xx + edge, cy + yy * MR + MR * 0.07f, COL(100, 62, 8));
    }
    ell(cx, cy, MR * k, MR, COL(255, 222, 110));               /* aro claro */
    ell(cx + o * k, cy + o, MR * 0.955f * k, MR * 0.955f, COL(196, 140, 32));
    ell(cx, cy, MR * 0.93f * k, MR * 0.93f, COL(240, 188, 52));
    ell(cx, cy, MR * 0.74f * k, MR * 0.74f, COL(186, 132, 28));              /* degrau para o campo central */
    ell(cx + o * k, cy + o, MR * 0.71f * k, MR * 0.71f, COL(232, 180, 48));
    for (i = 0; i < nb; i++) {                               /* aro de contas */
        float a = i * 6.2831853f / nb, bx = cx + cosf(a) * MR * 0.835f * k, by = cy + sinf(a) * MR * 0.835f, rr = MR * 0.038f;
        ell(bx + o * 0.5f * k, by + o * 0.5f, rr * k, rr, COL(160, 108, 20));
        ell(bx, by, rr * k, rr, COL(255, 232, 140));
    }
    if (face == 0) {
        moCabeca(cx + o * k, cy + o, k, MR, COL(150, 100, 16));
        moCabeca(cx - o * k, cy - o, k, MR, COL(255, 240, 170));
        moCabeca(cx, cy, k, MR, COL(255, 208, 76));
        ell(cx - 0.21f * MR * k, cy - 0.15f * MR, 0.045f * MR * k, 0.030f * MR, COL(130, 84, 12));       /* olho */
        line(cx - 0.29f * MR * k, cy - 0.23f * MR, cx - 0.14f * MR * k, cy - 0.22f * MR, COL(150, 100, 16));
        ell(cx + 0.14f * MR * k, cy + 0.02f * MR, 0.070f * MR * k, 0.095f * MR, COL(176, 122, 24));      /* orelha */
        ell(cx + 0.13f * MR * k, cy + 0.02f * MR, 0.038f * MR * k, 0.058f * MR, COL(255, 222, 112));
        for (i = 0; i < 7; i++) {                            /* coroa de louros: folhas separadas em pares */
            float a = -2.45f + i * 0.45f, lx = 0.04f + cosf(a) * 0.38f, ly = -0.17f + sinf(a) * 0.38f;
            float tx = -sinf(a), ty = cosf(a), nx = cosf(a), ny = sinf(a), s;
            for (s = -1.0f; s <= 1.0f; s += 2.0f) {
                float ex = lx + tx * 0.13f + nx * s * 0.085f, ey = ly + ty * 0.13f + ny * s * 0.085f;   /* ponta da folha */
                float mx = (lx + ex) * 0.5f, my = (ly + ey) * 0.5f, dx = (ey - ly) * 0.24f, dy = (lx - ex) * 0.24f;
                quad(cx + lx * MR * k, cy + ly * MR, cx + (mx + dx) * MR * k, cy + (my + dy) * MR,
                     cx + ex * MR * k, cy + ey * MR, cx + (mx - dx) * MR * k, cy + (my - dy) * MR, COL(150, 100, 14));
            }
        }
    } else {
        moCoroa(cx + o * k, cy + o, k, MR, COL(150, 100, 16));
        moCoroa(cx - o * k, cy - o, k, MR, COL(255, 240, 170));
        moCoroa(cx, cy, k, MR, COL(255, 208, 76));
        ell(cx, cy + 0.16f * MR, 0.075f * MR * k, 0.060f * MR, COL(200, 36, 52));                       /* joias */
        ell(cx - 0.27f * MR * k, cy + 0.16f * MR, 0.050f * MR * k, 0.045f * MR, COL(40, 100, 220));
        ell(cx + 0.27f * MR * k, cy + 0.16f * MR, 0.050f * MR * k, 0.045f * MR, COL(40, 100, 220));
        ell(cx - 0.02f * MR * k, cy + 0.14f * MR, 0.022f * MR * k, 0.018f * MR, COL(255, 190, 200));
    }
    ell(cx - 0.40f * MR * k, cy - 0.48f * MR, 0.24f * MR * k, 0.12f * MR, CA(255, 255, 255, 0x30));     /* reflexo */
    ell(cx - 0.45f * MR * k, cy - 0.52f * MR, 0.09f * MR * k, 0.05f * MR, CA(255, 255, 255, 0x60));
}

static void tossDraw(void)
{
    static const char *const T[5] = { "FORMATO DA PARTIDA", "JOGADOR 1: CARA OU COROA?", "O QUE VOCE QUER ESCOLHER?", "DE QUE LADO SAI?", "QUAL GRUPO DE BOLAS?" };
    static const char *const O[5][2] = { { "1 X 1", "2 X 2" }, { "CARA", "COROA" }, { "LADO", "BOLA" }, { "ESQUERDA", "DIREITA" }, { "GRUPO 1", "GRUPO 2" } };
    char buf[64];
    int i;
    if (tAnim > 0) {
        int face = tWin == 0 ? tFirst : 1 - tFirst, f = face;
        float u = tAnim < 90 ? tAnim / 90.0f : 1.0f, hop = sinf(u * 3.14159f);
        float a = u * 3.14159f * 12.0f, c = tAnim < 90 ? cosf(a) : 1.0f;
        float y = 244.0f - 95.0f * hop, MR = 58.0f + 6.0f * hop, edge = tAnim < 90 ? 10.0f * sinf(a) : 0.0f;
        if (tAnim >= 90 && tAnim < 110) y -= 14.0f * sinf((tAnim - 90) * 3.14159f / 20.0f);    /* quique ao cair */
        if (c < 0.0f) f = 1 - face;
        panel(90, 80, 550, 368);
        if (tAnim >= 90) {                                   /* raios de luz atras da moeda */
            for (i = 0; i < 12; i++) {
                float ra = i * 0.5235988f + (tAnim - 90) * 0.008f;
                tri(320.0f, 244.0f, 320.0f + cosf(ra - 0.10f) * 108.0f, 244.0f + sinf(ra - 0.10f) * 108.0f,
                    320.0f + cosf(ra + 0.10f) * 108.0f, 244.0f + sinf(ra + 0.10f) * 108.0f, CA(255, 215, 90, 0x14));
            }
        }
        ell(320.0f, 310.0f, 52.0f - 24.0f * hop, 7.0f - 3.0f * hop, CA(0, 0, 0, 0x48));
        moDraw(320.0f, y, MR, fabsf(c), edge, f);
        if (tAnim >= 90) {
            static const float SP[6][2] = { {-92,-34}, {86,-50}, {-70,42}, {96,26}, {-118,8}, {60,-72} };
            for (i = 0; i < 6; i++) {
                float tw1 = 0.5f + 0.5f * sinf(tAnim * 0.16f + i * 1.9f);
                moEstrela(320.0f + SP[i][0], 244.0f + SP[i][1], 3.0f + 7.0f * tw1, CA(255, 245, 190, 0x70));
            }
            sprintf(buf, "DEU %s! %s GANHOU", face ? "COROA" : "CARA", pname(tWin));
            textCF(320.0f, 336.0f, 0.42f, COL(255,255,255), buf, 430.0f);
        }
        return;
    }
    panel(90, 140, 550, toss == 2 ? 352.0f : 310.0f);
    if (duo) textCF(320.0f, 118.0f, 0.34f, COL(255,255,255), mode == 0 ? "TIME 1: JOGADOR 1+3   X   TIME 2: BOT 1+2" : "TIME 1: JOGADOR 1+3   X   TIME 2: JOGADOR 2+4", 450.0f);
    if (toss == 2 && tourney) sprintf(buf, "%s: CARA OU COROA?", pname(0));
    else strcpy(buf, T[toss - 1]);
    textCF(320.0f, 156.0f, 0.42f, COL(255,215,60), buf, 430.0f);
    if (toss > 2) { sprintf(buf, "%s GANHOU O SORTEIO - VEZ DE %s", pname(tWin), pname(tChooser())); textCF(320.0f, 188.0f, 0.3f, COL(150,220,255), buf, 430.0f); }
    if (toss == 2) {                                         /* as duas faces; a escolhida cresce, sobe e desce */
        static int moT;
        moT++;
        for (i = 0; i < 2; i++) {
            int sel = tSel == i;
            float x = 215.0f + i * 210.0f, y = 222.0f + (sel ? 2.5f * sinf(moT * 0.09f) : 0.0f);
            if (sel) ell(x, 222.0f, 41.0f, 41.0f, CA(255, 215, 90, 0x30));
            moDraw(x, y, sel ? 34.0f : 28.0f, 1.0f, 0.0f, i);
            if (!sel) ell(x, y, 29.0f, 29.0f, CA(20, 10, 40, 0x38));
        }
    }
    for (i = 0; i < 2; i++) {
        float by = toss == 2 ? 266.0f : 220.0f;
        const char *o = O[toss - 1][i];
        if (toss == 5) o = gmode == GM_PARIMPAR ? (i ? "IMPARES" : "PARES") : (gmode == GM_BR ? (i ? "COR 2" : "COR 1") : (i ? "LISTRADAS" : "LISAS"));
        cham(120.0f + i * 210.0f, by, 310.0f + i * 210.0f, by + 42.0f, 6.0f, tSel == i ? COL(160,110,20) : COL(40,36,70));
        textCF(215.0f + i * 210.0f, by + 12.0f, 0.38f, COL(255,255,255), o, 170.0f);
    }
    textCF(320.0f, toss == 2 ? 324.0f : 282.0f, 0.28f, COL(190,200,215), "ESQUERDA / DIREITA E X", 430.0f);
}

static void drawPause(void)
{
    static const char *LB[NPI] = { "CONTINUAR", "REPLAY", "SOM (EFEITOS)", "MUSICA", "VOLUME DA MUSICA", "EFEITOS", "DICAS NA TELA", "CAMERA", "", "", "", "",
                                   "PLAYER DE MUSICAS", "CONTROLES E DICAS", "REINICIAR PARTIDA", "MENU PRINCIPAL" };
    char buf[32];
    int i;
    rect(0, 0, 640, 448, GS_SETREG_RGBAQ(0, 0, 0, 0x60, 0x00));

    if (pauseView == 2) {                            /* player de musicas */
        static const int fa[4] = { 6, 0, 3, 8 };
        static const char *const fla[4] = { "ESCOLHER", "TOCAR", "PAUSAR", "FAIXA" };
        static const int fb2[3] = { 7, 2, 1 };
        static const char *const flb[3] = { "VOLUME", "PROCURAR", "VOLTAR" };
        int n = musicCount(), top, rows = 8;
        char b[96];
        uiTitle("MUSICAS");
        panel(40, 46, 600, 390);
        snprintf(b, sizeof b, "%s   VOLUME %d%%", musicStatus(), volLvl * 10);
        textCF(320, 56, 0.34f, COL(150,220,255), b, 500.0f);
        if (musicSource()[0]) { snprintf(b, sizeof b, "PASTA: %s", musicSource()); textCF(320, 74, 0.28f, COL(140,150,165), b, 500.0f); }
        rect(64, 92, 576, 93, CA(120, 140, 160, 0x50));
        if (n == 0) {
            textCF(320, 128, 0.4f, COL(255,235,170), "COLOQUE SUAS MUSICAS (MP3 OU WAV)", 520.0f);
            textCF(320, 154, 0.4f, COL(255,235,170), "NA PASTA MUSIC DO PEN DRIVE OU HD USB", 520.0f);
            textCF(320, 180, 0.4f, COL(255,235,170), "(OU AO LADO DO JOGO, EM UMA PASTA MUSIC)", 520.0f);
            textCF(320, 226, 0.34f, COL(190,200,215), "ESPERE UNS SEGUNDOS E APERTE TRIANGULO PARA PROCURAR", 520.0f);
        } else {
            int i;
            top = plSel - rows / 2; if (top > n - rows) top = n - rows; if (top < 0) top = 0;
            for (i = 0; i < rows && top + i < n; i++) {
                int k = top + i;
                float y = 106.0f + i * 29.0f;
                u64 tc = (k == plSel) ? COL(255,240,150) : COL(175,185,195);
                if (k == plSel) selBar(52, 588, y, 22);
                if (k == musicCur() && musicState() == 1) tri(88, y + 1, 88, y + 15, 99, y + 8, COL(90,255,130));
                else if (k == musicCur()) rect(88, y + 1, 96, y + 15, COL(255,200,70));
                snprintf(b, sizeof b, "%d. %s", k + 1, musicName(k));
                textFit(112, y, 0.45f, tc, b, 460.0f);
            }
            snprintf(b, sizeof b, "%d / %d", plSel + 1, n);
            text(576 - tw(0.3f, b), 352, 0.3f, COL(140,150,165), b);
        }
        uiFoot2(4, fa, fla, 3, fb2, flb);
        return;
    }
    if (pauseView == 1) {
        static const int fk[3] = { 0, 1, 4 };
        static const char *const fl[3] = { "", "", "VOLTAR" };
        static const char *K[] = { "ESQ/DIR", "L1/R1", "X", "O", "L2/R2", "CIMA/BAIXO", "TRIANGULO", "QUADRADO", "SELECT", "BOLA NA MAO", "START" };
        static const char *V[] = {
            "GIRAR A MIRA", "AJUSTE FINO LENTO (PRECISAO)", "BARRA DE FORCA; X DE NOVO DISPARA", "CANCELAR A TACADA",
            "EFEITO LATERAL NA BRANCA", "ROLA (CIMA) / PUXA (BAIXO)", "PULO: A BRANCA SOBE E PASSA POR CIMA", "PASSAR GIZ NO TACO", "TROCAR DE TACO", "SETAS MOVEM A BRANCA, X CONFIRMA", "PAUSAR O JOGO"
        };
        static const char *T[] = {
            "PULO: MAIS FORCA E TACO COM EFEITO ALTO = PULO MAIS ALTO",
            "BARRA DE FORCA: APERTE X QUANDO ELA ESTIVER NO ALTO",
            "TACO SNIPER: LASER MOSTRA A TACADA INTEIRA, MAS BATE FRACO",
            "BRASILEIRA: SE VOCE ERRAR, O ADVERSARIO TIRA UMA BOLA DELE",
            "BRANCA NA CACAPA NA BRASILEIRA = DERROTA NA HORA"
        };
        uiTitle("CONTROLES");
        panel(30, 46, 610, 394);
        for (i = 0; i < 11; i++) {
            float y = 54.0f + i * 17.0f;
            if (i & 1) rect(40, y - 3, 600, y + 14, CA(255,255,255,0x0c));
            text(56, y, 0.38f, COL(255,230,110), K[i]);
            text(200, y, 0.38f, COL(225,230,240), V[i]);
        }
        uiSection(52, 588, 250, COL(255,190,110), "DICAS");
        for (i = 0; i < 5; i++) textFit(56, 270.0f + i * 22.0f, 0.34f, COL(190,200,215), T[i], 530.0f);
        uiFoot(3, fk, fl);
        return;
    }

    {
        static const int fk[4] = { 6, 7, 0, 1 };
        static const char *const fl[4] = { "ESCOLHER", "MUDAR", "OK", "CONTINUAR" };
        int pv[NPI], pn = pauseRows(pv), row;
        float sp = pn > 12 ? 22.0f : (pn > 10 ? 25.0f : 29.5f);
        float bh = sp - 7.5f;
        if (bh > 22.0f) bh = 22.0f;
        uiTitle("PAUSADO");
        panel(110, 46, 530, 396);
        if (pauseSel >= pn) pauseSel = 0;
        for (i = 0; i < pn; i++) {
            float y = 62.0f + i * sp;
            int sel = (i == pauseSel);
            u64 tc = sel ? COL(255,240,150) : COL(180,190,200);
            char lb[24];
            row = pv[i];
            if (sel) selBar(118, 522, y, bh);
            if (row == PI_WB0 || row == PI_WB1) sprintf(lb, mode == 0 ? "BOLA BRANCA" : "BRANCA J%d", row == PI_WB0 ? 1 : 2);
            else if (row == PI_GD0 || row == PI_GD1) sprintf(lb, mode == 0 ? "LINHA GUIA" : "GUIA J%d", row == PI_GD0 ? 1 : 2);
            else strcpy(lb, LB[row]);
            text(152, y + 1, 0.46f, tc, lb);
            switch (row) {
            case PI_SND:  uiToggle(510, y - 1, sndOn, "LIGADO", "DESLIGADO"); break;
            case PI_MUS:  uiToggle(510, y - 1, musOn, "LIGADA", "DESLIGADA"); break;
            case PI_FX:   uiToggle(510, y - 1, fxOn, "LIGADOS", "DESLIGADOS"); break;
            case PI_TIPS: uiToggle(510, y - 1, tipsOn, "LIGADAS", "DESLIGADAS"); break;
            case PI_CAM:  uiChoice(510, y - 1, CAM_NAME[camMode]); break;
            case PI_VOL: {
                int q;
                for (q = 0; q < 10; q++) {
                    float bx = 380.0f + q * 13.0f;
                    rect(bx, y + 1, bx + 10, y + 17, q < volLvl ? COL(255, 205 - q * 6, 60) : COL(40,46,60));
                }
                sprintf(buf, "%d%%", volLvl * 10);
                text(372 - tw(0.34f, buf), y + 3, 0.34f, COL(255,255,255), buf);
                break; }
            case PI_WB0: case PI_WB1: case PI_GD0: case PI_GD1: {
                int w = (row == PI_WB0 || row == PI_GD0) ? 0 : 1, isWb = (row == PI_WB0 || row == PI_WB1);
                sprintf(buf, "< %s >", isWb ? WB_NAME[wbSel[w]] : GD_NAME[gdSel[w]]);
                text(510 - tw(0.4f, buf), y + 2, 0.4f, COL(255,255,255), buf);
                drawSwatch(isWb ? 0 : 1, isWb ? wbSel[w] : gdSel[w], 510 - tw(0.4f, buf) - (isWb ? 14 : 20), y + 8);
                break; }
            case PI_RESUME: break;
            default:
                text(510 - tw(0.46f, ">"), y + 1, 0.46f, COL(255,230,60), ">");
                break;
            }
        }
        row = pv[pauseSel];
        if (row == PI_REPLAY)
            textC(404, 0.3f, repKeepN > 1 ? COL(150,220,255) : COL(255,190,120), repKeepN > 1 ? "X: REVER A ULTIMA BOLA QUE CAIU" : "AINDA NAO CAIU NENHUMA BOLA");
        else if (row == PI_SND)
            textC(404, 0.3f, COL(255,190,120), musicReady() ? "EFEITOS SONOROS ATIVOS" : musicStatus());
        else if (row == PI_MUS || row == PI_VOL || row == PI_PLAYER)
            textC(404, 0.3f, COL(150,220,255), musicStatus());
        else if (row == PI_CAM)
            textC(404, 0.3f, COL(150,220,255), "3D: PERSPECTIVA | NORMAL: DE CIMA | 1A PESSOA: DA BOLA BRANCA");
        else if (row == PI_GD0 || row == PI_GD1) {
            int w = (row == PI_GD0) ? 0 : 1;
            char hb[64];
            if (mode == 0) strcpy(hb, "A COR DA LINHA MUDA NA HORA");
            else sprintf(hb, "COR DE %s: VALE QUANDO E A VEZ DELE", pnames[w]);
            textC(404, 0.3f, COL(150,220,255), hb);
        }
        uiFoot(4, fk, fl);
    }
}

static void drawChalkFx(float bx, float by, float d0)
{
    chalkFxAt(bx - cosf(ang) * d0, by - sinf(ang) * d0, ang, chalkAnim, shEq[SC_GIZ]);
}

static void drawRewind(void)
{
    float pulse = 0.5f + 0.5f * sinf(menuT * 0.12f);
    rect(0, 0, 640, 448, CA(10, 14, 40, 0x50));
    hbox(110, 150, 530, 300, CA(120, 200, 255, 0x90), CA(12, 16, 38, 0x60));
    ringN(320, 180, 14.0f + 2.0f * pulse, 2.0f, 28, CA(255, 214, 90, 0x90));
    line(320, 180, 320, 170, CA(255, 214, 90, 0xa0));
    line(320, 180, 328, 184, CA(120, 200, 255, 0xa0));
    textC(204, 0.44f, COL(255,214,90), "MESTRE DO TEMPO");
    textC(228, 0.3f, COL(255,150,130), tmNote);
    textC(246, 0.3f, COL(215,220,232), "VOLTAR NO TEMPO E REFAZER A JOGADA?");
    text(190, 272, 0.4f, tmSel == 0 ? COL(110,255,140) : COL(130,138,155), tmSel == 0 ? "> SIM" : "  SIM");
    text(350, 272, 0.4f, tmSel == 1 ? COL(255,120,110) : COL(130,138,155), tmSel == 1 ? "> NAO" : "  NAO");
    textC(290, 0.24f, COL(150,155,170), "SETAS ESCOLHEM   X CONFIRMA");
}

/* POLICIAL / COVEIRO: marcas na mesa (algemas na bola presa, alvo das algemas, fantasma da ressuscitada e a sirene) */
static void drawCuffs(float x, float y, int al)
{
    ringN(x - 4.2f, y, 4.4f, 1.8f, 14, CA(236, 238, 246, al));
    ringN(x + 4.2f, y, 4.4f, 1.8f, 14, CA(236, 238, 246, al));
    line(x - 1.0f, y, x + 1.0f, y, CA(150, 158, 176, al));
}
static void drawCopMarks(void)
{
    int rb = (menuT / 8) & 1;
    if (state != S_REPLAY && lockBall > 0 && b[lockBall].in) {      /* bola presa: aro vermelho/azul e algemas por cima */
        float x = b[lockBall].x, y = b[lockBall].y, pu = 1.2f * sinf(menuT * 0.25f);
        ringN(x, y, BALL_R + 2.6f + pu, 2.2f, 22, rb ? CA(255, 60, 70, 0xa0) : CA(80, 140, 255, 0xa0));
        discN(x, y, BALL_R * 0.62f, CA(20, 24, 40, 0x90), 12);
        drawCuffs(x, y, 0xd0);
    }
    if (state != S_REPLAY && cornBall > 0 && b[cornBall].in) {      /* CHAPOLIN: bola paralisada pela corneta (aro amarelo/vermelho e um Z) */
        float x = b[cornBall].x, y = b[cornBall].y, pu = 1.2f * sinf(menuT * 0.25f);
        ringN(x, y, BALL_R + 2.6f + pu, 2.2f, 22, rb ? CA(255, 214, 40, 0xa0) : CA(255, 80, 60, 0xa0));
        discN(x, y, BALL_R * 0.62f, CA(20, 24, 40, 0x90), 12);
        line(x - 3.0f, y - 3.0f, x + 3.0f, y - 3.0f, CA(255, 255, 255, 0xc0));
        line(x + 3.0f, y - 3.0f, x - 3.0f, y + 3.0f, CA(255, 255, 255, 0xc0));
        line(x - 3.0f, y + 3.0f, x + 3.0f, y + 3.0f, CA(255, 255, 255, 0xc0));
    }
    if (state == S_AIM && !isBot() && abilArm && curAb() == AB_MARRETA && chOpen && chSel == 0 && copTgt > 0 && b[copTgt].in) {   /* alvo da corneta */
        float bx = b[copTgt].x, by = b[copTgt].y, bob = 3.0f * sinf(menuT * 0.2f);
        ringN(bx, by, BALL_R + 3.5f, 1.8f, 24, CA(255, 214, 40, 0x7c));
        ringN(bx, by, BALL_R + 6.5f + bob * 0.4f, 1.2f, 24, CA(255, 214, 40, 0x40));
        tri(bx - 6, by - BALL_R - 18 - bob, bx + 6, by - BALL_R - 18 - bob, bx, by - BALL_R - 9 - bob, COL(255,214,40));
    }
    if (state == S_AIM && !isBot() && abilArm && curAb() == AB_ILUSIONISTA && ilOpen && ilSel <= 1) {   /* alvo da TROCA / da CARTOLA */
        int tg = ilSel == 0 ? ilTgt : copTgt;
        if (tg > 0 && b[tg].in) {
            float bx = b[tg].x, by = b[tg].y, bob = 3.0f * sinf(menuT * 0.2f);
            ringN(bx, by, BALL_R + 3.5f, 1.8f, 24, CA(200, 110, 255, 0x7c));
            ringN(bx, by, BALL_R + 6.5f + bob * 0.4f, 1.2f, 24, CA(200, 110, 255, 0x40));
            tri(bx - 6, by - BALL_R - 18 - bob, bx + 6, by - BALL_R - 18 - bob, bx, by - BALL_R - 9 - bob, COL(200,110,255));
            if (ilSel == 0) line(b[0].x, b[0].y, bx, by, CA(200, 110, 255, 0x50));
        }
    }
    if (trocaT > 0 && state != S_REPLAY) {                                    /* TROCA: aneis roxos nos dois lugares */
        float u = 1.0f - trocaT / 40.0f, fl = trocaT / 40.0f;
        ringN(trocaAX, trocaAY, 6.0f + u * 26.0f, 2.4f, 24, CA(200, 110, 255, (int)(0x78 * fl)));
        ringN(trocaBX, trocaBY, 6.0f + u * 26.0f, 2.4f, 24, CA(255, 230, 120, (int)(0x78 * fl)));
    }
    if (state == S_AIM && !isBot() && abilArm && curAb() == AB_CONSTRUTOR && conOpen && conSel == 0 && copTgt > 0 && b[copTgt].in) {   /* alvo e previa da parede */
        float bx = b[copTgt].x, by = b[copTgt].y, bob = 3.0f * sinf(menuT * 0.2f), wx[BLK_MAX], wy[BLK_MAX];
        int k;
        ringN(bx, by, BALL_R + 3.5f, 1.8f, 24, CA(255, 170, 50, 0x7c));
        ringN(bx, by, BALL_R + 6.5f + bob * 0.4f, 1.2f, 24, CA(255, 170, 50, 0x40));
        tri(bx - 6, by - BALL_R - 18 - bob, bx + 6, by - BALL_R - 18 - bob, bx, by - BALL_R - 9 - bob, COL(255,170,50));
        blkWallPos(copTgt, wx, wy);
        for (k = 0; k < BLK_MAX; k++) {
            rect(wx[k] - BLK_H, wy[k] - BLK_H, wx[k] + BLK_H, wy[k] + BLK_H, CA(255, 170, 50, 0x30));
            outlineRect(wx[k] - BLK_H, wy[k] - BLK_H, wx[k] + BLK_H, wy[k] + BLK_H, COL(255, 170, 50));
        }
    }
    if (state != S_REPLAY && blkN > 0) {                              /* CONSTRUTOR: blocos de tijolo */
        int k;
        for (k = 0; k < blkN; k++) {
            float x = blkX[k], y = blkY[k], h = BLK_H;
            rect(x - h + 2.0f, y - h + 3.0f, x + h + 2.0f, y + h + 3.0f, CA(0, 0, 0, 0x40));          /* sombra */
            rect(x - h, y - h, x + h, y + h, COL(176, 92, 58));
            rect(x - h, y - h, x + h, y - h + 3.0f, COL(214, 128, 88));                               /* topo claro */
            rect(x - h, y + h - 3.0f, x + h, y + h, COL(120, 58, 38));                                /* base escura */
            line(x - h, y, x + h, y, CA(60, 28, 18, 0xd0));                                           /* argamassa */
            line(x, y - h, x, y, CA(60, 28, 18, 0xd0));
            line(x - h * 0.5f, y, x - h * 0.5f, y + h, CA(60, 28, 18, 0xd0));
            line(x + h * 0.5f, y, x + h * 0.5f, y + h, CA(60, 28, 18, 0xd0));
            outlineRect(x - h, y - h, x + h, y + h, COL(70, 34, 24));
        }
    }
    if (state == S_AIM && !isBot() && abilArm && curAb() == AB_POLICIAL && copSel == 0 && copTgt > 0 && b[copTgt].in) {   /* alvo das algemas */
        float bx = b[copTgt].x, by = b[copTgt].y, bob = 3.0f * sinf(menuT * 0.2f);
        ringN(bx, by, BALL_R + 3.5f, 1.8f, 24, CA(255, 230, 60, 0x7c));
        ringN(bx, by, BALL_R + 6.5f + bob * 0.4f, 1.2f, 24, CA(255, 230, 60, 0x40));
        tri(bx - 6, by - BALL_R - 18 - bob, bx + 6, by - BALL_R - 18 - bob, bx, by - BALL_R - 9 - bob, COL(255,230,60));
        drawCuffs(bx, by, 0xa0);
    }
    if (ghostBall > 0 && b[ghostBall].in && (state == S_ROLL || state == S_STRIKE)) {   /* ressuscitada: fantasma (a branca passa por ela) */
        float gx = b[ghostBall].x, gy = b[ghostBall].y, pu = 1.5f * sinf(menuT * 0.3f);
        ringN(gx, gy, BALL_R + 2.5f + pu, 1.6f, 22, CA(150, 255, 170, 0x90));
        discN(gx, gy, BALL_R + 1.0f, CA(150, 255, 170, 0x18), 16);
    }
    if (chiqOn && (state == S_AIM || state == S_ROLL))               /* CHAPOLIN: aviso da chiquitolina */
        textC(88, 0.28f, COL(255,235,90), "CHIQUITOLINA! BOLAS DO ADVERSARIO PEQUENAS E LENTAS");
    if (state == S_AIM && !isBot() && sirenT[cur]) {                /* SIRENE sobre quem esta mirando */
        u64 sc = rb ? CA(255, 50, 60, 0x50) : CA(70, 130, 255, 0x50);
        {   int was = camOn; camOn = 0;                              /* bordas da tela: planas */
            rect(0, 0, 640, 8, sc); rect(0, 440, 640, 448, sc); rect(0, 0, 8, 448, sc); rect(632, 0, 640, 448, sc);
            camOn = was; }
        textC(74, 0.34f, rb ? COL(255,110,120) : COL(130,175,255), "SIRENE! SEM LINHA GUIA");
    }
}

static void drawBats(void)
{
    int k;
    if (!batOn) return;
    for (k = 0; k < NBAT; k++) {
        float hv = (state == S_ROLL) ? 0.0f : 2.5f * sinf(menuT * 0.12f + k * 1.7f);
        float fl = sinf(menuT * 0.45f + k * 2.1f);
        float x = batX[k], y = batY[k] + hv;
        discN(x + 2.0f, y + 7.0f, 7.0f, CA(0, 0, 0, 0x30), 10);      /* sombra */
        batShape(x, y, 1.1f, fl, 0xe0);
        disc(x - 1.6f, y - 0.5f, 0.9f, CA(255, 40, 40, 0xe0));
        disc(x + 1.6f, y - 0.5f, 0.9f, CA(255, 40, 40, 0xe0));
    }
}

/* ---------- TELA DE VERSUS (no estilo do 8 Ball Pool: retratos em moldura, VS dourado, nome e premio embaixo) ---------- */
static void drawVsScreen(void)
{
    float tt = (float)vsT, p, e, ex, cxs[2], ty = 98.0f, S = 124.0f, tv = tt - 16.0f, ve, vsc, wv;
    int pl, prize = prizeWin();
    char buf[64];
    const TableDef *T = &TABLES[(tourney && tTable >= 0) ? tTable : tableSel];
    static const int ks[1] = { 0 };
    static const char *const ls[1] = { "COMECAR" };

    drawBackdropEx(0);                                                   /* o mesmo cenario dos menus: por do sol, cidade e mesa */
    p = tt / 24.0f; if (p > 1.0f) p = 1.0f; e = 1.0f - (1.0f - p) * (1.0f - p) * (1.0f - p);
    ex = (1.0f - e) * 260.0f;
    cxs[0] = 160.0f - ex; cxs[1] = 480.0f + ex;

    /* titulo: mesa (e fase do torneio / modo) */
    {
        const char *tn = T->name;
        float al = e;
        if (tourney) sprintf(buf, "TORNEIO - %s", tRoundName(tRound)); else strcpy(buf, GMN[gmode]);
        textC(12.0f, 0.34f, CA(255, 235, 150, (int)(0x80 * al)), buf);
        textC(28.0f, 0.8f + 0.02f * sinf(tt * 0.1f), COL(255, 215, 70), tn);
        sprintf(buf, mode == 0 ? "CONTRA O BOT - %s" : "2 JOGADORES", LVL_NAME[botLevel]);
        textC(62.0f, 0.3f, COL(200, 210, 232), buf);
    }

    for (pl = 0; pl < 2; pl++) {
        float cx = cxs[pl], y2 = ty + S;
        const char *nm = pname(pl);
        float w;
        vsPortrait(pl, cx, ty, S, 0, vsT, 0, 0.0f);
        /* nome */
        vsStrip(cx, y2 + 14.0f, y2 + 38.0f, 190.0f);
        w = tw(0.55f, nm); if (w > 150.0f) w = 150.0f;
        textFit(cx - w * 0.5f, y2 + 18.0f, 0.55f, COL(255, 255, 255), nm, 150.0f);
        /* premio de quem ganhar */
        vsStrip(cx, y2 + 42.0f, y2 + 66.0f, 190.0f);
        sprintf(buf, "%d", prize);
        w = tw(0.55f, buf) + 26.0f;
        text(cx - w * 0.5f, y2 + 46.0f, 0.55f, COL(255, 215, 70), buf);
        vsCoin(cx - w * 0.5f + tw(0.55f, buf) + 14.0f, y2 + 54.0f, 8.0f);
        if (pl == 1 && mode == 0) {                                      /* personalidade do BOT */
            sprintf(buf, "ESTILO: %s", STY_NAME[botStyle()]);
            textFit(cx - 95.0f, y2 + 72.0f, 0.34f, COL(255, 180, 120), buf, 190.0f);
            textFit(cx - 95.0f, y2 + 88.0f, 0.24f, COL(215, 205, 190), STY_DESC[botStyle()], 190.0f);
        }
    }

    /* centro: VS dourado e a mesa numa caixinha escura */
    cham(284, ty + S * 0.5f + 8, 356, ty + S * 0.5f + 80, 6.0f, COL(28, 30, 40));
    cham(286, ty + S * 0.5f + 10, 354, ty + S * 0.5f + 78, 5.0f, COL(14, 16, 24));
    drawTablePreview(320.0f, ty + S * 0.5f + 44.0f, 74.0f, T);
    if (tv >= 0.0f) {
        ve = tv / 14.0f; if (ve > 1.0f) ve = 1.0f;
        vsc = 1.9f + (1.0f - ve) * 2.0f;
        wv = tw(vsc, "VS");
        if (tv < 36.0f) ringN(320, ty + 40, 16.0f + tv * 5.0f, 3.0f, 24, CA(255, 230, 120, 0x60 - (int)(tv * 1.6f)));
        text(320.0f - wv * 0.5f + 2, ty + 40.0f - 13.0f * vsc + 4, vsc, CA(120, 60, 0, 0x70), "VS");
        text(320.0f - wv * 0.5f, ty + 40.0f - 13.0f * vsc, vsc, COL(255, 205 + (int)(30 * sinf(tt * 0.1f)), 40), "VS");
        if (tv < 8.0f) rect(-OX, -OY, 640.0f + OX, 448.0f + OY, CA(255, 255, 255, (int)((8.0f - tv) * 7.0f)));
    }

    textC(362.0f, 0.34f, COL(215, 225, 245), "PREMIO PARA QUEM GANHAR");
    rect(0, 419, 640, 423, CA(0, 0, 12, 0x58));
    rect(0, 419, 640.0f * tt / (float)VS_LEN, 423, CA(255, 205, 60, 0x90));
    uiFoot(1, ks, ls);
}

static void drawReplayTag(void)                       /* etiqueta REPLAY e dica para pular */
{
    int blink = (menuT / 20) & 1;
    hbox(TX0 + 10, TY0 + 8, TX0 + 92, TY0 + 28, CA(255, 80, 80, 0x70), CA(10, 12, 20, 0x70));
    discN(TX0 + 22, TY0 + 18, 4.0f, blink ? CA(255, 50, 50, 0x80) : CA(120, 30, 30, 0x80), 10);
    textFit(TX0 + 32, TY0 + 12, 0.34f, COL(255,255,255), "REPLAY", 56.0f);
    hbox(TCX - 78, TY1 - 28, TCX + 78, TY1 - 8, CA(255, 215, 60, 0x60), CA(10, 12, 20, 0x70));
    textFit(TCX - 70, TY1 - 24, 0.30f, COL(255,215,70), "X: PULAR O REPLAY", 140.0f);
}

/* ---------- 1a PESSOA: pose da camera (suave), cenario e bolas ---------- */
static float fpAng, fpSX, fpSY, fpBk = FP_BACK0, fpHh = FP_H0, fpPit = FP_PIT0;   /* pose suavizada */
static float fpGX, fpGY, fpGAng;                          /* ultimo alvo da mira (fica guardado enquanto as bolas rolam) */
static int fpInit = 0;
static float fpEase(float k) { return frameK > 1.01f ? 1.0f - powf(1.0f - k, frameK) : k; }   /* suavizacao independente do FPS */
static float tvX = TCX;                                   /* camera TV: acompanha a branca de lado, devagar */
static void fpUpdate(void)
{
    int roll = (state == S_ROLL);
    float tb = roll ? FP_BACK1 : FP_BACK0 + (charging ? 45.0f * pwr : 0.0f),   /* recua junto com a forca */
          th = roll ? FP_H1 : FP_H0, tp = roll ? FP_PIT1 : FP_PIT0, e, kp, kq, ka;
    if (camMode == 3) {                                   /* TV: alta, do lado de perto da mesa */
        if (b[0].in) tvX += (TCX + (b[0].x - TCX) * 0.12f - tvX) * fpEase(0.05f);
        fpC = 0.0f; fpS = -1.0f; fpCp = 0.6402f; fpSp = 0.7682f;
        fpH = 300.0f; fpPX = tvX; fpPY = TCY + 250.0f;
        return;
    }
    if (b[0].in) { fpGX = b[0].x; fpGY = b[0].y; if (!roll) fpGAng = ang; }   /* segue a branca tambem rolando */
    if (!fpInit) { fpInit = 1; fpSX = fpGX; fpSY = fpGY; fpAng = fpGAng; fpBk = tb; fpHh = th; fpPit = tp; }
    kp = fpEase(0.10f);                                   /* posicao */
    kq = fpEase(roll ? 0.035f : 0.08f);                   /* distancia / altura / inclinacao: sobe devagar, volta um pouco mais rapido */
    ka = fpEase(0.35f);                                   /* direcao: acompanha a mira sem tremer */
    fpSX += (fpGX - fpSX) * kp; fpSY += (fpGY - fpSY) * kp;
    e = normAng(fpGAng - fpAng);
    if (fabsf(e) < 0.0004f) fpAng = fpGAng; else fpAng += e * ka;
    fpBk += (tb - fpBk) * kq; fpHh += (th - fpHh) * kq; fpPit += (tp - fpPit) * kq;
    fpC = cosf(fpAng); fpS = sinf(fpAng);
    fpCp = cosf(fpPit); fpSp = sinf(fpPit);
    fpH = fpHh;
    fpPX = fpSX - fpC * fpBk; fpPY = fpSY - fpS * fpBk;
}
static void fpBackdrop(void)                               /* ceu e chao acompanhando o horizonte da camera (antes ficava um cenario parado que nao combinava) */
{
    float hy = FP_CY - FP_F * (fpSp / fpCp), y0;
    int k, n;
    if (hy > 440.0f) hy = 440.0f;
    if (hy > 2.0f) {
        for (k = 0; k < 12; k++) {
            float f0 = k / 12.0f, f1 = (k + 1) / 12.0f;
            u64 c0 = COL(54 + (int)(150 * (f0 < 0.55f ? f0 / 0.55f : 1.0f)), 20 + (int)(30 * (f0 < 0.55f ? f0 / 0.55f : 1.0f)), 100),
                c1 = COL(54 + (int)(150 * (f1 < 0.55f ? f1 / 0.55f : 1.0f)), 20 + (int)(30 * (f1 < 0.55f ? f1 / 0.55f : 1.0f)), 100);
            if (f0 >= 0.55f) { float u = (f0 - 0.55f) / 0.45f; c0 = COL(204 + (int)(51 * u), 50 + (int)(100 * u), 110 - (int)(40 * u)); }
            if (f1 >= 0.55f) { float u = (f1 - 0.55f) / 0.45f; c1 = COL(204 + (int)(51 * u), 50 + (int)(100 * u), 110 - (int)(40 * u)); }
            gradV(0, hy * f0, 640, hy * f1 + 1.0f, c0, c1);
        }
        for (k = 0; k < 2; k++) {                          /* predios no horizonte (a mesma silhueta do cenario normal) */
            float x = k ? -10.0f : -30.0f, sc = hy / 270.0f;
            if (sc > 1.0f) sc = 1.0f;
            n = 0;
            while (x < 650.0f) {
                float w = 20.0f + ((n * 13 + k * 7) % 5) * 7.0f, h = ((k ? 46.0f : 76.0f) + ((n * 37 + k * 19) % 11) * (k ? 7.0f : 9.0f)) * sc;
                rect(x, hy - h, x + w, hy + 1.0f, k ? COL(40, 18, 72) : COL(108, 48, 124));
                x += w + (k ? 2.0f : 1.0f); n++;
            }
        }
        rect(0, hy - 14.0f * (hy > 40.0f ? 1.0f : 0.0f), 640, hy, CA(255, 150, 90, 0x14));
    }
    y0 = hy < 0.0f ? 0.0f : hy;
    gradV(0, y0, 640, 448, COL(34, 18, 26), COL(10, 6, 10));            /* chao do salao, escuro */
    rect(0, 0, 640, 448, CA(0, 0, 20, 0x30));
}
static void drawSceneBall(int i)
{
    if (!b[i].in) return;
    if (i > 0) {
        if (b[i].z > 0.0f) {
            if (camFP) { fpBallZ = b[i].z * 0.55f; drawBallAt(i, b[i].x, b[i].y, BALL_R); fpBallZ = 0.0f; }
            else drawBallAt(i, b[i].x, b[i].y - b[i].z * 0.55f, BALL_R * (1.0f + b[i].z * 0.022f));   /* CHAPULIN: a bola sobe na tela */
        } else drawBallAt(i, b[i].x, b[i].y, ballRad(i));   /* CHIQUITOLINA: bolas do adversario menores */
        return;
    }
    if (state == S_PLACE) {
        if (validPlace(b[0].x, b[0].y)) drawBallAt(0, b[0].x, b[0].y, BALL_R);
        else disc(b[0].x, b[0].y, BALL_R, COL(230,60,60));
    } else if (b[0].z > 0.0f) {                             /* pulo: a bola cresce e sobe na tela */
        float z = b[0].z;
        if (camFP) {
            fpBallZ = z * 0.55f; drawBallAt(0, b[0].x, b[0].y, BALL_R); fpBallZ = 0.0f;
            ringN(b[0].x, b[0].y, BALL_R + 1.2f, 1.2f, 18, CA(255, 255, 255, 0x2c));
        } else {
            float r = BALL_R * (1.0f + z * 0.022f), yy = b[0].y - z * 0.55f;
            drawBallAt(0, b[0].x, yy, r);
            ringN(b[0].x, yy, r + 1.2f, 1.2f, 18, CA(255, 255, 255, 0x2c));
        }
    } else drawBallAt(0, b[0].x, b[0].y, BALL_R);
}
static void drawSceneBalls(void)
{
    int i, j, n = 0, ord[16];
    float dp[16];
    if (!camFP) { for (i = 1; i < 16; i++) drawSceneBall(i); drawSceneBall(0); return; }
    for (i = 0; i < 16; i++) if (b[i].in) {                 /* 1a pessoa: de longe para perto, senao uma bola de tras tampa a da frente */
        float d = fpDepth(b[i].x, b[i].y);
        for (j = n; j > 0 && dp[j - 1] < d; j--) { dp[j] = dp[j - 1]; ord[j] = ord[j - 1]; }
        dp[j] = d; ord[j] = i; n++;
    }
    for (j = 0; j < n; j++) drawSceneBall(ord[j]);
}

static void drawScene(void)
{
    int i;
    if (state == S_MENU || state == S_CREDITS || state == S_OPTS || state == S_SETUP || state == S_NAME || state == S_BRACKET || state == S_SHOP) { drawMenuScreen(); return; }
    if (state == S_PLAYER) { drawBackdrop(); pauseView = 2; drawPause(); return; }
    if (state == S_VS) { drawVsScreen(); return; }
    if (state == S_OVER) {
        drawOverScreen();
        if (runOn) drawRunOverlay(); else if (lgOn) drawLigaOverlay();
        if (musicToast()) {
            char tb[80];
            snprintf(tb, sizeof tb, "MUSICA: %s", musicToast());
            textC(436, 0.28f, COL(190,220,255), tb);
        }
        return;
    }
    camOn = 0;
#if CAM_3D
    camFP = (camMode >= 2 && (state == S_AIM || state == S_STRIKE || state == S_ROLL));
    if (camMode != 2) fpInit = 0;
    if (camMode != 3) tvX = TCX;
    if (camFP) { fpUpdate(); fpBackdrop(); }
    else
#endif
    drawBackdropEx(0);                                              /* cenario (por do sol + chao) atras da mesa */
#if CAM_3D
    camOn = camMode ? 1 : 0;                                                /* daqui ate o HUD: tudo passa pela camera 3D (pj), se a opcao CAMERA estiver em 3D */
#endif
    drawTable();
    if ((state == S_ROLL || state == S_STRIKE) && abilKind == AB_COVA) drawGraveHole(1.0f);          /* COVEIRO: a cova aberta */
    else if (state == S_AIM && !isBot() && abilArm && curAb() == AB_COVEIRO && graveSel == 1) drawGraveHole(0.45f);
    if (state != S_PLACE) for (i = 0; i < 16; i++) drawShadow(i);
    else for (i = 1; i < 16; i++) drawShadow(i);
    if (state == S_ROLL && shEq[SC_RASTRO]) for (i = 0; i < 16; i++) if (b[i].in && b[i].z <= 0.0f) trailDraw(shEq[SC_RASTRO], b[i].x, b[i].y, b[i].vx, b[i].vy);   /* LOJA: rastro */
    drawSceneBalls();                                               /* bolas (1a pessoa: ordenadas de longe para perto) */
    for (i = 0; i < 16; i++) if (fallT[i] > 0) drawFall(i);
    drawBats();
    pfxDraw();
    drawCopMarks();
    if (state == S_ROLL || state == S_STRIKE) {                      /* efeitos das habilidades */
        if (abilKind == AB_CONGELAR) {
            rect(TX0, TY0, TX1, TY1, CA(150, 215, 255, 0x12));
            for (i = 0; i < 18; i++) {
                float sx = TX0 + fmodf(i * 97.3f, TX1 - TX0), sy = TY0 + fmodf(i * 53.7f, TY1 - TY0), tw2 = sinf(menuT * 0.15f + i);
                if (tw2 > 0.2f) { line(sx - 3, sy, sx + 3, sy, CA(235, 248, 255, 0x60)); line(sx, sy - 3, sx, sy + 3, CA(235, 248, 255, 0x60)); }
            }
        }
        if (rvBlindPk >= 0 && mode == 0 && !training && botLevel >= 1)  /* RIVAL: cacapa blindada */
            ringN(PX[rvBlindPk], PY[rvBlindPk], PRC[rvBlindPk] + 5.0f, 2.0f, 24, CA(255, 60, 60, 0x90));
        if (pockMul > 1.0f) {                                          /* CHAMINE: aros dourados nas cacapas maiores */
            int pk;
            for (pk = 0; pk < 6; pk++) {
                float pr = PRC[pk] * pockMul, pu = 1.5f * sinf(menuT * 0.25f + pk);
                ringN(PX[pk], PY[pk], pr + pu, 2.4f, 32, CA(255, 214, 80, 0x90));
                ringN(PX[pk], PY[pk], pr * 0.7f, 1.4f, 28, CA(255, 245, 190, 0x50));
            }
        }
        if (abilKind == AB_RASTREIO && firstHit < 0 && rastT > 0 && b[rastT].in) {      /* ALIEN: mira verde na bola perseguida */
            float rp = 2.0f * sinf(menuT * 0.3f);
            ringN(b[rastT].x, b[rastT].y, BALL_R + 4.0f + rp, 1.8f, 20, CA(110, 255, 150, 0x90));
            line(b[0].x, b[0].y, b[rastT].x, b[rastT].y, CA(110, 255, 150, 0x30));
        }
        if (abilKind == AB_SUGAR && abilT > 0 && firstHit > 0 && b[firstHit].in)
            ringN(b[firstHit].x, b[firstHit].y, BALL_R + 4.0f + 2.0f * sinf(menuT * 0.3f), 1.8f, 20, CA(255, 40, 70, 0x90));
        if (abilKind == AB_ENTERRO && buryT > 0 && buryBall > 0 && b[buryBall].in) {      /* COVEIRO: bola enterrada e a cacapa do destino */
            ringN(b[buryBall].x, b[buryBall].y, BALL_R + 4.0f + 2.0f * sinf(menuT * 0.3f), 1.8f, 20, CA(150, 255, 170, 0x90));
            ringN(PX[buryP], PY[buryP], PR[buryP] + 7.0f + 2.0f * sinf(menuT * 0.3f), 1.6f, 24, CA(150, 255, 170, 0x70));
        }
        if (abilFx > 0 && abilKind != AB_NONE) {
            float fl = abilFx / 36.0f, u = 1.0f - fl;
            if (abilKind == AB_TIRO) {
                float ex = fxX + cosf(ang) * (BALL_R + 4.0f), ey = fxY + sinf(ang) * (BALL_R + 4.0f);
                beam(ex, ey, ex + cosf(ang) * 34.0f * fl, ey + sinf(ang) * 34.0f * fl, 6.0f * fl, CA(255, 225, 90, (int)(0x78 * fl)));
                discN(ex, ey, 7.0f * fl, CA(255, 255, 210, (int)(0x78 * fl)), 10);
            } else if (abilKind == AB_FOGO) {
                ringN(fxX, fxY, 8.0f + u * 70.0f, 3.0f, 28, CA(255, 120, 30, (int)(0x78 * fl)));
                ringN(fxX, fxY, 4.0f + u * 45.0f, 2.0f, 24, CA(255, 220, 90, (int)(0x78 * fl)));
            } else if (abilKind == AB_CHIQUI) {                        /* CHAPOLIN: ondas verdes que encolhem */
                ringN(TCX, TCY, 140.0f * (1.0f - u) + 6.0f, 2.4f, 36, CA(120, 255, 110, (int)(0x70 * fl)));
                ringN(TCX, TCY, 70.0f * (1.0f - u) + 4.0f, 1.6f, 28, CA(255, 240, 120, (int)(0x60 * fl)));
            } else if (abilKind == AB_BIONICA) {                       /* CHAPOLIN: faiscas laranja saem da branca */
                ringN(fxX, fxY, 6.0f + u * 34.0f, 2.6f, 20, CA(255, 150, 40, (int)(0x78 * fl)));
                line(fxX - 18.0f * u - 4.0f, fxY, fxX + 18.0f * u + 4.0f, fxY, CA(255, 240, 160, (int)(0x78 * fl)));
                line(fxX, fxY - 18.0f * u - 4.0f, fxX, fxY + 18.0f * u + 4.0f, CA(255, 240, 160, (int)(0x78 * fl)));
            } else if (abilKind == AB_CARTOLA || abilKind == AB_CORINGA) {   /* ILUSIONISTA: fumaca roxa e estrelas */
                ringN(fxX, fxY, 6.0f + u * 40.0f, 3.0f, 28, CA(200, 110, 255, (int)(0x78 * fl)));
                ringN(fxX, fxY, 3.0f + u * 22.0f, 2.0f, 24, CA(255, 230, 120, (int)(0x78 * fl)));
            } else if (abilKind == AB_CORNETA) {
                ringN(fxX, fxY, 6.0f + u * 30.0f, 3.0f, 24, CA(255, 214, 40, (int)(0x78 * fl)));
                for (i = 0; i < 4; i++) {
                    float aa = i * 1.5708f + 0.785f, rr = 10.0f + u * 28.0f;
                    line(fxX + cosf(aa) * rr * 0.5f, fxY + sinf(aa) * rr * 0.5f, fxX + cosf(aa) * rr, fxY + sinf(aa) * rr, CA(255, 240, 120, (int)(0x78 * fl)));
                }
            } else if (abilKind == AB_CORTE) {
                line(fxX - 22.0f * u - 6, fxY - 22.0f * u - 6, fxX + 22.0f * u + 6, fxY + 22.0f * u + 6, CA(255, 255, 255, (int)(0x80 * fl)));
                ringN(fxX, fxY, BALL_R + 2.0f + u * 16.0f, 1.6f, 20, CA(235, 235, 245, (int)(0x70 * fl)));
            } else if (abilKind == AB_RASTREIO) {                      /* ALIEN: ondas verdes saem da branca */
                ringN(fxX, fxY, BALL_R + 2.0f + u * 24.0f, 2.2f, 24, CA(110, 255, 150, (int)(0x78 * fl)));
                ringN(fxX, fxY, BALL_R + 2.0f + u * 14.0f, 1.4f, 20, CA(200, 130, 255, (int)(0x60 * fl)));
            } else if (abilKind == AB_IMA) {                           /* ROBO: aneis de ima nas suas bolas */
                int k2;
                for (k2 = 1; k2 < 16; k2++)
                    if (b[k2].in && ownBall(k2)) {
                        ringN(b[k2].x, b[k2].y, BALL_R + 2.0f + fl * 12.0f, 1.8f, 16, CA(255, 200, 60, (int)(0x78 * fl)));
                        ringN(b[k2].x, b[k2].y, BALL_R + 2.0f + fl * 6.0f, 1.2f, 12, CA(150, 200, 255, (int)(0x60 * fl)));
                    }
            } else if (abilKind == AB_MALDICAO) {                      /* MAGO: aneis roxos giram e se abrem em volta da branca */
                int k3;
                ringN(fxX, fxY, BALL_R + 4.0f + u * 30.0f, 2.4f, 8, CA(190, 90, 255, (int)(0x78 * fl)));
                ringN(fxX, fxY, BALL_R + 2.0f + u * 16.0f, 1.4f, 8, CA(90, 20, 140, (int)(0x70 * fl)));
                for (k3 = 0; k3 < 6; k3++) {
                    float aa = k3 * 1.0472f + u * 4.0f, rr = BALL_R + 6.0f + u * 26.0f;
                    discN(fxX + cosf(aa) * rr, fxY + sinf(aa) * rr, 2.0f * fl + 0.6f, CA(220, 150, 255, (int)(0x80 * fl)), 6);
                }
            } else if (abilKind == AB_VIDAS) {                         /* GATO: uma patinha rosa sobe da branca */
                float py2 = fxY - 12.0f - u * 14.0f;
                int t2;
                discN(fxX, py2, 4.0f * fl + 1.0f, CA(255, 150, 190, (int)(0x80 * fl)), 10);
                for (t2 = -1; t2 <= 1; t2++) discN(fxX + t2 * 5.0f, py2 - 6.0f * fl - 1.0f, 2.0f * fl + 0.6f, CA(255, 190, 215, (int)(0x80 * fl)), 8);
            } else if (abilKind == AB_ENTERRO) {                       /* COVEIRO: terra voando e uma cruz */
                for (i = 0; i < 6; i++) {
                    float aa = i * 1.0472f + 0.5f, rr = 4.0f + u * 22.0f;
                    disc(fxX + cosf(aa) * rr, fxY + sinf(aa) * rr - 10.0f * sinf(u * 3.14159f), 2.2f * fl + 0.5f, CA(110, 76, 42, (int)(0x90 * fl)));
                }
                rect(fxX - 1.0f, fxY - 14.0f - u * 6.0f, fxX + 1.0f, fxY - 2.0f - u * 6.0f, CA(215, 225, 215, (int)(0x90 * fl)));
                rect(fxX - 4.0f, fxY - 10.0f - u * 6.0f, fxX + 4.0f, fxY - 8.0f - u * 6.0f, CA(215, 225, 215, (int)(0x90 * fl)));
            } else if (abilKind == AB_COVA) {                          /* COVEIRO: a terra se abre no meio da mesa */
                ringN(TCX, TCY, 6.0f + u * 40.0f, 2.4f, 26, CA(130, 90, 50, (int)(0x80 * fl)));
            } else if (abilKind == AB_RESSUS) {                        /* COVEIRO: a bola sobe do cemiterio */
                ringN(fxX, fxY, 5.0f + u * 34.0f, 2.0f, 24, CA(150, 255, 170, (int)(0x80 * fl)));
                for (i = 0; i < 4; i++) discN(fxX + (i - 1.5f) * 5.0f, fxY - u * 30.0f - i * 3.0f, 2.2f * fl + 0.5f, CA(190, 255, 200, (int)(0x70 * fl)), 8);
            } else if (abilKind == AB_MAREALTA) {                      /* MARE ALTA: uma onda varre a mesa da esquerda para a direita */
                float wx = TX0 + u * (TX1 - TX0) * 1.15f, wl2 = wx < TX1 ? wx : TX1;
                int j2;
                rect(TX0, TY0, wl2, TY1, CA(40, 140, 235, (int)(0x48 * fl)));
                if (wx < TX1) {
                    for (j2 = 0; j2 < 22; j2++) {
                        float y0w = TY0 + j2 * ((TY1 - TY0) / 22.0f), y1w = y0w + (TY1 - TY0) / 22.0f;
                        float x0w = wx + 6.0f * sinf(j2 * 0.9f + menuT * 0.3f), x1w = wx + 6.0f * sinf((j2 + 1) * 0.9f + menuT * 0.3f);
                        line(x0w, y0w, x1w, y1w, CA(210, 248, 255, (int)(0xa0 * fl)));
                        line(x0w - 12.0f, y0w, x1w - 12.0f, y1w, CA(120, 215, 255, (int)(0x70 * fl)));
                        if (j2 % 3 == 0) disc(x0w + 3.0f, y0w, 2.0f, CA(255, 255, 255, (int)(0x90 * fl)));
                    }
                }
            } else {
                ringN(b[0].x, b[0].y, BALL_R + 3.0f + u * 18.0f, 1.6f, 20, CA(120, 230, 255, (int)(0x60 * fl)));
            }
            if (grinchOn) {                                            /* GRINCH: ondas verdes e um brilho amarelo */
                ringN(fxX, fxY, 5.0f + u * 44.0f, 2.4f, 26, CA(110, 220, 70, (int)(0x80 * fl)));
                ringN(fxX, fxY, 3.0f + u * 28.0f, 1.6f, 22, CA(255, 230, 70, (int)(0x70 * fl)));
            }
        }
    }
    /* o taco (290 de comprimento) nao pode vazar da moldura da mesa para a barra de forca / HUD */
    {
        float sc0 = TY0 - 30.0f, sc1 = TY1 + 30.0f;                 /* com a camera 3D o topo da moldura sobe/desce na tela */
#if CAM_3D
        if (camOn) { float sx, sc; pj(TCX, TY0 - 30.0f, &sx, &sc0, &sc); pj(TCX, TY1 + 30.0f, &sx, &sc1, &sc); }
#endif
        if (!camFP) gsKit_set_scissor(g, GS_SETREG_SCISSOR((int)(TX0 - 30.0f + OX), (int)(TX1 + 30.0f + OX), (int)(sc0 + OY), (int)(sc1 + OY)));
    }
    cueChalk = isBot() ? 1.0f : chalk[cur];
    if (state == S_AIM) {
        float cd0 = BALL_R + 4 + pwr * 70;
        if (chalkAnim > 0) cd0 += 16.0f + 4.0f * sinf(chalkAnim * 0.7f);
        if (!isBot()) { if (!sirenT[cur]) drawGuide(); if (jumpArm) drawJumpMark(); }   /* SIRENE: sem linha guia */
        drawCue(b[0].x, b[0].y, cd0, 0x80, ang, curCue());
        if (chalkAnim > 0) drawChalkFx(b[0].x, b[0].y, cd0);
    } else if (state == S_STRIKE) {
        float t = (float)strikeK / STRIKEN, tip = BALL_R + 1.0f;
        drawCue(b[0].x, b[0].y, tip + (strikeD0 - tip) * (1.0f - t * t), 0x80, ang, curCue());
    } else if (state == S_ROLL && follow > 0) {
        float f = (float)(FOLLOWN - follow) / FOLLOWN;
        drawCue(hitX, hitY, BALL_R + 1.0f - 16.0f * f, (int)(0x80 * (1.0f - f)), ang, hitCue);
    }
    gsKit_set_scissor(g, GS_SCISSOR_RESET);
    if (state == S_TAKE && takeN > 0) {
        float bob = 3.0f * sinf(menuT * 0.2f);
        float bx = b[takeList[takeSel]].x, by = b[takeList[takeSel]].y;
        ringN(bx, by, BALL_R + 3.5f, 1.8f, 24, CA(255, 230, 60, 0x7c));
        ringN(bx, by, BALL_R + 6.5f + bob * 0.4f, 1.2f, 24, CA(255, 230, 60, 0x40));
        tri(bx - 6, by - BALL_R - 18 - bob, bx + 6, by - BALL_R - 18 - bob, bx, by - BALL_R - 9 - bob, COL(255,230,60));
    }
    {   /* MESTRE: marca a cacapa cantada para a bola 8 */
        int ck = -1;
        if (state == S_AIM) { if (eightCall()) ck = callPk; }
        else if ((state == S_STRIKE || state == S_ROLL) && b[8].in) ck = callShotPk;
        if (ck >= 0) {
            float pl = 0.5f + 0.5f * sinf(menuT * 0.15f);
            ringN(PX[ck], PY[ck], PR[ck] * tabPock() + 7.0f + 2.5f * pl, 2.2f, 28, CA(255, 225, 60, 0xa0));
            ringN(PX[ck], PY[ck], PR[ck] * tabPock() + 11.5f + 2.5f * pl, 1.4f, 24, CA(255, 225, 60, 0x50));
            discN(PX[ck], PY[ck], 7.5f, COL(255, 225, 60), 14);
            if (camOn) { float sx, sy, sc; pj(PX[ck], PY[ck], &sx, &sy, &sc); text(sx - 3.4f * sc, sy - 5.0f * sc * pjVs, 0.34f * sc, COL(12, 12, 12), "8"); }
            else text(PX[ck] - 3.4f, PY[ck] - 5.0f, 0.34f, COL(12, 12, 12), "8");
        }
    }
    camOn = 0;                                                      /* HUD e menus: planos, sem perspectiva */
    drawHUD();
    if (runOn && state != S_OVER) drawRunHud();
    if (state == S_TAKE && takeLow)                                 /* PAR OU IMPAR: avisa que so a menor bola pode sair */
        textC(74, 0.34f, COL(255,230,60), "SO PODE TIRAR A MENOR BOLA");
    if (state == S_TAKE && takeBlind)                               /* SIRENE: avisa a regra da bola cega */
        textC(74, 0.34f, ((menuT / 8) & 1) ? COL(255,110,120) : COL(130,175,255), "SIRENE! SO PODE TIRAR A MENOR BOLA");
    if (state == S_REPLAY) drawReplayTag();
    if (state == S_CUES) {
        gsKit_queue_exec(g);          /* descarrega a cena para a GS antes do catalogo (evita estourar o buffer do quadro) */
        drawCueMenu();
    }
    if (!paused && musicToast()) {
        char tb[80];
        snprintf(tb, sizeof tb, "MUSICA: %s", musicToast());
        textC(14, 0.32f, COL(190,220,255), tb);
    }
    if (state == S_REWIND) drawRewind();
    if (toss && state == S_AIM) tossDraw();
    if (paused) drawPause();
}

/* categoria da tela: 1 = menus, 2 = fim de jogo, 3 = partida */
static int stCat(int st)
{
    if (st == S_OVER) return 2;
    if (st == S_VS) return 4;
    if (st == S_MENU || st == S_CREDITS || st == S_OPTS || st == S_SETUP || st == S_NAME || st == S_PLAYER || st == S_BRACKET || st == S_SHOP) return 1;
    return 3;
}

/* desenha a tela e aplica um fade rapido ao trocar de tela */
static void draw(void)
{
    static int lastSt = -1, fadeT = 0, fadeN = 14;
    if (state != lastSt) {
        if (lastSt >= 0) {
            if (stCat(state) != stCat(lastSt)) { fadeT = fadeN = 16; }
            else if (stCat(state) == 1)        { fadeT = fadeN = 6; }
        }
        lastSt = state;
    }
    drawScene();
    if (fadeT > 0) {
        rect(-OX, -OY, 640.0f + OX, 448.0f + OY, CA(0, 0, 0, fadeT * 0x80 / fadeN));
        fadeT--;
    }
}

/* tela de abertura: logo com fade, barra de carregamento; X ou START pula */
static void splashScreen(void)
{
    int f, total = 200;
    for (f = 0; f < total; f++) {
        float sc = 1.5f;
        int a = 0x80;
        const char *tt = "8 BALL REIS";
        float x0 = 320.0f - tw(sc, tt) * 0.5f, ty = 150.0f + 4.0f * sinf(f * 0.07f);
        if (f < 36) a = f * 0x80 / 36;
        if (f > total - 30) a = (total - f) * 0x80 / 30;
        if (f > 40 && (readpad(0) & (PAD_START | PAD_CROSS))) { f = total - 30; }
        musicUpdate();                                  /* busca musicas e gera os efeitos ja na abertura (nao trava depois) */
        menuT++;
        menuUpdate();
        gsKit_clear(g, GS_SETREG_RGBAQ(0x10, 0x10, 0x18, 0x80, 0x00));
        gsKit_prim_sprite(g, 0, 0, (float)g->Width, (float)g->Height, 1, COL(16, 16, 24));
        drawBackdrop();
        text(x0 + 5, ty + 7, sc, GS_SETREG_RGBAQ(0, 0, 0, a / 2, 0x00), tt);
        text(x0 - 3, ty - 3, sc, GS_SETREG_RGBAQ(140, 70, 10, a / 2, 0x00), tt);
        text(x0 + 3, ty + 4, sc, GS_SETREG_RGBAQ(140, 70, 10, a / 2, 0x00), tt);
        text(x0, ty, sc, GS_SETREG_RGBAQ(255, 215, 70, a, 0x00), tt);
        text(320.0f - tw(0.5f, "PS2 EDITION") * 0.5f, 214, 0.5f, GS_SETREG_RGBAQ(190, 200, 225, a, 0x00), "PS2 EDITION");
        rect(200, 244, 440, 246, CA(60, 110, 90, a));
        rect(200, 244, 200 + 240.0f * (f < total - 30 ? (float)f / (total - 30) : 1.0f), 246, CA(255, 225, 120, a));
        text(320.0f - tw(0.34f, "CRIADO POR " GAME_AUTHOR) * 0.5f, 268, 0.34f, GS_SETREG_RGBAQ(170, 180, 195, a, 0x00), "CRIADO POR " GAME_AUTHOR);
        if (f > 40 && (f / 24) % 2 == 0)
            text(320.0f - tw(0.34f, "APERTE X OU START") * 0.5f, 400, 0.34f, GS_SETREG_RGBAQ(255, 235, 140, a, 0x00), "APERTE X OU START");
        text(626.0f - tw(0.3f, "VERSAO " GAME_VERSION), 424, 0.3f, GS_SETREG_RGBAQ(150, 160, 175, a, 0x00), "VERSAO " GAME_VERSION);
        gsKit_queue_exec(g);
        gsKit_sync_flip(g);
    }
}

/* ---------- habilidades: ativar na mira ---------- */
/* HACK: planejador proprio (sem erro aleatorio do bot). Para cada bola legal e cada cacapa calcula a bola fantasma,
   confere caminho livre, angulo de corte e de entrada na cacapa, risco de a branca cair (suicidio) e a FORCA exata
   usando o atrito real da mesa. Guarda as 5 melhores tacadas; O de novo troca de opcao. */
static float stopDist(float v)                   /* distancia que a bola percorre ate parar (v' = -FRIC_K v - FRIC_C) */
{
    const float h = FRIC_C / FRIC_K;
    return v <= 0.0f ? 0.0f : (v - h * logf(1.0f + v / h)) / FRIC_K;
}

static float speedForDist(float d)               /* inverso: velocidade inicial para percorrer d */
{
    float lo = 0.0f, hi = 4000.0f;
    int k;
    for (k = 0; k < 26; k++) { float m = (lo + hi) * 0.5f; if (stopDist(m) < d) lo = m; else hi = m; }
    return hi;
}

static int cueRisk(float x, float y, float vx, float vy)   /* a branca, andando de (x,y) com velocidade (vx,vy), cai numa cacapa? */
{
    float sp = sqrtf(vx * vx + vy * vy), dist, ux, uy;
    int p;
    if (sp < 8.0f) return 0;
    dist = stopDist(sp) * 0.9f; ux = vx / sp; uy = vy / sp;
    for (p = 0; p < 6; p++) {
        float px = PX[p] - x, py = PY[p] - y, t = px * ux + py * uy, ex, ey;
        if (t < 0.0f) continue;
        if (t > dist) t = dist;
        ex = px - ux * t; ey = py - uy * t;
        if (ex * ex + ey * ey < (PRC[p] + 4.0f) * (PRC[p] + 4.0f)) return 1;
    }
    return 0;
}

/* simula a tacada na mesa de verdade (mesma fisica do jogo) e diz se ela da certo:
   1 = primeira bola tocada e legal, encacapou uma bola sua e a branca ficou na mesa. Guarda e restaura todo o estado. */
static int hackSim(float a, float p, int safeOnly)
{
    Ball sb[16];
    int spk[16], sfT[16], sfP[16], sfh = firstHit, sak = abilKind, sat = abilT;
    float sfX[16], sfY[16], ssc = spinCur, ssv = spinVCur, ssk = spinK, ssvk = spinVK, sfm = fricMul;
    int i, st = 0, mv, ok, gr = grp[cur], gdone = (gr >= 0 && countGroup(gr) == 0), legal, ownp = 0;
    memcpy(sb, b, sizeof b); memcpy(spk, pocketed, sizeof pocketed); memcpy(sfT, fallT, sizeof fallT);
    memcpy(sfP, fallP, sizeof fallP); memcpy(sfX, fallX, sizeof fallX); memcpy(sfY, fallY, sizeof fallY);
    memset(pocketed, 0, sizeof pocketed); firstHit = -1;
    spinCur = spinVCur = spinK = spinVK = 0.0f; abilKind = AB_SUGAR; abilT = 0; fricMul = 1.0f;   /* igual a tacada real do HACK (startStrike liga o SUGAR) */
    b[0].vx = cosf(a) * p * MAXV * cuePowMul(curCue());
    b[0].vy = sinf(a) * p * MAXV * cuePowMul(curCue());
    sfxMute++;                                        /* simulacao: sem som */
    do {
        mv = 0;
        for (i = 0; i < 8; i++) stepPhysics((1.0f / 60.0f) / 8.0f);
        for (i = 0; i < 16; i++) if (b[i].in && (b[i].vx != 0.0f || b[i].vy != 0.0f || b[i].z > 0.0f)) mv = 1;
        st++;
    } while (mv && st < 420);
    sfxMute--;
    legal = firstHit > 0 && (gr < 0 ? firstHit != 8 : (ballGroup(firstHit) == gr || (IS8(firstHit) && gdone)));
    for (i = 1; i < 16; i++)
        if (pocketed[i] && (gr < 0 ? i != 8 : (ballGroup(i) == gr || (IS8(i) && gdone)))) ownp = 1;
    ok = legal && !pocketed[0] && (safeOnly || ownp) && !(pocketed[8] && gmode != GM_PARIMPAR && !(gr >= 0 && gdone));
    memcpy(b, sb, sizeof b); memcpy(pocketed, spk, sizeof pocketed); memcpy(fallT, sfT, sizeof fallT);
    memcpy(fallP, sfP, sizeof fallP); memcpy(fallX, sfX, sizeof fallX); memcpy(fallY, sfY, sizeof fallY);
    firstHit = sfh; spinCur = ssc; spinVCur = ssv; spinK = ssk; spinVK = ssvk; abilKind = sak; abilT = sat; fricMul = sfm;
    return ok;
}

/* a tabela so abre na boca da cacapa: a bola alvo precisa cruzar a linha da tabela dentro da largura do buraco */
static float pocketEntryOff(float tx, float ty, int p)     /* desvio do centro na linha da tabela (0 = entra no meio) */
{
    float dx = PX[p] - tx, dy = PY[p] - ty, bt = 1e9f, bo = 0.0f, tt;
    if (PY[p] < TY0 + BALL_R && dy < -0.01f && ty > TY0 + BALL_R) {
        tt = (TY0 + BALL_R - ty) / dy; if (tt < bt) { bt = tt; bo = tx + dx * tt - PX[p]; }
    } else if (PY[p] > TY1 - BALL_R && dy > 0.01f && ty < TY1 - BALL_R) {
        tt = (TY1 - BALL_R - ty) / dy; if (tt < bt) { bt = tt; bo = tx + dx * tt - PX[p]; }
    }
    if (PX[p] < TX0 + BALL_R && dx < -0.01f && tx > TX0 + BALL_R) {
        tt = (TX0 + BALL_R - tx) / dx; if (tt < bt) { bt = tt; bo = ty + dy * tt - PY[p]; }
    } else if (PX[p] > TX1 - BALL_R && dx > 0.01f && tx < TX1 - BALL_R) {
        tt = (TX1 - BALL_R - tx) / dx; if (tt < bt) { bt = tt; bo = ty + dy * tt - PY[p]; }
    }
    return bt > 1e8f ? 0.0f : fabsf(bo);
}

static void hackAdd(float ang_, float pw, float sc)
{
    int k, j;
    for (k = 0; k < hCandN && hCandSc[k] <= sc; k++) ;
    if (k >= 10) return;
    if (hCandN < 10) hCandN++;
    for (j = hCandN - 1; j > k; j--) { hCandAng[j] = hCandAng[j-1]; hCandPow[j] = hCandPow[j-1]; hCandSc[j] = hCandSc[j-1]; }
    hCandAng[k] = ang_; hCandPow[k] = pw; hCandSc[k] = sc;
}

static void hackSolve(void)
{
    int t, p, gr = grp[cur];
    float cx = b[0].x, cy = b[0].y, pmul = MAXV * cuePowMul(curCue());
    hCandN = 0; hCandI = 0;

    if (breakShot) {                                         /* quebra: reto na bola da ponta do triangulo, forca total */
        hCandAng[0] = atan2f(b[APEX].y - cy, b[APEX].x - cx); hCandPow[0] = 1.0f; hCandSc[0] = 0.0f; hCandN = 1;
        return;
    }
    for (t = 1; t < 16; t++) {
        if (!b[t].in) continue;
        if (LOCKED(t)) continue;                  /* bola presa pelo policial: nao da para encacapar */
        if (IS8(t)) { if (!(gr >= 0 && countGroup(gr) == 0)) continue; }
        else if (gr >= 0 && ballGroup(t) != gr) continue;
        for (p = 0; p < 6; p++) {
            float tx = b[t].x, ty = b[t].y, dx = PX[p] - tx, dy = PY[p] - ty;
            float dl = sqrtf(dx * dx + dy * dy), gx, gy, ax, ay, al, cc, ox, oy, ol, appr, vt, vc, v0, pw, sc, eo;
            float cvx, cvy;
            if (dl < 1.0f) continue;
            dx /= dl; dy /= dl;
            ox = PX[p] < TCX ? -1.0f : (PX[p] > TCX ? 1.0f : 0.0f);        /* eixo de entrada da cacapa */
            oy = PY[p] < TCY ? -1.0f : 1.0f;
            ol = sqrtf(ox * ox + oy * oy); ox /= ol; oy /= ol;
            appr = dx * ox + dy * oy;                                       /* 1 = entra de frente */
            if (appr < (ox != 0.0f ? 0.34f : 0.55f)) continue;              /* entra de lado demais: bate na quina */
            eo = pocketEntryOff(tx, ty, p);
            if (eo > PRC[p] + 5.0f) continue;                               /* rasante na tabela: nao entra */
            gx = tx - dx * 2 * BALL_R; gy = ty - dy * 2 * BALL_R;
            if (gx < TX0 + BALL_R || gx > TX1 - BALL_R || gy < TY0 + BALL_R || gy > TY1 - BALL_R) continue;
            ax = gx - cx; ay = gy - cy; al = sqrtf(ax * ax + ay * ay);
            if (al < 1.0f) continue;
            ax /= al; ay /= al;
            cc = ax * dx + ay * dy;
            if (cc < 0.30f) continue;                                       /* corte fino demais */
            if (!pathClear(cx, cy, gx, gy, t)) continue;
            if (!pathClear(tx, ty, PX[p], PY[p], t)) continue;
            /* forca: a bola alvo sai com ~0.98*cos do corte e precisa chegar na cacapa com folga */
            vt = speedForDist(dl + 12.0f);
            vc = vt / (0.98f * cc);
            v0 = speedForDist(al + stopDist(vc));
            pw = v0 / pmul;
            if (pw > 1.0f) continue;                                        /* nao ha forca para essa tacada */
            if (pw < 0.12f) pw = 0.12f;
            /* para onde a branca vai depois da batida (risco de cair na cacapa) */
            cvx = vc * ax - 0.98f * vc * cc * dx; cvy = vc * ay - 0.98f * vc * cc * dy;
            sc = al * 0.8f + dl + (1.0f - cc) * 520.0f + (1.0f - appr) * 160.0f + pw * 90.0f + eo * 14.0f;
            if (cueRisk(gx, gy, cvx, cvy)) sc += 450.0f;
            hackAdd(atan2f(gy - cy, gx - cx), pw, sc);
        }
    }
    if (hCandN < 6) {                                                       /* poucas tacadas diretas: tenta tacadas de TABELA (1 rebote) */
        for (t = 1; t < 16; t++) {
            if (!b[t].in || LOCKED(t)) continue;
            if (IS8(t)) { if (!(gr >= 0 && countGroup(gr) == 0)) continue; }
            else if (gr >= 0 && ballGroup(t) != gr) continue;
            for (p = 0; p < 6; p++) {
                int w;
                for (w = 0; w < 4; w++) {
                    float tx = b[t].x, ty = b[t].y, mx, my, dx, dy, dl, wl, tt, bx_, by_, gx, gy, ax, ay, al, cc, vt, vc, v0, pw, sc;
                    if (w == 0)      { mx = PX[p]; my = 2.0f * (TY0 + BALL_R) - PY[p]; }
                    else if (w == 1) { mx = PX[p]; my = 2.0f * (TY1 - BALL_R) - PY[p]; }
                    else if (w == 2) { mx = 2.0f * (TX0 + BALL_R) - PX[p]; my = PY[p]; }
                    else             { mx = 2.0f * (TX1 - BALL_R) - PX[p]; my = PY[p]; }
                    dx = mx - tx; dy = my - ty; dl = sqrtf(dx * dx + dy * dy);
                    if (dl < 1.0f) continue;
                    dx /= dl; dy /= dl;
                    if (w < 2) { wl = w == 0 ? TY0 + BALL_R : TY1 - BALL_R; if (fabsf(dy) < 0.05f) continue; tt = (wl - ty) / dy; bx_ = tx + dx * tt; by_ = wl; }
                    else       { wl = w == 2 ? TX0 + BALL_R : TX1 - BALL_R; if (fabsf(dx) < 0.05f) continue; tt = (wl - tx) / dx; bx_ = wl; by_ = ty + dy * tt; }
                    if (tt < 2.0f * BALL_R || tt > dl - BALL_R) continue;
                    if (bx_ < TX0 + 3.0f * BALL_R || bx_ > TX1 - 3.0f * BALL_R || by_ < TY0 + 3.0f * BALL_R || by_ > TY1 - 3.0f * BALL_R) continue;
                    gx = tx - dx * 2.0f * BALL_R; gy = ty - dy * 2.0f * BALL_R;
                    if (gx < TX0 + BALL_R || gx > TX1 - BALL_R || gy < TY0 + BALL_R || gy > TY1 - BALL_R) continue;
                    ax = gx - cx; ay = gy - cy; al = sqrtf(ax * ax + ay * ay);
                    if (al < 1.0f) continue;
                    ax /= al; ay /= al;
                    cc = ax * dx + ay * dy;
                    if (cc < 0.35f) continue;
                    if (!pathClear(cx, cy, gx, gy, t)) continue;
                    if (!pathClear(tx, ty, bx_, by_, t)) continue;
                    vt = speedForDist(dl + 12.0f) * 1.25f;               /* o rebote tira forca */
                    vc = vt / (0.98f * cc);
                    v0 = speedForDist(al + stopDist(vc));
                    pw = v0 / pmul;
                    if (pw > 1.0f) continue;
                    if (pw < 0.15f) pw = 0.15f;
                    sc = 800.0f + al * 0.8f + dl + (1.0f - cc) * 520.0f + pw * 90.0f;
                    hackAdd(atan2f(gy - cy, gx - cx), pw, sc);
                }
            }
        }
    }
    {                                                                       /* confere cada tacada na simulacao: so ficam as que dao certo */
        int k, n = 0;
        for (k = 0; k < hCandN; k++) {
            if (n >= 4) break;
            if (hackSim(hCandAng[k], hCandPow[k], 0)) { hCandAng[n] = hCandAng[k]; hCandPow[n] = hCandPow[k]; hCandSc[n] = hCandSc[k]; n++; }
        }
        if (n == 0 && hCandN > 0) {                                         /* nenhuma confirmada: ajusta fino o angulo e a forca das melhores */
            static const float da[8] = { 0.008f, -0.008f, 0.018f, -0.018f, 0.0f, 0.0f, 0.012f, -0.012f };
            static const float dp[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.06f, -0.06f, 0.08f, -0.08f };
            float ra[4], rp[4], rs[4];
            int top = hCandN < 4 ? hCandN : 4, v, nn = 0;
            for (k = 0; k < top; k++)
                for (v = 0; v < 8; v++) {
                    float pw2 = hCandPow[k] + dp[v];
                    if (pw2 > 1.0f) pw2 = 1.0f;
                    if (pw2 < 0.12f) pw2 = 0.12f;
                    if (hackSim(hCandAng[k] + da[v], pw2, 0)) { ra[nn] = hCandAng[k] + da[v]; rp[nn] = pw2; rs[nn] = hCandSc[k]; nn++; break; }
                }
            for (k = 0; k < nn; k++) { hCandAng[k] = ra[k]; hCandPow[k] = rp[k]; hCandSc[k] = rs[k]; }
            n = nn;
        }
        hCandN = n;
    }
    if (hCandN == 0) {                                                      /* sem tacada direta: jogada de seguranca */
        float bd[16], ba[16], bp[16];
        int order[16], n = 0, k, j, best = -1;
        for (t = 1; t < 16; t++) {
            float dx, dy, d;
            if (!b[t].in) continue;
            if (IS8(t) && !(gr >= 0 && countGroup(gr) == 0)) continue;
            if (gr >= 0 && !IS8(t) && ballGroup(t) != gr) continue;
            if (gr < 0 && t == 8) continue;
            dx = b[t].x - cx; dy = b[t].y - cy; d = sqrtf(dx * dx + dy * dy);
            bd[n] = d + (pathClear(cx, cy, b[t].x, b[t].y, t) ? 0.0f : 400.0f);   /* prefere bola com caminho livre */
            ba[n] = atan2f(dy, dx);
            bp[n] = speedForDist(d + 40.0f) / pmul;
            if (bp[n] < 0.15f) bp[n] = 0.15f;
            if (bp[n] > 1.0f) bp[n] = 1.0f;
            order[n] = n; n++;
        }
        for (k = 0; k < n; k++)                                             /* ordena pela distancia */
            for (j = k + 1; j < n; j++)
                if (bd[order[j]] < bd[order[k]]) { int tmp = order[k]; order[k] = order[j]; order[j] = tmp; }
        for (k = 0; k < n && k < 4; k++)
            if (hackSim(ba[order[k]], bp[order[k]], 1)) { best = order[k]; break; }
        if (best < 0 && n > 0) best = order[0];
        if (best >= 0) { hCandAng[0] = ba[best]; hCandPow[0] = bp[best]; }
        else { hCandAng[0] = atan2f(TCY - cy, FOOTX - cx); hCandPow[0] = 0.4f; }
        hCandSc[0] = 1e6f; hCandN = 1;
    }
}

static void hackApply(void)                      /* trava a mira na opcao escolhida */
{
    char tb[64];
    ang = hCandAng[hCandI]; hackPow = hCandPow[hCandI]; hackOn = 1;
    spinSel = 0; spinV = 0; jumpArm = 0; charging = 0; pwr = 0;
    if (hCandSc[hCandI] >= 1e5f) strcpy(tb, "HACK: SEM TACADA DIRETA - JOGADA DE SEGURANCA");
    else sprintf(tb, hCandSc[hCandI] >= 800.0f ? "HACK %d/%d: TABELA, FORCA %d%% - O TROCA, X ATIRA" : "HACK %d/%d: FORCA %d%% - O TROCA, X ATIRA", hCandI + 1, hCandN, (int)(hackPow * 100.0f + 0.5f));
    setmsg(tb);
}

static void useAbility(void)
{
    int ab = curAb();
    char tb[64];
    if (ab == AB_NONE) { setmsg(onlyClassic ? "SO TACO PADRAO NESTA PARTIDA" : (abilOn ? "ESTE TACO NAO TEM HABILIDADE" : "HABILIDADES DESLIGADAS NESTA PARTIDA")); return; }
    if (ab == AB_HACK && hackOn) {                       /* ja ativo: O troca para a proxima melhor tacada (e depois libera a mira) */
        hCandI++;
        if (hCandI >= hCandN) { hackOn = 0; hCandI = 0; abilCD[cur] = 0; setmsg("HACK DESLIGADO: MIRA LIVRE (RECARGA DEVOLVIDA)"); }   /* nao atirou: nao gasta a habilidade */
        else hackApply();
        return;
    }
    if (abilCD[cur] > 0) { sprintf(tb, "%s RECARREGA EM %d TACADA(S)", AB_NAME[ab], abilCD[cur]); setmsg(tb); return; }
    if (ab == AB_HACK) {
        hackSolve(); hackApply(); abilCD[cur] = AB_COOL + 1; SFX(SFX_ABIL, 70);
        return;
    }
    if (ab == AB_COVEIRO) {                               /* O: abre o seletor e passa ENTERRO > COVA > RESSUSCITAR > fechar */
        const char *why;
        if (!graveOpen) { graveOpen = 1; graveSel = 0; } else graveSel++;
        if (graveSel > 2) { graveOpen = 0; graveSel = 0; abilArm = 0; setmsg("HABILIDADE CANCELADA: COVEIRO"); return; }
        why = graveWhy(graveSel);
        abilArm = (why == NULL);                          /* poder indisponivel: fica so selecionado (nao arma) */
        SFX(SFX_ABIL, 70);
        if (why) setmsg(why);
        else { sprintf(tb, "COVEIRO: %s PRONTO (O: TROCAR)", GV_NAME[graveSel]); setmsg(tb); }
        return;
    }
    if (ab == AB_POLICIAL) {                              /* O: abre o seletor e passa ALGEMAS > SIRENE > fechar */
        const char *why;
        if (!copOpen) { copOpen = 1; copSel = 0; } else copSel++;
        if (copSel > 1) { copOpen = 0; copSel = 0; abilArm = 0; setmsg("HABILIDADE CANCELADA: POLICIAL"); return; }
        why = copWhy(copSel);
        abilArm = (why == NULL);
        if (copSel == 0 && abilArm) copTgt = copBest();   /* alvo inicial: a bola do adversario mais perto da cacapa */
        SFX(SFX_ABIL, 70);
        if (why) setmsg(why);
        else if (copSel == 0) { sprintf(tb, "ALGEMAS NA BOLA %d (QUADRADO TROCA O ALVO)", copTgt); setmsg(tb); }
        else setmsg("SIRENE PRONTA (O: TROCAR)");
        return;
    }
    if (ab == AB_ILUSIONISTA) {                           /* O: abre o seletor e passa TROCA > CARTOLA > CORINGA > fechar */
        const char *why;
        if (!ilOpen) { ilOpen = 1; ilSel = 0; } else ilSel++;
        if (ilSel > 2) { ilOpen = 0; ilSel = 0; abilArm = 0; setmsg("HABILIDADE CANCELADA: ILUSIONISTA"); return; }
        why = ilWhy(ilSel);
        abilArm = (why == NULL);
        if (ilSel == 0 && abilArm) ilTgt = ilBest();
        if (ilSel == 1 && abilArm) copTgt = hatBest();
        SFX(SFX_ABIL, 70);
        if (why) setmsg(why);
        else if (ilSel == 0) { sprintf(tb, "TROCA COM A BOLA %d: QUADRADO TROCA, X TELEPORTA", ilTgt); setmsg(tb); }
        else if (ilSel == 1) { sprintf(tb, "CARTOLA NA BOLA %d (QUADRADO TROCA O ALVO)", copTgt); setmsg(tb); }
        else setmsg("CORINGA PRONTO: FALTA PERDOADA (O: TROCAR)");
        return;
    }
    if (ab == AB_CONSTRUTOR) {                            /* O: abre o seletor e passa PAREDE > ENTULHO > fechar */
        const char *why;
        if (!conOpen) { conOpen = 1; conSel = 0; } else conSel++;
        if (conSel > 1) { conOpen = 0; conSel = 0; abilArm = 0; setmsg("HABILIDADE CANCELADA: CONSTRUTOR"); return; }
        why = conWhy(conSel);
        abilArm = (why == NULL);
        if (conSel == 0 && abilArm) copTgt = copBest();   /* alvo inicial: a bola do adversario mais perto da cacapa */
        SFX(SFX_ABIL, 70);
        if (why) setmsg(why);
        else if (conSel == 0) { sprintf(tb, "PAREDE NA BOLA %d (QUADRADO TROCA O ALVO)", copTgt); setmsg(tb); }
        else setmsg("ENTULHO PRONTO: 3 BLOCOS NA MESA (O: TROCAR)");
        return;
    }
    if (ab == AB_MARRETA) {                               /* O: abre o seletor e passa CORNETA > CHIQUITOLINA > MARRETA BIONICA > fechar */
        const char *why;
        if (!chOpen) { chOpen = 1; chSel = 0; } else chSel++;
        if (chSel > 2) { chOpen = 0; chSel = 0; abilArm = 0; setmsg("HABILIDADE CANCELADA: CHAPOLIN"); return; }
        why = chWhy(chSel);
        abilArm = (why == NULL);
        if (chSel == 0 && abilArm) copTgt = cornBest();   /* alvo inicial: a bola do adversario mais perto da cacapa */
        SFX(SFX_ABIL, 70);
        if (why) setmsg(why);
        else if (chSel == 0) { sprintf(tb, "CORNETA NA BOLA %d (QUADRADO TROCA O ALVO)", copTgt); setmsg(tb); }
        else { sprintf(tb, "%s PRONTA (O: TROCAR)", CH_NAME[chSel]); setmsg(tb); }
        return;
    }
    abilArm = !abilArm;
    if (abilArm) SFX(SFX_ABIL, 70);
    sprintf(tb, abilArm ? "HABILIDADE PRONTA: %s" : "HABILIDADE CANCELADA: %s", abLabel(ab));
    setmsg(tb);
}

