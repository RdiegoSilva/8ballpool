/* ---------- SINUCA RUN: mapa, loja, descanso e eventos ---------- */
static void runLeave(void);
static int runReach(int c)                            /* da pra ir para a coluna c do proximo andar? */
{
    int nf = runFloor + 1;
    if (nf >= MAP_F) return 0;
    if (runMapT[nf][c] == NT_BOSS) return c == 1;
    if (runFloor < 0) return 1;
    return abs(c - runCol) <= 1;
}

/* ---------- LIGA DOS 21: entrada, partida, telas ---------- */
static void ligaLeave(void)                           /* volta ao menu: devolve as escolhas da tela de configuracao */
{
    if (lgSaved) {
        gmode = lgSaveGm; botLevel = lgSaveLvl; tableSel = lgSaveTab; charSel[1] = lgSaveOpp; charSel[0] = lgSaveMe;
        charRand[0] = lgSaveRnd0; charRand[1] = lgSaveRnd1; timeSel = lgSaveTime; lgSaved = 0;
    }
    lgOn = 0; lgShow = 0;
}
static void ligaOpen(void)
{
    lgSaveGm = gmode; lgSaveLvl = botLevel; lgSaveTab = tableSel; lgSaveOpp = charSel[1]; lgSaveMe = charSel[0]; lgSaveTime = timeSel;
    lgSaveRnd0 = charRand[0]; lgSaveRnd1 = charRand[1]; lgSaved = 1;
    lgHave = ligaLoad();
    lgOn = 1; lgShow = 1; lgSel = (lgHave && lg.done && !cupPend()) ? 5 : 0; lgNewFmt = 0;      /* temporada encerrada: ja cai em NOVA TEMPORADA */
    lgScr = lgHave ? LS_HUB : LS_NEW;
    state = S_OVER; overT = 100;                      /* as telas da liga ficam sobre a tela de fim de partida (sem partida atras) */
}
static int ligaOppLevel(int opp) { int lv = (lg.rate[opp] - 20) / 13; return lv < 0 ? 0 : (lv > NLEVELS - 1 ? NLEVELS - 1 : lv); }
static int ligaNextOpp(void)                          /* adversario da proxima rodada (ou do jogo de copa); -1 = folga */
{
    int pa[11], pb[11], bye, n, k;
    if (lg.done) return cupPend() ? lg.cupOpp : -1;
    if (natPend()) return lg.natOpp;
    n = ligaPairs(lg.div[lg.me], lg.round, pa, pb, &bye);
    for (k = 0; k < n; k++) { if (pa[k] == lg.me) return pb[k]; if (pb[k] == lg.me) return pa[k]; }
    return -1;
}
static void ligaPlay(void)                            /* joga a rodada: partida MINI contra o BOT (ou folga: so sorteia os jogos) */
{
    int opp;
    lgCupMatch = lg.done || natPend();
    if (!lgCupMatch) ligaRoundBegin();
    opp = ligaNextOpp();
    if (opp < 0 && lg.done) return;
    if (opp < 0) { ligaFinishRound(0); lgScr = LS_ROUND; lgSel = 0; return; }
    rs += 7919 + menuT; seqNow = 0;
    training = 0; tourney = 0; oppSel = 0; duoSel = 0;
    gmode = lgMode; botLevel = lgDiff ? lgDiff - 1 : ligaOppLevel(opp);
    if (lg.done && lg.cupPh == 5 && !lgDiff && botLevel < NLEVELS - 1) botLevel++;      /* Mundial: adversario um nivel acima */
    timeSel = lgTime ? lgTime : (lgCupMatch ? 1 : 0);                                      /* copas (mata-mata): padrao 15 s */
    charSel[0] = lg.me; charSel[1] = opp; charRand[0] = charRand[1] = 0;
    tableSel = (int)(rnd() % NTABLES);
    wbSel[1] = wbSel[0];
    setSkins(gmode == GM_BR);
    abilOn = 0; onlyClassic = 1;                      /* liga: sem poderes e sem tacos, so o taco padrao */
    lgShow = 0;
    vsBegin(0);
}
/* ---------- MODO DEV da liga (senha 4040 em OPCOES > SENHAS): pula partes da temporada para testar tabela, copas, Mundial, historico ---------- */
static void devSimTo(int target, int autoNat)         /* simula rodadas (inclusive as do seu time) ate a rodada target (indice) */
{
    int guard = 0;
    while (!lg.done && lg.round < target && guard++ < 100) {
        if (natPend()) { if (!autoNat) break; while (natPend()) natMatchEnd((int)(rnd() % 2)); }
        ligaFinishRound(0);
    }
    if (autoNat) while (natPend()) natMatchEnd((int)(rnd() % 2));
}
static void devCloseSeason(int mode)                  /* mode 0 = termina normal, 1 = seu time campeao, 2 = seu time em ultimo */
{
    devSimTo(lgRounds() - 1, 1);
    if (lg.done) return;
    if (mode == 1) lg.pts[lg.me] += 1000;
    else if (mode == 2) lg.pts[lg.me] = -1000;
    ligaFinishRound(0);
}
static void devRun(int item)
{
    int guard;
    if (item < 5 && lg.done) { devMsg = "TEMPORADA JA ENCERRADA: FACA UMA NOVA"; return; }
    switch (item) {
    case 0: devSimTo(lgRounds() - 1, 1); devMsg = "PRONTO: ULTIMA RODADA"; break;
    case 1: if (natPend()) { devMsg = "JOGUE A COPA NACIONAL ANTES"; break; } ligaFinishRound(0); devMsg = "RODADA SORTEADA"; break;
    case 2: devSimTo(lgRounds() / 2, 0); devMsg = natPend() ? "MEIO DA TEMPORADA: COPA NACIONAL ABERTA" : "MEIO DA TEMPORADA"; break;
    case 3: devCloseSeason(1); devMsg = "TEMPORADA FECHADA: SEU TIME CAMPEAO"; break;
    case 4: devCloseSeason(2); devMsg = "TEMPORADA FECHADA: SEU TIME EM ULTIMO"; break;
    case 5:
        for (guard = 0; guard < 12 && (cupPend() || natPend()); guard++) { if (cupPend()) cupMatchEnd((int)(rnd() % 2)); else natMatchEnd((int)(rnd() % 2)); }
        devMsg = "JOGOS DE COPA SIMULADOS"; break;
    default: lgScr = LS_HUB; break;
    }
}
static void ligaInput(unsigned int pressed)
{
    if (!lgShow) {                                    /* tela normal de fim de partida: X abre os resultados da rodada */
        if (overT > 40 && (pressed & PAD_CROSS)) { lgShow = 1; lgScr = lgCupMatch ? LS_END : LS_ROUND; }
        else if (overT > 40 && (pressed & PAD_START)) { ligaLeave(); menuInit(); state = S_MENU; }
        return;
    }
    if (overT <= 75) return;
    switch (lgScr) {
    case LS_NEW:
        if (pressed & (PAD_LEFT | PAD_RIGHT | PAD_UP | PAD_DOWN)) lgNewFmt ^= 1;
        if (pressed & PAD_CROSS) { ligaNew(lgNewFmt); lgScr = LS_HUB; lgSel = 0; }
        else if (pressed & PAD_CIRCLE) { if (lgHave) lgScr = LS_HUB; else { ligaLeave(); menuInit(); state = S_MENU; } }
        return;
    case LS_HUB:
        if (pressed & (PAD_LEFT | PAD_UP))    lgSel = (lgSel + 6) % 7;
        if (pressed & (PAD_RIGHT | PAD_DOWN)) lgSel = (lgSel + 1) % 7;
        if (devMode && (pressed & PAD_SQUARE)) { lgScr = LS_DEV; devSel = 0; devMsg = ""; return; }
        if (pressed & PAD_CROSS) {
            if (lgSel == 0) { if (lg.done && !cupPend()) lgScr = LS_END; else if (ligaNextOpp() < 0) ligaPlay(); else { lgScr = LS_PREP; lgPrepSel = 3; } }
            else if (lgSel == 1) lgScr = LS_TABLE;
            else if (lgSel == 2) lgScr = LS_ROUND;
            else if (lgSel == 3) lgScr = LS_TOP;
            else if (lgSel == 4) lgScr = LS_HIST;
            else if (lgSel == 5) { lgNewFmt = lg.fmt; lgScr = LS_NEW; }
            else { ligaLeave(); menuInit(); state = S_MENU; }
        } else if (pressed & (PAD_CIRCLE | PAD_START)) { ligaLeave(); menuInit(); state = S_MENU; }
        return;
    case LS_DEV:
        if (pressed & PAD_UP)   devSel = (devSel + 6) % 7;
        if (pressed & PAD_DOWN) devSel = (devSel + 1) % 7;
        if (pressed & PAD_CROSS) { devMsg = ""; devRun(devSel); ligaSave(); }
        else if (pressed & (PAD_CIRCLE | PAD_START)) lgScr = LS_HUB;
        return;
    case LS_PREP:
        if (pressed & PAD_UP)   lgPrepSel = (lgPrepSel + 3) % 4;
        if (pressed & PAD_DOWN) lgPrepSel = (lgPrepSel + 1) % 4;
        if (pressed & (PAD_LEFT | PAD_RIGHT)) {
            int d = (pressed & PAD_RIGHT) ? 1 : -1;
            if (lgPrepSel == 0) lgMode = (lgMode + d + NGM) % NGM;
            else if (lgPrepSel == 1) lgDiff = (lgDiff + d + NLEVELS + 1) % (NLEVELS + 1);
            else if (lgPrepSel == 2) lgTime = (lgTime + d + NTIMES) % NTIMES;
        }
        if (pressed & PAD_CROSS) { if (lgPrepSel == 3) ligaPlay(); else lgPrepSel = (lgPrepSel + 1) % 4; }
        else if (pressed & (PAD_CIRCLE | PAD_START)) lgScr = LS_HUB;
        return;
    default:
        if (pressed & (PAD_CROSS | PAD_CIRCLE)) { lgScr = LS_HUB; if (lg.done && !cupPend()) lgSel = 5; }
        return;
    }
}
static void ligaNum(float xr, float y, int v, u64 c)  /* numero alinhado a direita em xr */
{
    char b[16];
    sprintf(b, "%d", v);
    text(xr - tw(0.26f, b), y, 0.26f, c, b);
}
static const char *cupTitle(void)                     /* ex.: LIBERTADORES - SEMIFINAL */
{
    static char cb[48];
    int ph = lg.cupPh;
    if (!lg.done) { sprintf(cb, "COPA NACIONAL - %s", lg.natN == 8 ? "QUARTAS" : (lg.natN == 4 ? "SEMIFINAL" : "FINAL")); return cb; }
    sprintf(cb, "%s - %s", ph <= 2 ? "LIBERTADORES" : (ph <= 4 ? "SUL-AMERICANA" : "MUNDIAL"), (ph == 1 || ph == 3) ? "SEMIFINAL" : "FINAL");
    return cb;
}
static void drawLigaOverlay(void)
{
    char buf[128];
    int i, ord[LG_N], NR = lgRounds(), nT = 0;
    if (!lgShow || overT <= 75) return;
    rect(0, 0, 640, 448, COL(8, 34, 24));
    rect(0, 0, 640, 40, COL(14, 80, 44));
    rect(0, 40, 640, 43, COL(255, 215, 40));
    runCenter(8.0f, 0.7f, COL(255, 225, 60), "LIGA DOS 21");
    if (lgScr == LS_NEW) {
        runCenter(70.0f, 0.46f, COL(255, 245, 190), "NOVA TEMPORADA");
        runCenter(100.0f, 0.3f, COL(200, 225, 205), "SERIE A (12) E SERIE B (9): 3 SOBEM E 3 CAEM. VAGAS NAS COPAS!");
        sprintf(buf, "SEU TIME: %s", CHAR_NAME[(charSel[0] >= 0 && charSel[0] < LG_N) ? charSel[0] : 0]);
        runCenter(124.0f, 0.36f, COL(255, 215, 70), buf);
        runBoxDraw(60.0f, 170.0f, 300.0f, 250.0f, lgNewFmt == 0);
        runBoxDraw(340.0f, 170.0f, 580.0f, 250.0f, lgNewFmt == 1);
        text(180.0f - tw(0.36f, "TURNO UNICO") * 0.5f, 188.0f, 0.36f, COL(255, 255, 255), "TURNO UNICO");
        text(180.0f - tw(0.26f, "11 RODADAS NA SERIE A") * 0.5f, 216.0f, 0.26f, COL(190, 215, 200), "11 RODADAS NA SERIE A");
        text(460.0f - tw(0.34f, "TURNO E RETURNO") * 0.5f, 188.0f, 0.34f, COL(255, 255, 255), "TURNO E RETURNO");
        text(460.0f - tw(0.26f, "22 RODADAS, PREMIO EM DOBRO") * 0.5f, 216.0f, 0.26f, COL(190, 215, 200), "22 RODADAS, PREMIO EM DOBRO");
        if (lgHave) runCenter(290.0f, 0.28f, COL(255, 150, 130), "ATENCAO: A TEMPORADA ATUAL SERA SUBSTITUIDA");
        runCenter(400.0f, 0.32f, COL(200, 215, 205), lgHave ? "ESQUERDA/DIREITA ESCOLHE   X COMECA   O VOLTA" : "ESQUERDA/DIREITA ESCOLHE   X COMECA   O SAI");
        return;
    }
    sprintf(buf, "TEMPORADA %d   SERIE %c   RODADA %d/%d", lg.season, lg.div[lg.me] ? 'B' : 'A', lg.round < NR ? lg.round + 1 : NR, NR);
    runCenter(48.0f, 0.32f, COL(210, 235, 215), buf);
    nT = ligaOrder(ord);
    if (lgScr == LS_HUB) {
        static const char *HI[7] = { "JOGAR RODADA", "TABELA", "RESULTADOS", "ARTILHEIROS", "TROFEUS E HISTORICO", "NOVA TEMPORADA", "SAIR" };
        int opp = ligaNextOpp();
        const char *h0 = lg.done ? (cupPend() ? "JOGAR COPA" : "VER RESULTADO FINAL") : (natPend() ? "JOGAR COPA NACIONAL" : (opp < 0 ? "SORTEAR RODADA (FOLGA)" : HI[0]));
        sprintf(buf, "SEU TIME: %s    POSICAO: %d    PONTOS: %d", CHAR_NAME[lg.me], ligaPos(lg.me), lg.pts[lg.me]);
        runCenter(70.0f, 0.34f, COL(255, 215, 70), buf);
        if (cupPend() || natPend()) {
            sprintf(buf, "%s: %s x %s", cupTitle(), CHAR_NAME[lg.me], CHAR_NAME[opp]);
            runCenter(90.0f, 0.28f, COL(255, 225, 90), buf);
        } else if (lg.done) runCenter(90.0f, 0.28f, COL(150, 255, 170), "TEMPORADA ENCERRADA - ESCOLHA NOVA TEMPORADA PARA JOGAR");
        else if (opp < 0) runCenter(90.0f, 0.3f, COL(200, 225, 205), "NESTA RODADA SEU TIME FOLGA");
        else {
            sprintf(buf, "PROXIMO JOGO: %s x %s  (%s, ESTILO %s)", CHAR_NAME[lg.me], CHAR_NAME[opp], LVL_NAME[lgDiff ? lgDiff - 1 : ligaOppLevel(opp)], STY_NAME[CHAR_STY[opp]]);
            runCenter(90.0f, 0.28f, COL(200, 225, 205), buf);
        }
        for (i = 0; i < 7; i++) {
            runBoxDraw(170.0f, 112.0f + i * 40.0f * 0.85f, 470.0f, 138.0f + i * 40.0f * 0.85f, lgSel == i);
            text(320.0f - tw(0.34f, i == 0 ? h0 : HI[i]) * 0.5f, 118.0f + i * 40.0f * 0.85f, 0.34f, lgSel == i ? COL(255, 235, 110) : COL(225, 235, 228), i == 0 ? h0 : HI[i]);
        }
        runCenter(400.0f, 0.32f, COL(200, 215, 205), devMode ? "CIMA/BAIXO ESCOLHE   X CONFIRMA   O SAI   QUADRADO: DEV" : "CIMA/BAIXO ESCOLHE   X CONFIRMA   O SAI");
    } else if (lgScr == LS_TABLE) {
        text(44.0f, 50.0f + 6.0f, 0.24f, COL(170, 200, 180), "POS");
        text(86.0f, 56.0f, 0.24f, COL(170, 200, 180), "TIME");
        text(210.0f - tw(0.24f, "J"), 56.0f, 0.24f, COL(170, 200, 180), "J"); text(240.0f - tw(0.24f, "V"), 56.0f, 0.24f, COL(170, 200, 180), "V");
        text(270.0f - tw(0.24f, "D"), 56.0f, 0.24f, COL(170, 200, 180), "D"); text(306.0f - tw(0.24f, "BP"), 56.0f, 0.24f, COL(170, 200, 180), "BP");
        text(342.0f - tw(0.24f, "SB"), 56.0f, 0.24f, COL(170, 200, 180), "SB"); text(386.0f - tw(0.24f, "PTS"), 56.0f, 0.24f, COL(255, 225, 120), "PTS");
        for (i = 0; i < nT; i++) {
            int t = ord[i], me = (t == lg.me);
            float y = 70.0f + i * 20.0f;
            u64 zc = lg.div[lg.me] == 0 ? (i < 4 ? COL(80, 220, 120) : (i < 8 ? COL(90, 160, 255) : (i >= nT - 3 ? COL(255, 90, 90) : COL(60, 90, 70))))
                                        : (i < 3 ? COL(80, 220, 120) : COL(60, 90, 70));
            u64 tc = me ? COL(255, 235, 110) : COL(225, 235, 228);
            if (me) rect(40.0f, y - 2.0f, 400.0f, y + 15.0f, CA(255, 215, 70, 0x30));
            rect(40.0f, y - 2.0f, 44.0f, y + 15.0f, zc);
            ligaNum(68.0f, y, i + 1, tc);
            text(86.0f, y, 0.26f, tc, CHAR_NAME[t]);
            ligaNum(210.0f, y, lg.w[t] + lg.l[t], tc); ligaNum(240.0f, y, lg.w[t], tc); ligaNum(270.0f, y, lg.l[t], tc);
            ligaNum(306.0f, y, lg.pf[t], tc); ligaNum(342.0f, y, lg.gd[t], tc); ligaNum(386.0f, y, lg.pts[t], me ? COL(255, 235, 110) : COL(255, 225, 120));
        }
        if (lg.div[lg.me] == 0) {
            rect(430.0f, 72.0f, 434.0f, 84.0f, COL(80, 220, 120));  text(442.0f, 73.0f, 0.22f, COL(200, 225, 205), "LIBERTADORES (1-4)");
            rect(430.0f, 92.0f, 434.0f, 104.0f, COL(90, 160, 255)); text(442.0f, 93.0f, 0.22f, COL(200, 225, 205), "SUL-AMERICANA (5-8)");
            rect(430.0f, 112.0f, 434.0f, 124.0f, COL(255, 90, 90)); text(442.0f, 113.0f, 0.22f, COL(200, 225, 205), "REBAIXAMENTO (3 ULT.)");
        } else {
            rect(430.0f, 72.0f, 434.0f, 84.0f, COL(80, 220, 120));  text(442.0f, 73.0f, 0.22f, COL(200, 225, 205), "SOBE PARA A SERIE A");
        }
        text(430.0f, 140.0f, 0.2f, COL(150, 175, 160), "BP BOLAS PRO");
        text(430.0f, 152.0f, 0.2f, COL(150, 175, 160), "SB SALDO DE BOLAS");
        runCenter(400.0f, 0.32f, COL(200, 215, 205), "X OU O VOLTA");
    } else if (lgScr == LS_DEV) {
        static const char *DV[7] = { "PULAR PARA A ULTIMA RODADA", "SORTEAR 1 RODADA", "IR PARA O MEIO (COPA NACIONAL)", "FECHAR TEMPORADA: SEU TIME CAMPEAO",
                                     "FECHAR TEMPORADA: SEU TIME EM ULTIMO", "SIMULAR SEUS JOGOS DE COPA", "VOLTAR" };
        runCenter(54.0f, 0.4f, COL(255, 120, 110), "MODO DEV");
        sprintf(buf, "TEMPORADA %d  SERIE %c  RODADA %d/%d  %s", lg.season, lg.div[lg.me] ? 'B' : 'A', lg.round < NR ? lg.round + 1 : NR, NR,
                lg.done ? "(ENCERRADA)" : (natPend() ? "(COPA NACIONAL)" : ""));
        runCenter(82.0f, 0.28f, COL(200, 225, 205), buf);
        for (i = 0; i < 7; i++) {
            float y0 = 104.0f + i * 34.0f;
            runBoxDraw(130.0f, y0, 510.0f, y0 + 28.0f, devSel == i);
            text(320.0f - tw(0.3f, DV[i]) * 0.5f, y0 + 8.0f, 0.3f, devSel == i ? COL(255, 235, 110) : COL(225, 235, 228), DV[i]);
        }
        if (devMsg[0]) runCenter(350.0f, 0.32f, COL(150, 255, 170), devMsg);
        runCenter(376.0f, 0.26f, COL(255, 190, 120), "SO PARA TESTES: MEXE NA SUA TEMPORADA SALVA");
        runCenter(400.0f, 0.32f, COL(200, 215, 205), "CIMA/BAIXO ESCOLHE   X EXECUTA   O VOLTA");
    } else if (lgScr == LS_HIST) {
        static const char *TN[6] = { "LIBERT.", "SUL-AM.", "MUNDIAL", "C.NACIONAL", "SERIE A", "SERIE B" };
        int k, shown = 0, sn;
        runCenter(54.0f, 0.4f, COL(255, 245, 190), "SALA DE TROFEUS");
        for (k = 0; k < 6; k++) {
            float cx = 80.0f + k * 96.0f, y = 80.0f;
            u64 c = lg.titles[k] > 0 ? (k == 0 ? COL(255, 215, 70) : (k == 1 ? COL(120, 170, 255) : (k == 2 ? COL(255, 150, 60) : (k == 3 ? COL(150, 230, 150) : (k == 4 ? COL(255, 255, 255) : COL(210, 170, 120)))))) : COL(60, 72, 66);
            rect(cx - 10, y, cx + 10, y + 12, c);  rect(cx - 6, y + 12, cx + 6, y + 16, c);  rect(cx - 2, y + 16, cx + 2, y + 22, c);  rect(cx - 9, y + 22, cx + 9, y + 26, c);
            rect(cx - 15, y + 2, cx - 10, y + 4, c); rect(cx - 15, y + 2, cx - 13, y + 9, c); rect(cx - 15, y + 8, cx - 10, y + 10, c);
            rect(cx + 10, y + 2, cx + 15, y + 4, c); rect(cx + 13, y + 2, cx + 15, y + 9, c); rect(cx + 10, y + 8, cx + 15, y + 10, c);
            text(cx - tw(0.2f, TN[k]) * 0.5f, y + 32.0f, 0.2f, COL(190, 205, 195), TN[k]);
            sprintf(buf, "x%d", lg.titles[k]);
            text(cx - tw(0.3f, buf) * 0.5f, y + 44.0f, 0.3f, lg.titles[k] > 0 ? COL(255, 235, 110) : COL(110, 125, 118), buf);
        }
        runCenter(146.0f, 0.3f, COL(150, 255, 170), "HISTORICO DE TEMPORADAS");
        text(40.0f, 168.0f, 0.22f, COL(150, 175, 160), "TEMP");  text(100.0f, 168.0f, 0.22f, COL(150, 175, 160), "SERIE");
        text(180.0f, 168.0f, 0.22f, COL(150, 175, 160), "LUGAR"); text(260.0f, 168.0f, 0.22f, COL(150, 175, 160), "CAMPEAO DA SERIE");
        text(450.0f, 168.0f, 0.22f, COL(150, 175, 160), "SEUS TITULOS");
        for (sn = lg.season; sn >= 1 && shown < 8; sn--) {
            int e = (sn - 1) & 7;
            char tg[40];
            float y = 186.0f + shown * 22.0f;
            if (lg.hist[e][0] != sn) continue;
            tg[0] = 0;
            if (lg.hist[e][4] & 1)  strcat(tg, "LIB ");
            if (lg.hist[e][4] & 2)  strcat(tg, "SUL ");
            if (lg.hist[e][4] & 4)  strcat(tg, "MUN ");
            if (lg.hist[e][4] & 8)  strcat(tg, "NAC ");
            if (lg.hist[e][4] & 16) strcat(tg, "SERIE-A ");
            if (lg.hist[e][4] & 32) strcat(tg, "SERIE-B ");
            if (!tg[0]) strcpy(tg, "--");
            sprintf(buf, "%d", sn);                    text(40.0f, y, 0.28f, COL(255, 235, 110), buf);
            sprintf(buf, "%c", lg.hist[e][1] ? 'B' : 'A'); text(100.0f, y, 0.28f, COL(225, 235, 228), buf);
            sprintf(buf, "%d.", lg.hist[e][2]);        text(180.0f, y, 0.28f, lg.hist[e][2] == 1 ? COL(150, 255, 170) : COL(225, 235, 228), buf);
            text(260.0f, y, 0.26f, COL(225, 235, 228), CHAR_NAME[lg.hist[e][3]]);
            text(450.0f, y, 0.22f, COL(255, 215, 70), tg);
            if (lg.hist[e][5] != lg.hist[e][1]) text(214.0f, y, 0.22f, lg.hist[e][5] ? COL(255, 120, 110) : COL(150, 255, 170), lg.hist[e][5] ? "CAIU" : "SUBIU");
            shown++;
        }
        if (!shown) runCenter(230.0f, 0.3f, COL(150, 175, 160), "TERMINE UMA TEMPORADA PARA COMECAR O HISTORICO");
        runCenter(400.0f, 0.32f, COL(200, 215, 205), "X OU O VOLTA");
    } else if (lgScr == LS_PREP) {
        int opp = ligaNextOpp(), r;
        char v[40], tbuf[40], mbuf[40];
        runCenter(70.0f, 0.4f, COL(255, 245, 190), (lg.done || natPend()) ? cupTitle() : "ANTES DA PARTIDA");
        if (opp >= 0) { sprintf(buf, "%s x %s   (ESTILO %s)", CHAR_NAME[lg.me], CHAR_NAME[opp], STY_NAME[CHAR_STY[opp]]); runCenter(96.0f, 0.3f, COL(200, 225, 205), buf); }
        if (lgDiff) sprintf(v, "< %s >", LVL_NAME[lgDiff - 1]);
        else sprintf(v, "< AUTOMATICA: %s >", LVL_NAME[ligaOppLevel(opp >= 0 ? opp : 0)]);
        if (lgTime) sprintf(tbuf, "< %d SEGUNDOS >", TIME_SEC[lgTime]); else sprintf(tbuf, "< SEM TEMPO >");
        sprintf(mbuf, "< %s >", GMN[lgMode]);
        for (r = 0; r < 4; r++) {
            float y0 = 116.0f + r * 52.0f;
            const char *lab = r == 0 ? "MODO DE JOGO" : (r == 1 ? "DIFICULDADE" : (r == 2 ? "TEMPO POR JOGADA" : "COMECAR PARTIDA"));
            runBoxDraw(130.0f, y0, 510.0f, y0 + 44.0f, lgPrepSel == r);
            if (r == 3) text(320.0f - tw(0.36f, lab) * 0.5f, y0 + 14.0f, 0.36f, lgPrepSel == r ? COL(255, 235, 110) : COL(225, 235, 228), lab);
            else {
                const char *val = r == 0 ? mbuf : (r == 1 ? v : tbuf);
                text(320.0f - tw(0.26f, lab) * 0.5f, y0 + 6.0f, 0.26f, COL(170, 195, 180), lab);
                text(320.0f - tw(0.34f, val) * 0.5f, y0 + 24.0f, 0.34f, lgPrepSel == r ? COL(255, 235, 110) : COL(255, 255, 255), val);
            }
        }
        runCenter(336.0f, 0.28f, COL(150, 255, 170), "SEM PODERES E SEM TACOS: SO O TACO PADRAO");
        runCenter(400.0f, 0.32f, COL(200, 215, 205), "CIMA/BAIXO ESCOLHE   ESQ/DIR MUDA   X CONFIRMA   O VOLTA");
    } else if (lgScr == LS_ROUND) {
        if (lg.lastRound < 0 || lg.lastN <= 0) runCenter(120.0f, 0.4f, COL(200, 225, 205), "NENHUMA RODADA JOGADA AINDA");
        else {
            sprintf(buf, "RESULTADOS DA RODADA %d", lg.lastRound + 1);
            runCenter(66.0f, 0.4f, COL(255, 245, 190), buf);
            for (i = 0; i < lg.lastN; i++) {
                int a = lg.lastA[i], b = lg.lastB[i], wa = lg.lastWA[i], lp = lg.lastLP[i], mine = (a == lg.me || b == lg.me);
                float y = 94.0f + i * 25.0f;
                u64 c = mine ? COL(255, 235, 110) : COL(225, 235, 228);
                if (mine) rect(60.0f, y - 4.0f, 580.0f, y + 16.0f, CA(255, 215, 70, 0x30));
                char sa[8], sb[8];
                sprintf(sa, "%d", wa ? 3 : lp);
                sprintf(sb, "%d", wa ? lp : 3);
                text(288.0f - tw(0.32f, CHAR_NAME[a]), y, 0.32f, wa ? c : COL(160, 175, 165), CHAR_NAME[a]);
                text(312.0f - tw(0.34f, sa), y, 0.34f, COL(255, 255, 255), sa);
                text(320.0f - tw(0.34f, "X") * 0.5f, y, 0.34f, COL(255, 255, 255), "X");
                text(328.0f, y, 0.34f, COL(255, 255, 255), sb);
                text(328.0f + tw(0.34f, sb) + 12.0f, y, 0.32f, wa ? COL(160, 175, 165) : c, CHAR_NAME[b]);
            }
            if (lg.lastBye >= 0 && lg.lastBye < LG_N) { sprintf(buf, "FOLGA: %s", CHAR_NAME[lg.lastBye]); runCenter(94.0f + lg.lastN * 25.0f + 6.0f, 0.28f, COL(170, 190, 175), buf); }
        }
        runCenter(400.0f, 0.32f, COL(200, 215, 205), "X OU O VOLTA");
    } else if (lgScr == LS_TOP) {
        int top[LG_N], j, t;
        for (i = 0; i < LG_N; i++) top[i] = i;
        for (i = 1; i < LG_N; i++) { t = top[i]; for (j = i - 1; j >= 0 && (lg.pf[t] > lg.pf[top[j]] || (lg.pf[t] == lg.pf[top[j]] && t < top[j])); j--) top[j + 1] = top[j]; top[j + 1] = t; }
        runCenter(66.0f, 0.4f, COL(255, 245, 190), "ARTILHEIROS (BOLAS ENCACAPADAS)");
        for (i = 0; i < 10; i++) {
            float y = 100.0f + i * 24.0f;
            u64 c = top[i] == lg.me ? COL(255, 235, 110) : COL(225, 235, 228);
            sprintf(buf, "%d.", i + 1);
            text(200.0f, y, 0.32f, c, buf);
            text(240.0f, y, 0.32f, c, CHAR_NAME[top[i]]);
            sprintf(buf, "%d", lg.pf[top[i]]);
            text(440.0f - tw(0.32f, buf), y, 0.32f, COL(255, 225, 120), buf);
        }
        runCenter(400.0f, 0.32f, COL(200, 215, 205), "X OU O VOLTA");
    } else {
        int pos = ligaPos(lg.me), d = lg.div[lg.me], ph = lg.cupPh;
        const char *zm;
        u64 zcol;
        runCenter(60.0f, 0.46f, COL(255, 245, 190), lg.done ? "TEMPORADA ENCERRADA" : "TEMPORADA EM ANDAMENTO");
        sprintf(buf, "CAMPEAO DA SERIE %c: %s", d ? 'B' : 'A', CHAR_NAME[ord[0]]);
        runCenter(94.0f, 0.4f, COL(255, 225, 60), buf);
        sprintf(buf, "SEU TIME: %s - %d. LUGAR COM %d PONTOS", CHAR_NAME[lg.me], pos, lg.pts[lg.me]);
        runCenter(122.0f, 0.3f, COL(225, 235, 228), buf);
        if (d == 0) {
            if (pos == 1)           { zm = "VOCE E O CAMPEAO!";        zcol = COL(150, 255, 170); }
            else if (pos <= 4)      { zm = "VAGA NA LIBERTADORES";     zcol = COL(110, 220, 140); }
            else if (pos <= 8)      { zm = "VAGA NA SUL-AMERICANA";    zcol = COL(120, 170, 255); }
            else if (pos >= nT - 2) { zm = "REBAIXADO PARA A SERIE B"; zcol = COL(255, 120, 110); }
            else                    { zm = "MEIO DA TABELA";           zcol = COL(200, 210, 205); }
        } else {
            if (pos <= 3)           { zm = "ACESSO A SERIE A!";        zcol = COL(150, 255, 170); }
            else                    { zm = "FICA NA SERIE B";          zcol = COL(200, 210, 205); }
        }
        runCenter(146.0f, 0.34f, zcol, zm);
        sprintf(buf, "PREMIO DA TEMPORADA: +%d MOEDAS", lg.prize);
        runCenter(172.0f, 0.34f, COL(255, 215, 70), buf);
        if (lg.done) {
            if (lg.libCh >= 0) sprintf(buf, "LIBERTADORES: %s%s", CHAR_NAME[lg.libCh], lg.libCh == lg.me ? " (VOCE!)" : "");
            else sprintf(buf, "LIBERTADORES: EM ANDAMENTO");
            runCenter(204.0f, 0.28f, COL(80, 220, 120), buf);
            if (lg.suCh >= 0) sprintf(buf, "SUL-AMERICANA: %s%s", CHAR_NAME[lg.suCh], lg.suCh == lg.me ? " (VOCE!)" : "");
            else sprintf(buf, "SUL-AMERICANA: %s", ph >= 3 ? "EM ANDAMENTO" : "AGUARDANDO");
            runCenter(224.0f, 0.28f, COL(120, 170, 255), buf);
            if (lg.mundRes) sprintf(buf, "MUNDIAL: %s x %s (EUROPA) - CAMPEAO: %s", CHAR_NAME[lg.libCh], CHAR_NAME[lg.mundOpp], CHAR_NAME[lg.mundRes == 1 ? lg.libCh : lg.mundOpp]);
            else sprintf(buf, "MUNDIAL: %s", ph >= 5 ? "EM ANDAMENTO" : "AGUARDANDO");
            runCenter(244.0f, 0.28f, COL(255, 215, 70), buf);
            if (lg.natCh >= 0) sprintf(buf, "COPA NACIONAL: %s%s", CHAR_NAME[lg.natCh], lg.natCh == lg.me ? " (VOCE!)" : "");
            else sprintf(buf, "COPA NACIONAL: --");
            runCenter(264.0f, 0.28f, COL(150, 230, 150), buf);
            runCenter(292.0f, 0.26f, COL(200, 225, 205), "TODOS OS SEUS TITULOS: MENU DA LIGA > TROFEUS E HISTORICO");
            if (lg.div2[lg.me] != d) runCenter(314.0f, 0.34f, d ? COL(150, 255, 170) : COL(255, 120, 110), d ? "NA PROXIMA TEMPORADA: SERIE A" : "NA PROXIMA TEMPORADA: SERIE B");
            else { sprintf(buf, "NA PROXIMA TEMPORADA: CONTINUA NA SERIE %c", d ? 'B' : 'A'); runCenter(314.0f, 0.3f, COL(200, 210, 205), buf); }
            if (lg.cupPrize + lg.natPrize > 0) { sprintf(buf, "PREMIOS DAS COPAS: +%d MOEDAS", lg.cupPrize + lg.natPrize); runCenter(338.0f, 0.3f, COL(255, 215, 70), buf); }
            if (cupPend()) runCenter(364.0f, 0.3f, COL(255, 225, 90), "VOCE TEM UM JOGO DE COPA: JOGUE NO MENU DA LIGA");
        }
        runCenter(400.0f, 0.32f, COL(200, 215, 205), "X OU O VOLTA");
    }
}

static void runGoMap(void) { runScr = RS_MAP; runMsg[0] = 0; runMapSel = 1; }
static void runMapGen(void)
{
    int f, c, any;
    runBossBase = (int)(rnd() % NBOSS);
    for (f = 0; f < MAP_F; f++) {
        for (c = 0; c < MAP_C; c++) {
            int r = (int)(rnd() % 100), t;
            if (f % 3 == 2) t = NT_BOSS;
            else if (f == 0) t = NT_MATCH;
            else if (r < 40) t = NT_MATCH;
            else if (r < 55) t = (f >= 3) ? NT_ELITE : NT_MATCH;
            else if (r < 70) t = NT_SHOP;
            else if (r < 85) t = NT_REST;
            else t = NT_EVT;
            runMapT[f][c] = (unsigned char)t;
        }
        if (f % 3 == 2) continue;
        if (f % 3 == 1) runMapT[f][(int)(rnd() % MAP_C)] = NT_REST;            /* antes de cada chefe ha um descanso */
        for (any = 0, c = 0; c < MAP_C; c++) if (runMapT[f][c] == NT_MATCH || runMapT[f][c] == NT_ELITE) any = 1;
        if (!any) runMapT[f][(int)(rnd() % MAP_C)] = NT_MATCH;                 /* sempre ha um caminho com partida */
    }
    for (f = 0; f < MAP_F; f++) runPath[f] = 1;
}
static int runPrice(int k) { return k == RC_VIDA ? 65 : (k < RC_T_IL ? 40 : 55); }
static void runShopBuild(void)
{
    int i;
    runBuildOffer();
    for (i = 0; i < 3; i++) { runShopCard[i] = runOffer[i]; runShopSold[i] = 0; }
    runSel = 0; runRem = 0; runMsg[0] = 0;
}
static int runRemList(int *ids)                       /* cartas que podem ser removidas: passivas e o taco (id 100) */
{
    int k, n = 0;
    for (k = RC_GORDA; k < RC_T_IL; k++) if (runCards & (1 << k)) ids[n++] = k;
    if (runCue > 0) ids[n++] = 100;
    return n;
}
static void runEvtResolve(int opt)
{
    int k, n, pool[NRC];
    if (opt == 1) { strcpy(runMsg, "VOCE SEGUIU EM FRENTE"); runEvtDone = 1; return; }
    switch (runEvt) {
    case 0:
        if (rnd() % 100 < 60) { runGold += 45; strcpy(runMsg, "ACHOU 45 MOEDAS!"); }
        else if (runLives > 1) { runLives--; strcpy(runMsg, "ERA UMA ARMADILHA! -1 VIDA"); }
        else strcpy(runMsg, "O BAU ESTAVA VAZIO");
        break;
    case 1:
        if (runGold < 30) { strcpy(runMsg, "SEM MOEDAS PARA APOSTAR"); return; }
        if (rnd() % 100 < 50) { runGold += 30; strcpy(runMsg, "VOCE GANHOU! +30 MOEDAS"); }
        else { runGold -= 30; strcpy(runMsg, "VOCE PERDEU 30 MOEDAS"); }
        break;
    case 2:
        if (runLives <= 1) { strcpy(runMsg, "VOCE PRECISA DE MAIS DE 1 VIDA"); return; }
        runLives--; runBuildOffer(); runSel = 0; runPick = 1; runPicksLeft = 1; runEvtDone = 1; runMsg[0] = 0;
        return;
    default:
        if (runGold < 40) { strcpy(runMsg, "SEM MOEDAS"); return; }
        for (n = 0, k = RC_GORDA; k < RC_T_IL; k++) if (!(runCards & (1 << k))) pool[n++] = k;
        if (n == 0) { strcpy(runMsg, "VOCE JA TEM TODAS AS PASSIVAS"); return; }
        runGold -= 40; k = pool[(int)(rnd() % (unsigned int)n)]; runCards |= 1 << k;
        sprintf(runMsg, "GANHOU: %s", RC_NAME[k]);
        break;
    }
    runEvtDone = 1;
}
static void runEnterNode(int col)
{
    if (!runReach(col)) return;
    runFloor++; runCol = col; runPath[runFloor] = col; runNodeT = runMapT[runFloor][col]; runMsg[0] = 0; runSel = 0;
    switch (runNodeT) {
    case NT_SHOP: runShopBuild(); runScr = RS_SHOP; break;
    case NT_REST: runScr = RS_REST; break;
    case NT_EVT:  runEvt = (int)(rnd() % 4); runEvtDone = 0; runScr = RS_EVT; break;
    default:      runNext(); break;
    }
}
static void runAfterPicks(void)                       /* terminou de escolher cartas: volta ao mapa (ou fecha a corrida no ultimo chefe) */
{
    if (runNodeT == NT_BOSS && runFloor >= MAP_F - 1) {
        runPrize = (runWin * 30 + 200) * (runHas(RC_MOEDAS) ? 2 : 1);
        shCoins += runPrize; if (shCoins > 999999) shCoins = 999999;
        shopSave();
        runScr = RS_WIN;
    } else runGoMap();
}
static void runOverInput(unsigned int pressed)        /* entradas da tela da corrida (mapa, cartas, loja, descanso, evento) */
{
    int c, n, ids[NRC + 1];
    if (overT <= 75) return;
    if (runPick) {
        if (pressed & PAD_LEFT)  runSel = (runSel + 2) % 3;
        if (pressed & PAD_RIGHT) runSel = (runSel + 1) % 3;
        if (pressed & PAD_CROSS) {
            runTake(runOffer[runSel]);
            if (--runPicksLeft > 0) { runBuildOffer(); runSel = 0; } else { runPick = 0; runAfterPicks(); }
        }
        return;
    }
    switch (runScr) {
    case RS_MAP:
        if (pressed & (PAD_LEFT | PAD_UP))    { c = runMapSel - 1; while (c >= 0 && !runReach(c)) c--; if (c >= 0) runMapSel = c; }
        if (pressed & (PAD_RIGHT | PAD_DOWN)) { c = runMapSel + 1; while (c < MAP_C && !runReach(c)) c++; if (c < MAP_C) runMapSel = c; }
        if (pressed & PAD_CROSS) runEnterNode(runMapSel);
        else if (pressed & PAD_START) { runLeave(); menuInit(); state = S_MENU; }
        return;
    case RS_SHOP:
        if (runRem) {
            n = runRemList(ids);
            if (n <= 0) { runRem = 0; return; }
            if (pressed & (PAD_LEFT | PAD_UP))    runRemSel = (runRemSel + n - 1) % n;
            if (pressed & (PAD_RIGHT | PAD_DOWN)) runRemSel = (runRemSel + 1) % n;
            if (pressed & PAD_CIRCLE) runRem = 0;
            if (pressed & PAD_CROSS) {
                if (ids[runRemSel] == 100) runCue = 0; else runCards &= ~(1 << ids[runRemSel]);
                runGold -= 25; runRem = 0; strcpy(runMsg, "CARTA REMOVIDA");
            }
            return;
        }
        if (pressed & (PAD_LEFT | PAD_UP))    runSel = (runSel + 5) % 6;
        if (pressed & (PAD_RIGHT | PAD_DOWN)) runSel = (runSel + 1) % 6;
        if (pressed & PAD_CROSS) {
            if (runSel < 3) {
                int k = runShopCard[runSel], pr = runPrice(k);
                if (runShopSold[runSel]) strcpy(runMsg, "JA COMPRADO");
                else if (runGold < pr) strcpy(runMsg, "SEM MOEDAS");
                else if (k == RC_VIDA && runLives >= 5) strcpy(runMsg, "VIDAS CHEIAS");
                else { runGold -= pr; runTake(k); runShopSold[runSel] = 1; sprintf(runMsg, "COMPROU: %s", RC_NAME[k]); }
            } else if (runSel == 3) {
                if (runLives >= 5) strcpy(runMsg, "VIDAS CHEIAS");
                else if (runGold < 55) strcpy(runMsg, "SEM MOEDAS");
                else { runGold -= 55; runLives++; strcpy(runMsg, "+1 VIDA"); }
            } else if (runSel == 4) {
                if (runRemList(ids) <= 0) strcpy(runMsg, "VOCE NAO TEM CARTAS");
                else if (runGold < 25) strcpy(runMsg, "SEM MOEDAS");
                else { runRem = 1; runRemSel = 0; runMsg[0] = 0; }
            } else runGoMap();
        }
        return;
    case RS_REST:
        if (pressed & (PAD_LEFT | PAD_RIGHT | PAD_UP | PAD_DOWN)) runSel ^= 1;
        if (pressed & PAD_CROSS) {
            if (runSel == 0) { if (runLives < 5) runLives++; else runGold += 25; runGoMap(); }
            else { runBuildOffer(); runSel = 0; runPick = 1; runPicksLeft = 1; }
        }
        return;
    case RS_EVT:
        if (runEvtDone) { if (pressed & PAD_CROSS) runGoMap(); return; }
        if (pressed & (PAD_LEFT | PAD_RIGHT | PAD_UP | PAD_DOWN)) runSel ^= 1;
        if (pressed & PAD_CROSS) runEvtResolve(runSel);
        return;
    case RS_WIN:
        if (pressed & PAD_CROSS) { runLeave(); menuInit(); state = S_MENU; }
        return;
    default:
        if (pressed & PAD_CROSS) {
            if (runDead) { runLeave(); menuInit(); state = S_MENU; } else runNext();
        } else if ((pressed & PAD_START) && !runDead) { runLeave(); menuInit(); state = S_MENU; }
        return;
    }
}
static void runStart(void)
{
    runSaveGm = gmode; runSaveLvl = botLevel; runSaveTab = tableSel; runSaveOpp = charSel[1]; runSaved = 1;
    runBoss = -1; runStolen = -1; runStolenCue = 0; runBossWon = 0;
    runOn = 1; runLives = 3; runWin = 0; runCards = 0; runCue = 0; runPick = 0; runDead = 0; runPrize = 0; runSel = 0;
    runGold = 0; runFloor = -1; runCol = 1; runNodeT = NT_MATCH; runPicksLeft = 1; runRem = 0; runMsg[0] = 0;
    runMapGen();                                      /* a corrida comeca no mapa (tela de fim de partida, sem partida atras) */
    state = S_OVER; overT = 100;
}
static void runLeave(void)                            /* volta ao menu: devolve as escolhas da tela de configuracao */
{
    if (runSaved) { gmode = runSaveGm; botLevel = runSaveLvl; tableSel = runSaveTab; charSel[1] = runSaveOpp; runSaved = 0; }
    runOn = 0;
}

static void nameOpen(int who)              /* abre o teclado na tela para o nome de um jogador */
{
    nameWho = who; nameCur = 0; state = S_NAME;
    if (strcmp(pnames[who], who ? "JOGADOR 2" : "JOGADOR 1") != 0) {      /* mantem o nome ja digitado */
        strncpy(nameBuf, pnames[who], 10); nameBuf[10] = 0; nameLen = (int)strlen(nameBuf);
    } else { nameBuf[0] = 0; nameLen = 0; }
}

static void confirmName(void)
{
    int n = nameLen;
    while (n > 0 && nameBuf[n - 1] == ' ') n--;
    nameBuf[n] = 0; nameLen = n;
    strcpy(pnames[nameWho], n > 0 ? nameBuf : (nameWho ? "JOGADOR 2" : "JOGADOR 1"));
    if (nameWho == 0 && (oppSel == 1 || (tourney && tDuo))) { nameOpen(1); return; }       /* versus: agora o nome do jogador 2 */
    startMatch();
}

static void setupInput(u32 pr)
{
    int v[NSR], n, d = 0, row;
    if (setStep != 1) csInit = 0;
    if (setStep == 1) { csInput(pr); return; }          /* etapa 1: seletor de personagem em grade */
    n = setRows(v);
    if (pr & PAD_UP)    setSel = (setSel + n - 1) % n;
    if (pr & PAD_DOWN)  setSel = (setSel + 1) % n;
    if (pr & PAD_LEFT)  d = -1;
    if (pr & PAD_RIGHT) d = 1;
    if (pr & PAD_CROSS) d = 1;
    if (pr & PAD_CIRCLE) {                                       /* O: etapa anterior (na primeira, volta ao menu) */
        if (setStep > 0) { setStep--; setSel = 0; } else state = S_MENU;
        return;
    }
    if (pr & PAD_R1) { if (setStep < NSTEPS - 1) { setStep++; setSel = 0; } return; }
    if (pr & PAD_L1) { if (setStep > 0) { setStep--; setSel = 0; } return; }
    row = v[setSel];
    if (row == SR_RPL && (pr & PAD_CROSS)) { repWatchPrev(); return; }                       /* X: assiste o replay da partida anterior */
    if (row == SR_NEXT && (pr & (PAD_CROSS | PAD_START))) { setStep++; setSel = 0; return; }
    if (row == SR_GO && (pr & (PAD_CROSS | PAD_START))) { nameOpen(0); return; }   /* abre a tela para digitar o nome */
    if (pr & PAD_START) {
        if (setStep < NSTEPS - 1) { setStep++; setSel = 0; } else nameOpen(0);
        return;
    }
    if (d == 0) return;
    switch (row) {
    case SR_OPP:   { int v2 = (oppSel + 2 * duoSel + (d < 0 ? 3 : 1)) % 4; oppSel = v2 & 1; duoSel = v2 >> 1; } break;
    case SR_TFR:   tDuo = !tDuo; break;
    case SR_TSZ:   tBig = !tBig; break;
    case SR_LVL:   botLevel = (botLevel + d + NLEVELS) % NLEVELS; break;
    case SR_TIME:  timeSel = (timeSel + d + NTIMES) % NTIMES; break;
    case SR_MODE:  gmode = (gmode + d + NGM) % NGM; break;
    case SR_TABLE: { int v; tabOrdInit(); v = tableRandom ? NTABLES : tabInv[tableSel]; v = (v + d + NTABLES + 1) % (NTABLES + 1); tableRandom = (v == NTABLES); if (!tableRandom) tableSel = tabOrd[v]; tableAuto = 0; } break;   /* ordem alfabetica; ultima opcao: ALEATORIA */
    case SR_ABIL:  if (tourney) { tAbil = !tAbil; if (tAbil) tClassic = 0; } else abilSel = !abilSel; break;   /* torneio: ligar habilidades libera os tacos */
    case SR_CLS:   if (tourney) tClassic = !tClassic; else clsSel = !clsSel; break;
    case SR_TAUTO: tableAuto = !tableAuto; break;
    case SR_BALLS: ballTheme = (ballTheme + d + NTHEMES) % NTHEMES; break;
    case SR_C0:    cycleColor(0, d); break;
    case SR_C1:    cycleColor(1, d); break;
    case SR_CH0:   cycleChar(0, d); break;
    case SR_CH1:   cycleChar(1, d); break;
    case SR_WB:    wbSel[0] = wbSel[1] = (wbSel[0] + d + NWB) % NWB; break;
    case SR_GD:    gdSel[0] = gdSel[1] = (gdSel[0] + d + NGD) % NGD; break;
    default: break;
    }
    n = setRows(v);
    if (setSel >= n) setSel = n - 1;
}

static void nameInput(u32 pr)
{
    if (pr & PAD_LEFT)  nameCur = (nameCur % 10 == 0) ? nameCur + 9 : nameCur - 1;
    if (pr & PAD_RIGHT) nameCur = (nameCur % 10 == 9) ? nameCur - 9 : nameCur + 1;
    if (pr & PAD_UP)    nameCur = (nameCur + 30) % 40;
    if (pr & PAD_DOWN)  nameCur = (nameCur + 10) % 40;
    if (pr & PAD_SELECT) { if (nameWho == 1) nameOpen(0); else state = S_SETUP; return; }
    if (pr & PAD_START)  { confirmName(); return; }
    if (pr & PAD_CIRCLE) { if (nameLen > 0) nameBuf[--nameLen] = 0; }
    if (pr & PAD_CROSS) {
        if (nameCur >= 38) { confirmName(); return; }
        if (nameCur == 37) { if (nameLen > 0) nameBuf[--nameLen] = 0; }
        else if (nameLen < 10) {
            nameBuf[nameLen++] = (nameCur == 36) ? ' ' : KBCH[nameCur];
            nameBuf[nameLen] = 0;
        }
    }
}

static void selBar(float x1, float x2, float y, float h);

static void rarRGB(int r, int *R3, int *G3, int *B3)                /* mesma cor do rarCol, em numeros */
{
    static const unsigned char RC[5][3] = { {120,190,255}, {110,230,150}, {200,120,255}, {255,110,190}, {255,215,70} };
    if (r >= 0 && r < 5) { *R3 = RC[r][0]; *G3 = RC[r][1]; *B3 = RC[r][2]; }
    else hue3(menuT * 0.01f, R3, G3, B3);
}

#ifndef CS_OUTLINE_ALL
#define CS_OUTLINE_ALL 0   /* 1 = todas as cartas da escolha com contorno (mais bonito, mas pesa no menu e pode faltar audio); 0 = so a carta em foco e as escolhidas */
#endif
static void textCF(float cx, float y, float sc, u64 c, const char *t, float maxw);
static void csTile(int slot, float x, float y)
{
    const float w = 62.0f, h = 50.0f;
    int i, ch = csChooser(), isCur = (slot == csPos && csStage < csN()), own = -1, col;
    float pu = 0.5f + 0.5f * sinf(menuT * 0.2f);
    u64 bc;
    int rr = 96, rg = 104, rb = 122;                              /* cor da carta: a da raridade (ou cinza se vazia) */
    for (i = 0; i < csN(); i++) if (csReady[i] && slot == csSlot(i)) own = i;
    col = isCur ? ch : own;
    if (isCur) { y -= 3.0f; }                                     /* a carta escolhida sobe um pouco */
    csOrdInit();
    if (slot < NCHARS) rarRGB(CHAR_RAR[csOrd[slot]], &rr, &rg, &rb);
    if (col >= 0) {                                               /* brilho em volta da carta */
        int a = isCur ? 0x28 + (int)(0x28 * pu) : 0x30;
        outlineRect(x - 4.0f, y - 4.0f, x + w + 4.0f, y + h + 4.0f, CA(CSC[col][0], CSC[col][1], CSC[col][2], a / 2));
        outlineRect(x - 3.0f, y - 3.0f, x + w + 3.0f, y + h + 3.0f, CA(CSC[col][0], CSC[col][1], CSC[col][2], a));
        outlineRect(x - 2.0f, y - 2.0f, x + w + 2.0f, y + h + 2.0f, CA(CSC[col][0], CSC[col][1], CSC[col][2], a + 0x10));
    }
    bc = col >= 0 ? COL(CSC[col][0], CSC[col][1], CSC[col][2]) : COL(rr / 2 + 30, rg / 2 + 30, rb / 2 + 30);
    rect(x + 2, y + 4, x + w + 2, y + h + 4, CA(0, 0, 0, 0x34));                              /* sombra */
    cham(x - 1.5f, y - 1.5f, x + w + 1.5f, y + h + 1.5f, 5.0f, bc);                          /* borda */
    cham(x, y, x + w, y + h, 4.0f, COL(rr / 7 + 6, rg / 7 + 6, rb / 7 + 12));                /* fundo escuro com tom da raridade */
    rect(x + 3, y + h * 0.55f, x + w - 3, y + h - 3, CA(rr, rg, rb, 0x1c));                  /* degrade de baixo na cor da raridade */
    rect(x + 4, y + 1, x + w - 4, y + 3, CA(255, 255, 255, 0x22));                           /* brilho no topo */
    if (slot < NCHARS) {
        gradV(x + 2.0f, y + 2.0f, x + w - 2.0f, y + h * 0.62f, CA(rr / 2 + 10, rg / 2 + 10, rb / 2 + 16, 0x3c), CA(rr / 2, rg / 2, rb / 2, 0x00));   /* luz de estudio vinda de cima */
        discN(x + w * 0.5f, y + 20.0f, 24.0f, CA(rr, rg, rb, 0x14), 16);                     /* aura em 2 camadas atras do rosto */
        discN(x + w * 0.5f, y + 20.0f, 16.0f, CA(rr, rg, rb, 0x22), 16);
        bustYMax = 29.0f; charOln = (CS_OUTLINE_ALL || isCur || col >= 0);                  /* carta: mostra mais do corpo (ombros e bracos); contorno escuro so na carta em foco/escolhida */
        drawChar(csOrd[slot], x + w * 0.5f, y + 20.5f, 0.44f, isCur ? 1 : 0, menuT, 0);
        bustYMax = 25.0f; charOln = 0;
        rect(x + 3.0f, y + h - 13.0f, x + w - 3.0f, y + h - 3.0f, CA(4, 6, 18, 0xa0));               /* faixa do nome */
        rect(x + 3.0f, y + h - 13.0f, x + w - 3.0f, y + h - 12.0f, rarCol(CHAR_RAR[csOrd[slot]]));   /* linha da raridade */
        textCF(x + w * 0.5f, y + h - 11.0f, 0.2f, isCur ? COL(255, 245, 190) : COL(200, 208, 222), CHAR_NAME[csOrd[slot]], w - 8.0f);
        star4(x + w - 9.0f, y + 8.0f, 2.0f + CHAR_RAR[csOrd[slot]] * 0.5f, CA(rr, rg, rb, 0x90 + (int)(0x50 * pu)));   /* brilho: mais raro, maior */
    } else if (slot == CS_RND) {
        text(x + w * 0.5f - tw(0.9f, "?") * 0.5f, y + 6.0f, 0.9f, COL(255,230,120), "?");
        text(x + w * 0.5f - tw(0.22f, "ALEATORIO") * 0.5f, y + h - 12.0f, 0.22f, COL(215,220,232), "ALEATORIO");
    } else {
        text(x + w * 0.5f - tw(0.9f, "?") * 0.5f, y + 6.0f, 0.9f, COL(60,56,86), "?");
    }
    if (isCur && slot < NCHARS && csTaken(ch, slot)) {
        rect(x + 1.0f, y + 1.0f, x + w - 1.0f, y + h - 1.0f, CA(0, 0, 0, 0x50));
        text(x + w * 0.5f - tw(0.24f, "EM USO") * 0.5f, y + 18.0f, 0.24f, COL(255,120,110), "EM USO");
    }
    if (col >= 0) {                                               /* etiqueta: de quem e a carta */
        const char *tg = (col == 1 && oppSel == 0) ? "BOT" : (col == 1 ? "P2" : "P1");
        float tgw = tw(0.24f, tg) + 8.0f;
        cham(x + 1, y + 1, x + 1 + tgw, y + 13, 3.0f, COL(CSC[col][0], CSC[col][1], CSC[col][2]));
        text(x + 5.0f, y + 3.0f, 0.24f, COL(10, 12, 24), tg);
    }
}

static void csPed(int pl, float px)                               /* pedestal: o personagem escolhido, nome e situacao */
{
    int ci = charRand[pl] ? (menuT / 90) % NCHARS : charSel[pl];
    int hot = (csStage < csN() && csChooser() == pl), rdy = csReady[pl];
    float bob = hot ? -1.0f * (0.5f + 0.5f * sinf(menuT * 0.06f)) : 0.0f;      /* sobe e desce de leve (antes pulava) */
    int on = hot || rdy;
    u64 ac = on ? COL(CSC[pl][0], CSC[pl][1], CSC[pl][2]) : COL(70,80,104);
    const char *nm = charRand[pl] ? "ALEATORIO" : CHAR_NAME[ci], *st;
    const char *who = (oppSel == 0 && !(tourney && tDuo) && (pl & 1)) ? (duoSel ? (pl == 1 ? "BOT 1" : "BOT 2") : "BOT") : (pl == 2 ? "JOGADOR 3" : (pl == 3 ? "JOGADOR 4" : pnames[pl]));
    u64 sc;
    int k;
    if (on) {                                                    /* holofote: cone de luz + aura no chao */
        float pu = 0.5f + 0.5f * sinf(menuT * 0.1f);
        quad(px - 12.0f, 268.0f, px + 12.0f, 268.0f, px + 62.0f, 392.0f, px - 62.0f, 392.0f, CA(CSC[pl][0], CSC[pl][1], CSC[pl][2], 0x0c + (int)(6 * pu)));
        for (k = 0; k < 3; k++) discN(px, 386.0f, 70.0f - k * 18.0f, CA(CSC[pl][0], CSC[pl][1], CSC[pl][2], 0x0a), 20);
    }
    ell(px, 396.0f, 50.0f, 9.0f, CA(0, 0, 0, 0x50));             /* sombra no chao */
    ell(px, 393.0f, 46.0f, 8.0f, COL(26,30,48));                 /* plataforma */
    ell(px, 391.0f, 42.0f, 6.0f, ac);
    ell(px, 390.0f, 36.0f, 4.0f, COL(18,22,38));
    if (on) for (k = 0; k < 3; k++) {                            /* faiscas em volta do personagem */
        float tws = 0.5f + 0.5f * sinf(menuT * 0.11f + k * 2.3f);
        star4(px + (k - 1) * 40.0f + sinf(menuT * 0.03f + k) * 6.0f, 300.0f - k * 14.0f - tws * 6.0f, 1.5f + 2.5f * tws, CA(CSC[pl][0], CSC[pl][1], CSC[pl][2], 0x60 + (int)(0x60 * tws)));
    }
    charOln = 1; drawChar(ci, px, 306.0f + bob, 0.74f, on ? 1 : 0, menuT, 1); charOln = 0;
    {                                                            /* placa do jogador */
        float pw = tw(0.3f, who) + 22.0f;
        hbox(px - pw * 0.5f, 264.0f, px + pw * 0.5f, 280.0f, on ? CA(CSC[pl][0], CSC[pl][1], CSC[pl][2], 0xa0) : CA(70, 78, 96, 0x60), CA(8, 12, 22, 0x78));
        text(px - tw(0.3f, who) * 0.5f, 267.0f, 0.3f, ac, who);
    }
    text(px - tw(0.34f, nm) * 0.5f + 1.5f, 400.0f, 0.34f, CA(0, 0, 0, 0x70), nm);
    text(px - tw(0.34f, nm) * 0.5f, 399.0f, 0.34f, on ? COL(255,240,150) : COL(175,185,195), nm);
    if (rdy)      { st = "PRONTO!";            sc = COL(120,255,150); }
    else if (hot) { st = "ESCOLHENDO...";      sc = ((menuT / 20) & 1) ? COL(255,230,90) : COL(190,160,50); }
    else          { st = (pl & 1) && oppSel == 0 ? "BOT" : "AGUARDANDO"; sc = COL(120,130,148); }
    hbox(px - 48.0f, 409.0f, px + 48.0f, 421.0f, rdy ? COL(90,200,120) : (hot ? COL(255,215,60) : COL(70,78,96)), CA(8, 14, 28, 0x80));
    text(px - tw(0.24f, st) * 0.5f, 412.0f, 0.24f, sc, st);
}

static void edDraw(void)
{
    static const char *const LB[P_N] = { "PELE", "CABELO", "COR DO CABELO", "CHAPEU", "COR DO CHAPEU", "ROUPA", "COR DA ROUPA", "PARTE DE BAIXO", "COR DE BAIXO", "SAPATO", "ACESSORIO" };
    static const char *const COR[NCOR] = { "PRETO", "VERMELHO", "AZUL", "VERDE", "AMARELO", "MARINHO", "BRANCO", "ROXO", "LARANJA", "ROSA" };
    static const char *const CAB[5] = { "CARECA", "CURTO", "COMPRIDO", "MOICANO", "BLACK POWER" };
    static const char *const CHA[8] = { "NENHUM", "BONE", "CARTOLA", "COWBOY", "COROA", "GORRO", "CAPACETE", "AUREOLA" };
    static const char *const ROU[4] = { "CAMISETA", "LISTRADA", "TERNO", "DOURADA" };
    static const char *const BAI[2] = { "CALCA", "CALCAO" };
    static const char *const SAP[3] = { "SOCIAL", "TENIS", "BOTA" };
    static const char *const ACE[6] = { "NENHUM", "OCULOS ESCUROS", "BIGODE", "CORRENTE", "BRINCOS", "CAPA" };
    char buf[48];
    int i;
    panel(40, 68, 600, 392);
    for (i = 0; i < P_N; i++) {
        float y = 80.0f + i * 25.0f;
        const char *v = COR[0];
        u64 c = i == csEdLin ? COL(255,215,60) : COL(190,200,215);
        switch (i) {
        case P_PELE: sprintf(buf, "< TOM %d >", meu[i] + 1); break;
        case P_CABELO: v = CAB[meu[i]]; break;
        case P_CHAPEU: v = CHA[meu[i]]; break;
        case P_ROUPA:  v = ROU[meu[i]]; break;
        case P_CALCA:  v = BAI[meu[i]]; break;
        case P_SAPATO: v = SAP[meu[i]]; break;
        case P_ACESS:  v = ACE[meu[i]]; break;
        default:       v = COR[meu[i]]; break;
        }
        if (i != P_PELE) sprintf(buf, "< %s >", v);
        if (i == csEdLin) rect(48, y - 4, 400, y + 17, CA(255, 255, 255, 0x18));
        text(56, y, 0.32f, c, LB[i]);
        textFit(230, y, 0.32f, c, buf, 165.0f);
    }
    charOln = 1; drawChar(CH_MEU, 500.0f, 175.0f, 1.25f, 0, menuT, 1); charOln = 0;
    textFit(56, 366, 0.30f, COL(150,225,170), "DIRECIONAL: MUDAR   QUADRADO: SORTEAR   X / O: PRONTO", 520.0f);
}

static void rareInput(u32 pr)
{
    if (pr & PAD_UP)   rareSel = (rareSel + NRARE - 1) % NRARE;
    if (pr & PAD_DOWN) rareSel = (rareSel + 1) % NRARE;
    if (pr & PAD_CROSS) {
        int slot = RARE[rareSel].slot, val = RARE[rareSel].val;
        if ((rareOwn >> rareSel) & 1) { meu[slot] = meu[slot] == val ? 0 : val; shopSave(); }
        else if (shCoins >= RARE[rareSel].price) { shCoins -= RARE[rareSel].price; rareOwn |= 1 << rareSel; meu[slot] = val; shopSave(); }
    }
    if (pr & (PAD_CIRCLE | PAD_START)) pScr = 0;
}
static void rareDraw(void)
{
    char buf[64];
    int i, slot = RARE[rareSel].slot, old = meu[slot];
    uiTitle("ITENS DO PERSONAGEM");
    panel(40, 68, 600, 392);
    sprintf(buf, "MOEDAS: %d", shCoins);
    text(60, 84, 0.4f, COL(255,215,60), buf);
    for (i = 0; i < NRARE; i++) {
        u64 c = i == rareSel ? COL(255,215,60) : COL(190,200,215);
        if (!((rareOwn >> i) & 1)) sprintf(buf, "%d MOEDAS", RARE[i].price);
        else strcpy(buf, meu[RARE[i].slot] == RARE[i].val ? "EM USO" : "COMPRADO");
        if (i == rareSel) rect(52, 122.0f + i * 40.0f, 400, 148.0f + i * 40.0f, CA(255, 255, 255, 0x18));
        text(60, 128.0f + i * 40.0f, 0.34f, c, RARE[i].name);
        textFit(260, 128.0f + i * 40.0f, 0.3f, c, buf, 135.0f);
    }
    meu[slot] = RARE[rareSel].val;                              /* previa */
    charOln = 1; drawChar(CH_MEU, 500.0f, 175.0f, 1.25f, 0, menuT, 1); charOln = 0;
    meu[slot] = old;
    textFit(56, 366, 0.30f, COL(150,225,170), "X: COMPRAR / USAR / TIRAR   O: VOLTAR", 520.0f);
}
static void statsDraw(void)
{
    static const char *const SN[ST_N] = { "PARTIDAS", "VITORIAS", "DERROTAS", "MAIOR SEQUENCIA DE BOLAS", "TORNEIOS GANHOS" };
    static const struct { int st, meta; const char *name; } CQ[8] = {
        { ST_VIT, 1, "PRIMEIRA VITORIA" }, { ST_VIT, 10, "10 VITORIAS" }, { ST_VIT, 50, "50 VITORIAS" }, { ST_JOGOS, 25, "25 PARTIDAS" },
        { ST_SEQ, 3, "3 BOLAS SEGUIDAS" }, { ST_SEQ, 7, "7 BOLAS SEGUIDAS" }, { ST_TORN, 1, "CAMPEAO" }, { ST_TORN, 5, "5 TORNEIOS" } };
    char buf[64];
    int i;
    uiTitle("ESTATISTICAS");
    panel(40, 68, 600, 392);
    for (i = 0; i < ST_N; i++) {
        text(60, 80.0f + i * 22.0f, 0.32f, COL(190,200,215), SN[i]);
        sprintf(buf, "%d", stats[i]);
        text(500, 80.0f + i * 22.0f, 0.32f, COL(255,255,255), buf);
    }
    text(60, 198, 0.36f, COL(255,215,60), "CONQUISTAS");
    for (i = 0; i < 8; i++) {
        int ok = stats[CQ[i].st] >= CQ[i].meta;
        sprintf(buf, "%s %s", ok ? "[X]" : "[ ]", CQ[i].name);
        textFit(60.0f + (i % 2) * 270.0f, 228.0f + (i / 2) * 30.0f, 0.3f, ok ? COL(150,225,170) : COL(120,130,148), buf, 250.0f);
    }
    textFit(56, 366, 0.30f, COL(150,225,170), "O: VOLTAR", 520.0f);
}

static void drawCharSelect(void)
{
    const float tw0 = 62.0f, th0 = 50.0f, gx = 12.0f, gy = 8.0f;
    float x0 = 320.0f - (CS_COLS * tw0 + (CS_COLS - 1) * gx) * 0.5f, y0 = 68.0f;
    char buf[96];
    int i, ch = csChooser();
    csEnsure();
    if (csEd) { edDraw(); return; }
    for (i = 0; i < CS_COLS * CS_ROWS; i++)
        csTile(i, x0 + (i % CS_COLS) * (tw0 + gx), y0 + (i / CS_COLS) * (th0 + gy));
    /* faixa de informacao (estilo letreiro) */
    gradV(0, 243, 640, 263, CA(110, 52, 190, 0x70), CA(40, 18, 84, 0x70));
    rect(0, 243, 640, 245, CA(255, 205, 60, 0x80));
    rect(0, 261, 640, 263, CA(255, 205, 60, 0x80));
    for (i = 0; i < 6; i++) rect(14.0f + i * 7.0f, 249, 18.0f + i * 7.0f, 257, CA(255, 205, 60, 0x28 + i * 0x10));   /* setas do letreiro */
    for (i = 0; i < 6; i++) rect(626.0f - i * 7.0f, 249, 622.0f - i * 7.0f, 257, CA(255, 205, 60, 0x28 + i * 0x10));
    if (csStage >= csN()) {
        if ((menuT / 25) & 1) textC(248, 0.34f, COL(120,255,150), "PRONTO! X OU START: PROXIMA ETAPA   O: VOLTAR");
        else                  textC(248, 0.34f, COL(255,240,150), "TODOS OS JOGADORES ESTAO PRONTOS");
    } else {
        int sl = csPos, id;
        csOrdInit();
        id = sl < NCHARS ? csOrd[sl] : 0;
        if (sl == CS_RND)        sprintf(buf, "J%d: ALEATORIO - SORTEIA UM PERSONAGEM NA HORA DE JOGAR", ch + 1);
        else if (sl > CS_RND)    sprintf(buf, "EM BREVE");
        else if (csTaken(ch, sl)) sprintf(buf, "%s ESTA EM USO PELO JOGADOR %d", CHAR_NAME[id], csOwner(ch, sl) + 1);
        else if (id == CH_MEU) sprintf(buf, "MEU PERSONAGEM - APERTE QUADRADO PARA PERSONALIZAR");
        else sprintf(buf, "%s - %s - TACO: %s - MESA: %s", CHAR_NAME[id], RAR_NAME[CHAR_RAR[id]],
                     CHAR_CUE[id] >= 0 ? CUES[CHAR_CUE[id]].name : "PADRAO", CHAR_TAB[id] >= 0 ? TABLES[CHAR_TAB[id]].name : "LIVRE");
        textFit(320.0f - 300.0f, 248.0f, 0.32f, (sl < CS_RND && !csTaken(ch, sl)) ? rarCol(CHAR_RAR[id]) : COL(255,150,130), buf, 600.0f);
    }
    if (SOLO) csPed(0, 320.0f);
    else {
        if (duoSel) { csPed(0, 75.0f); csPed(2, 225.0f); csPed(1, 415.0f); csPed(3, 565.0f); }   /* time 1 x time 2 */
        else { csPed(0, 170.0f); csPed(1, 470.0f); }
        textC(318.0f, 0.9f, COL(255, 215 + (int)(30 * sinf(menuT * 0.07f)), 70), "VS");        /* VS entre os pedestais */
    }
}

