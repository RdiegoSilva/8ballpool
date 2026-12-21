/* ---------- seletor de MODO em cartoes lado a lado (etapa 1 do configurar partida): um cartao por modo, com icone e nome ---------- */
#define MCARD_H 78.0f                                           /* altura da linha do MODO: titulo (MODO + nome) + cartoes de 46 */
static void mcBall(float x, float y, float r, const u8 *c, int kind)   /* kind: 0 lisa, 1 listrada, 2 bola 8 */
{
    static const u8 BLK[3] = { 22, 22, 26 }, WHT[3] = { 240, 240, 240 };
    discN(x + 1.0f, y + 1.2f, r, CA(0, 0, 0, 0x34), 12);
    if (kind == 2) {
        discN(x, y, r, shade(BLK, 0.8f, 0), 14);
        discN(x, y, r * 0.42f, shade(WHT, 1.0f, 0), 8);
    } else if (kind == 1) {
        discN(x, y, r, shade(WHT, 0.75f, 0), 14);
        discN(x, y, r * 0.92f, shade(WHT, 1.0f, 0), 14);
        rect(x - r * 0.78f, y - r * 0.4f, x + r * 0.78f, y + r * 0.4f, shade(c, 1.0f, 0));
    } else {
        discN(x, y, r, shade(c, 0.55f, 0), 14);
        discN(x, y, r * 0.9f, shade(c, 1.0f, 0), 14);
    }
    discN(x - r * 0.32f, y - r * 0.36f, r * 0.22f, COL(255, 255, 255), 6);
}

static void mcIcon(int m, float cx, float cy)
{
    static const u8 RED[3] = { 220, 48, 48 }, YEL[3] = { 245, 205, 50 }, BLU[3] = { 50, 100, 220 }, ORA[3] = { 240, 130, 40 };
    int i, j;
    switch (m) {
    case GM_8BALL:  mcBall(cx, cy, 10.0f, RED, 2); break;
    case GM_BR:     mcBall(cx - 7.5f, cy, 7.0f, RED, 0); mcBall(cx + 7.5f, cy, 7.0f, YEL, 0); break;
    case GM_MINI:   mcBall(cx - 5.5f, cy + 5.0f, 5.2f, BLU, 0); mcBall(cx + 5.5f, cy + 5.0f, 5.2f, ORA, 1); mcBall(cx, cy - 4.5f, 5.2f, RED, 2); break;
    case GM_SUDDEN:                                                    /* raio */
        quad(cx + 1, cy - 11, cx + 8, cy - 11, cx + 1, cy + 1, cx - 6, cy + 1, COL(255, 226, 60));
        tri(cx - 6, cy + 1, cx + 6, cy + 1, cx - 3, cy + 12, COL(255, 226, 60));
        quad(cx + 1, cy - 11, cx + 3, cy - 11, cx - 4, cy + 1, cx - 6, cy + 1, COL(255, 250, 170));
        break;
    case GM_RACE:                                                      /* bandeira quadriculada */
        rect(cx - 10, cy - 11, cx - 8, cy + 11, COL(200, 200, 210));
        for (i = 0; i < 4; i++) for (j = 0; j < 3; j++)
            rect(cx - 8 + i * 4.5f, cy - 11 + j * 4.5f, cx - 8 + (i + 1) * 4.5f, cy - 11 + (j + 1) * 4.5f, ((i + j) & 1) ? COL(24, 24, 30) : COL(245, 245, 245));
        break;
    case GM_PARIMPAR: mcBall(cx - 7.0f, cy, 6.0f, YEL, 0); mcBall(cx + 7.0f, cy, 6.0f, BLU, 1); break;   /* par x impar */
    default:        mcBall(cx - 7.0f, cy, 6.0f, BLU, 0); mcBall(cx + 7.0f, cy, 6.0f, ORA, 1); break;   /* duelo */
    }
}

static void drawModeCards(float y, int foc)
{
    static const char *const L1[NGM] = { "BOLA 8", "SINUCA", "BOLA 8", "MORTE", "CORRIDA", "BOLA 8", "PAR OU" };
    static const char *const L2[NGM] = { "CLASSICA", "BRASILEIRA", "MINI", "SUBITA", "DE 3", "DUELO", "IMPAR" };
    const float x0 = 68.0f, cw = 68.0f, gap = (504.0f - NGM * 68.0f) / (NGM - 1);
    int m;
    char nb[40];
    if (foc) selBar(68, 572, y, 24);                                       /* titulo da linha, igual as outras: MODO ........ < NOME > */
    text(98, y, 0.5f, foc ? COL(255,240,150) : COL(175,185,195), "MODO");
    sprintf(nb, "< %s >", GMN[gmode]);
    text(556 - tw(0.5f, nb), y, 0.5f, COL(255,255,255), nb);
    for (m = 0; m < NGM; m++) {
        int on = (m == gmode), hot = on && foc;
        float x = x0 + m * (cw + gap), t = y + 28.0f - (hot ? 2.0f * fabsf(sinf(menuT * 0.1f)) : 0.0f), b = y + 74.0f;
        u64 bc = hot ? COL(255, 215, 60) : (on ? COL(90, 200, 120) : COL(60, 70, 88));
        u64 fc = hot ? COL(128, 84, 12) : (on ? COL(22, 76, 48) : COL(30, 26, 60));
        u64 tc = hot ? COL(255, 240, 150) : (on ? COL(170, 235, 190) : COL(140, 150, 170));
        slant(x - 1.5f, t - 1.5f, x + cw + 1.5f, b + 1.5f, 6.0f, bc);
        slantG(x, t, x + cw, b, 6.0f, fc, COL(10, 12, 28));
        slantSeg(x, x + cw, t, b - t, 6.0f, 0.0f, 0.2f, CA(255, 255, 255, hot ? 0x22 : 0x12));
        mcIcon(m, x + cw * 0.5f + 3.0f, t + 12.0f);
        text(x + cw * 0.5f + 3.0f - tw(0.25f, L1[m]) * 0.5f, t + 24.0f, 0.25f, tc, L1[m]);
        text(x + cw * 0.5f + 3.0f - tw(0.25f, L2[m]) * 0.5f, t + 34.0f, 0.25f, tc, L2[m]);
    }
}

static void textCF(float cx, float y, float sc, u64 c, const char *t, float maxw);
static void drawSetupScreen(void)
{
    static const char *LBL[NSR] = { "ADVERSARIO", "DIFICULDADE", "TEMPO POR JOGADA", "MODO", "MESA",
                                    "COR DAS BOLAS", "COR JOGADOR 1", "COR JOGADOR 2", "PERSONAGEM", "PERSONAGEM", "BOLA BRANCA", "LINHA GUIA", "INICIAR PARTIDA", "PROXIMA ETAPA", "HABILIDADES", "MESA DO PERSONAGEM", "VER REPLAY ANTERIOR", "SO TACO PADRAO", "AMIGO NO TORNEIO", "FASE INICIAL" };
    static const char *STEPN[NSTEPS] = { "PARTIDA", "PERSONAGENS", "MESA E BOLAS", "BRANCA E GUIA" };
    static const u8 LC[NLEVELS][3] = { {90,230,110}, {245,215,70}, {240,80,70}, {200,110,255}, {80,220,255}, {255,150,30} };
    int v[NSR], n = setRows(v), i;
    const float rh = (setStep == 0) ? (tourney ? (repHave ? 28.0f : 31.0f) : 34.0f) : 36.0f;             /* linhas com folga: o que sobra de tela fica livre (nada mais embaixo do painel na etapa 1) */
    float ry[NSR + 1], y2, acc = 0.0f;
    const char *hint;
    char buf[40];

    for (i = 0; i < n; i++) {
        if (v[i] == SR_NEXT || v[i] == SR_GO) acc += 6.0f;                 /* respiro antes do botao verde */
        ry[i] = 86.0f + acc; acc += (v[i] == SR_MODE) ? MCARD_H : rh;
    }   /* a linha do MODO e mais alta (cartoes) */
    y2 = 86.0f + acc - 4.0f;

    uiTitle(tourney ? "CONFIGURAR TORNEIO" : (training ? "MODO TREINO" : "CONFIGURAR PARTIDA"));
    for (i = 0; i < NSTEPS; i++) {                        /* barra de etapas */
        float x1 = 52.0f + i * 136.0f, x2 = x1 + 128.0f;
        int cur = (i == setStep), done = (i < setStep);
        char lb[24], nb[4];
        u64 dc = cur ? COL(255,215,60) : (done ? COL(90,200,120) : COL(60,70,88));
        slant(x1 - 1.5f, 38.5f, x2 + 1.5f, 59.5f, 8.0f, dc);                                /* pilula da etapa (inclinada) */
        slantG(x1, 40, x2, 58, 8.0f, cur ? COL(170,70,20) : (done ? COL(26,96,56) : COL(34,38,66)), cur ? COL(110,30,24) : (done ? COL(14,52,34) : COL(14,16,34)));
        slantSeg(x1, x2, 40, 18, 8.0f, 0.0f, 0.4f, CA(255, 255, 255, 0x14));
        if (i > 0) rect(x1 - 8, 49, x1 - 1.5f, 50, done || cur ? COL(90,200,120) : COL(60,70,88));
        discN(x1 + 11, 49, 7.5f, dc, 12);
        sprintf(nb, "%d", i + 1);
        text(x1 + 11 - tw(0.26f, nb) * 0.5f, 45, 0.26f, COL(10,14,24), nb);
        strcpy(lb, STEPN[i]);
        text(x1 + 24, 44, 0.28f, cur ? COL(255,240,150) : (done ? COL(150,225,170) : COL(120,130,148)), lb);
    }
    if (setStep == 1) {                                   /* etapa 1: seletor de personagem em grade (estilo jogo de luta) */
        static const int fk1[4] = { 7, 0, 1, 8 };
        static const char *const fl1[4] = { "MOVER", "CONFIRMAR", "VOLTAR", "ETAPA" };
        drawCharSelect();
        if (!csEd) uiFoot(4, fk1, fl1);
        return;
    }
    panel(60, 72, 580, y2);

    for (i = 0; i < n; i++) {
        int row = v[i], sel = (i == setSel);
        float y = ry[i], vx;
        u64 tc = sel ? COL(255,240,150) : COL(175,185,195), vc = COL(255,255,255);

        if (row == SR_MODE) { drawModeCards(y, sel); continue; }          /* seletor de modo: cartoes lado a lado */
        if (row != SR_NEXT && row != SR_GO && row != SR_RPL)
            rect(76, y + rh - 8.5f, 564, y + rh - 7.5f, CA(255, 255, 255, 0x12));   /* divisoria fina entre as linhas */

        if (row == SR_NEXT || row == SR_GO) {                     /* botao verde grande (como o JOGAR do 8 Ball Pool) */
            cham(70.0f, y - 6, 570.0f, y + 25, 6.0f, sel ? COL(255,236,120) : COL(18,70,24));
            cham(72.0f, y - 4, 568.0f, y + 23, 5.0f, COL(36,140,40));
            rect(76, y - 4, 564, y + 9, sel ? COL(98,214,64) : COL(72,184,56));
            rect(76, y - 4, 564, y - 1, CA(255, 255, 255, 0x30));
        } else if (sel) selBar(68, 572, y, 24);
        if (row == SR_NEXT) {
            char nx[32];
            text(100, y + 2, 0.5f, CA(0, 40, 0, 0x70), LBL[row]);
            text(98, y, 0.5f, COL(255,255,255), LBL[row]);
            sprintf(nx, "%d: %s", setStep + 2, STEPN[setStep + 1]);
            text(556 - tw(0.34f, nx), y + 3, 0.34f, COL(225,250,225), nx);
            continue;
        }
        if (row == SR_RPL) {
            text(98, y, 0.5f, sel ? COL(255,225,110) : COL(230,190,70), LBL[row]);
            text(556 - tw(0.34f, "X: ASSISTIR"), y + 3, 0.34f, COL(150,160,175), "X: ASSISTIR");
            continue;
        }
        if (row == SR_GO) {
            text(100, y + 2, 0.5f, CA(0, 40, 0, 0x70), LBL[row]);
            text(98, y, 0.5f, COL(255,255,255), LBL[row]);
            if (oppSel == 1)
                text(556 - tw(0.34f, "PROXIMO: NOME"), y + 3, 0.34f, COL(225,250,225), "PROXIMO: NOME");
            continue;
        }
        if (row == SR_CH0)      text(98, y, 0.5f, tc, oppSel ? "PERSONAGEM JOGADOR 1" : "SEU PERSONAGEM");
        else if (row == SR_CH1) text(98, y, 0.5f, tc, (oppSel || (tourney && tDuo)) ? "PERSONAGEM JOGADOR 2" : "PERSONAGEM DO BOT");
        else if (row == SR_WB && oppSel) text(98, y, 0.5f, tc, "BOLA BRANCA (OS DOIS)");
        else if (row == SR_GD && oppSel) text(98, y, 0.5f, tc, "LINHA GUIA (OS DOIS)");
        else                    text(98, y, 0.5f, tc, LBL[row]);
        switch (row) {
        case SR_OPP:   strcpy(buf, duoSel ? (oppSel ? "< 2X2 AMIGOS >" : "< 2X2 VS BOT >") : (oppSel ? "< JOGADOR 2 >" : "< BOT >")); break;
        case SR_TFR:   strcpy(buf, tDuo ? "< SIM >" : "< NAO >"); vc = tDuo ? COL(110,255,140) : COL(255,255,255); break;
        case SR_TSZ:   strcpy(buf, tBig ? "< OITAVAS (16) >" : "< QUARTAS (8) >"); vc = tBig ? COL(255,230,110) : COL(255,255,255); break;
        case SR_LVL:   sprintf(buf, "< %s >", LVL_NAME[botLevel]);
                       vc = COL(LC[botLevel][0], LC[botLevel][1], LC[botLevel][2]); break;
        case SR_TIME:  if (timeSel) sprintf(buf, "< %d SEGUNDOS >", TIME_SEC[timeSel]);
                       else strcpy(buf, tourney ? "< PADRAO: 15 SEGUNDOS >" : "< SEM TEMPO >");
                       vc = turnSecs() ? COL(255,230,110) : COL(255,255,255); break;
        case SR_MODE:  sprintf(buf, "< %s >", GMN[gmode]); break;
        case SR_TABLE: sprintf(buf, "< %s >", (tableRandom && !tableAuto) ? "ALEATORIA" : TABLES[effTable()].name); break;
        case SR_ABIL:  { int off = tourney ? !tAbil : abilSel; strcpy(buf, off ? "< DESLIGADAS >" : "< LIGADAS >"); vc = off ? COL(255,130,120) : COL(110,255,140); } break;
        case SR_CLS:   { int on = tourney ? tClassic : clsSel; strcpy(buf, on ? "< SIM >" : "< NAO >"); vc = on ? COL(110,255,140) : COL(255,255,255); } break;
        case SR_TAUTO: if (tableAuto && CHAR_TAB[charSel[0]] >= 0) sprintf(buf, "< SIM: %s >", TABLES[CHAR_TAB[charSel[0]]].name);
                       else strcpy(buf, tableAuto ? "< SIM (SEM MESA) >" : "< NAO >");
                       vc = tableAuto ? COL(110,255,140) : COL(255,255,255); break;
        case SR_BALLS: sprintf(buf, "< %s >", THEME_NAME[ballTheme]); break;
        case SR_C0:    sprintf(buf, "< %s >", BRC_NAME[colSel[0]]); break;
        case SR_CH0:   sprintf(buf, "< %s >", charRand[0] ? "ALEATORIO" : CHAR_NAME[charSel[0]]); break;
        case SR_CH1:   sprintf(buf, "< %s >", charRand[1] ? "ALEATORIO" : CHAR_NAME[charSel[1]]); break;
        case SR_WB:    sprintf(buf, "< %s >", WB_NAME[wbSel[0]]); break;
        case SR_GD:    sprintf(buf, "< %s >", GD_NAME[gdSel[0]]); break;
        default:       sprintf(buf, "< %s >", BRC_NAME[colSel[1]]); break;
        }
        vx = 556 - tw(0.5f, buf);
        {   /* seletor: pilula escura com setas triangulares (douradas e pulsando na linha escolhida), valor em destaque e posicao na lista */
            char inner[40];
            int ln = (int)strlen(buf), idx = -1, cnt = 0;
            u64 ac = sel ? COL(255, 215, 60) : COL(105, 114, 138);
            float nd = sel ? 2.0f * sinf(menuT * 0.2f) : 0.0f;
            memcpy(inner, buf + 2, ln - 4); inner[ln - 4] = 0;
            switch (row) {
            case SR_LVL:   idx = botLevel; cnt = NLEVELS; break;
            case SR_TIME:  idx = timeSel; cnt = NTIMES; break;
            case SR_TABLE: idx = (tableRandom && !tableAuto) ? -1 : effTable(); cnt = NTABLES; break;
            case SR_BALLS: idx = ballTheme; cnt = NTHEMES; break;
            case SR_C0:    idx = colSel[0]; cnt = NBRC; break;
            case SR_C1:    idx = colSel[1]; cnt = NBRC; break;
            case SR_WB:    idx = wbSel[0]; cnt = NWB; break;
            case SR_GD:    idx = gdSel[0]; cnt = NGD; break;
            default: break;
            }
            slantG(vx - 8.0f, y - 4.0f, 560.0f, y + 16.0f, 5.0f, CA(8, 10, 24, 0x74), CA(20, 22, 44, 0x74));
            if (sel) slantSeg(vx - 8.0f, 560.0f, y - 4.0f, 20.0f, 5.0f, 0.0f, 0.12f, CA(255, 215, 60, 0x60));
            tri(vx + 9.0f - nd, y + 1.0f, vx + 9.0f - nd, y + 13.0f, vx + 2.0f - nd, y + 7.0f, ac);
            tri(556.0f - 10.0f + nd, y + 1.0f, 556.0f - 10.0f + nd, y + 13.0f, 556.0f - 3.0f + nd, y + 7.0f, ac);
            text(vx + tw(0.5f, "< "), y, 0.5f, vc, inner);
            if (cnt > 1) {                                  /* trilha: onde esta a opcao atual entre todas */
                float tx1 = vx - 4.0f, tx2 = 556.0f, sw = (tx2 - tx1) / cnt;
                rect(tx1, y + 17.0f, tx2, y + 19.0f, CA(255, 255, 255, 0x14));
                if (idx >= 0) rect(tx1 + sw * idx, y + 17.0f, tx1 + sw * (idx + 1), y + 19.0f, sel ? COL(255, 215, 60) : COL(120, 130, 156));
            }
        }
        if (row == SR_WB) drawSwatch(0, wbSel[0], vx - 18, y + 7);
        else if (row == SR_GD) drawSwatch(1, gdSel[0], vx - 24, y + 7);
        if (row == SR_TABLE) {                          /* mini mesa */
            const TableDef *T = &TABLES[effTable()];
            rect(vx - 46, y - 1, vx - 12, y + 16, shade(T->wood, 0.9f, 0));
            rect(vx - 43, y + 2, vx - 15, y + 13, shade(T->felt, 1.0f, 0));
            discN(vx - 43, y + 2, 2.0f, COL(8, 8, 12), 6); discN(vx - 29, y + 1, 1.6f, COL(8, 8, 12), 6); discN(vx - 15, y + 2, 2.0f, COL(8, 8, 12), 6);
            discN(vx - 43, y + 13, 2.0f, COL(8, 8, 12), 6); discN(vx - 29, y + 14, 1.6f, COL(8, 8, 12), 6); discN(vx - 15, y + 13, 2.0f, COL(8, 8, 12), 6);
        } else if (row == SR_C0 || row == SR_C1) {      /* bolinha da cor */
            const u8 *bc = BC0[BRC[colSel[row == SR_C0 ? 0 : 1]]];
            discN(vx - 18, y + 7, 8.0f, shade(bc, 0.55f, 0), 12);
            discN(vx - 18, y + 7, 7.2f, shade(bc, 1.0f, 0), 12);
            discN(vx - 20.5f, y + 4.5f, 1.8f, COL(255,255,255), 6);
        } else if (row == SR_BALLS) {                   /* as 8 cores do tema */
            int q;
            for (q = 0; q < 8; q++) {
                const u8 *bc = THEME[ballTheme][q];
                float bx = vx - 112.0f + q * 13.0f;
                discN(bx, y + 7, 6.0f, shade(bc, 0.55f, 0), 10);
                discN(bx, y + 7, 5.2f, shade(bc, 1.0f, 0), 10);
                discN(bx - 1.8f, y + 4.8f, 1.4f, COL(255,255,255), 6);
            }
        }
    }

    if (v[setSel] == SR_MODE)
        hint = gmode == GM_PARIMPAR ? "PARES X IMPARES. ERROU OU BRANCA NA CACAPA: O OUTRO TIRA UMA DAS SUAS (A BRANCA VOLTA DA SAIDA)"
             : gmode == GM_BR ? "4 BOLAS CADA. ERROU A SUA: O OUTRO TIRA UMA DAS SUAS. BRANCA NA CACAPA: PERDE"
             : (gmode == GM_MINI ? "BOLA 8 MINI: SO 3 LISAS, 3 LISTRADAS E A 8 - PARTIDA RAPIDA"
             : (gmode == GM_SUDDEN ? "MORTE SUBITA: QUEM ENCACAPAR A PRIMEIRA BOLA (SEM FALTA) GANHA. A 8 DERROTA"
             : (gmode == GM_RACE ? "CORRIDA DE 3: O PRIMEIRO A ENCACAPAR 3 BOLAS (SEM FALTA) GANHA. A 8 DERROTA"
             : (gmode == GM_DUEL ? "BOLA 8 DUELO: SO 2 LISAS, 2 LISTRADAS E A 8 - PARTIDA RELAMPAGO"
                                 : "BOLA 8: LISAS X LISTRADAS - A BOLA 8 FICA PARA O FINAL"))));
    else if (v[setSel] == SR_TIME)
        hint = "PASSOU O TEMPO DA JOGADA: PERDE A VEZ";
    else if (v[setSel] == SR_ABIL && tourney)
        hint = tAbil ? "LIGADAS: VOCE USA PODERES (O NA MIRA). OS RIVAIS JOGAM SEM PODERES" : "DESLIGADAS: NINGUEM USA PODERES (SO OS ATRIBUTOS DO TACO)";
    else if (v[setSel] == SR_ABIL && oppSel == 0)
        hint = "LIGADAS: VOCE USA PODERES (O NA MIRA). DESLIGADAS: SEM PODERES PARA VOCE E PARA O BOT (MESTRE INCLUSO)";
    else if (v[setSel] == SR_ABIL)
        hint = "LIGADAS: TACOS DE PERSONAGEM TEM PODERES (O NA MIRA). DESLIGADAS: SO OS ATRIBUTOS";
    else if (v[setSel] == SR_CLS)
        hint = (tourney ? tClassic : clsSel) ? "SIM: TODOS JOGAM SO COM O TACO PADRAO (CLASSICO) E O SELECT FICA BLOQUEADO" : "NAO: CADA UM ESCOLHE O SEU TACO (SELECT NA MIRA)";
    else if (v[setSel] == SR_TAUTO)
        hint = "USA A MESA DO PERSONAGEM DO JOGADOR 1 (VEJA NO CATALOGO DE TACOS)";
    else if (v[setSel] == SR_LVL && botLevel == 3)
        hint = "PROFISSIONAL: MIRA QUASE PERFEITA, RESPONDE NA HORA E NAO PERDOA ERRO";
    else if (v[setSel] == SR_LVL && botLevel == 5)
        hint = "LENDARIO: SEM ERRO DE MIRA, QUASE SEM PENSAR, COM PODERES";
    else if (v[setSel] == SR_LVL && botLevel >= 4)
        hint = "MESTRE: COMO O PROFISSIONAL, USA TACOS E PODERES, E A BOLA 8 EXIGE ESCOLHER A CACAPA";
    else if (v[setSel] == SR_LVL)
        hint = botLevel == 0 ? "FACIL: ERRA MAIS A MIRA E A FORCA, PENSA DEVAGAR"
             : (botLevel == 1 ? "MEDIO: COMPORTAMENTO PADRAO DO BOT" : "DIFICIL: MIRA QUASE PERFEITA E RESPOSTA RAPIDA");
    else if (v[setSel] == SR_TFR)
        hint = tDuo ? "SEU AMIGO ENTRA NA CHAVE (CONTROLE 2). O SORTEIO DECIDE QUANDO VOCES SE ENFRENTAM" : "SO VOCE CONTRA OS RIVAIS DO CONSOLE";
    else if (v[setSel] == SR_TSZ)
        hint = tBig ? "OITAVAS: 16 JOGADORES (OITAVAS, QUARTAS, SEMIFINAL E FINAL)" : "QUARTAS: 8 JOGADORES (QUARTAS, SEMIFINAL E FINAL)";
    else if (v[setSel] == SR_OPP)
        hint = oppSel ? "JOGADOR 2: DOIS JOGADORES NO MESMO CONSOLE" : "BOT: VOCE JOGA CONTRA O CONSOLE";
    else if (v[setSel] == SR_WB)
        hint = "A COR DA BOLA BRANCA VALE PARA A PARTIDA TODA";
    else if (v[setSel] == SR_GD)
        hint = "DURANTE O JOGO, START MUDA A COR DA LINHA GUIA";
    else if (v[setSel] == SR_BALLS)
        hint = "MUDA AS CORES DAS BOLAS LISAS E LISTRADAS (BOLA 8)";
    else if (v[setSel] == SR_RPL)
        hint = "X: REVER A ULTIMA BOLA DA PARTIDA ANTERIOR   (X OU START NO REPLAY: VOLTAR)";
    else if (v[setSel] == SR_NEXT)
        hint = "X OU START: PROXIMA ETAPA   O: VOLTAR";
    else if (v[setSel] == SR_GO)
        hint = tourney ? "X OU START: ESCOLHER O NOME E COMECAR O TORNEIO   O: ETAPA ANTERIOR" : "X OU START: INICIAR   O: ETAPA ANTERIOR";
    else
        hint = "";
    if (hint[0]) {                                        /* faixa de dica fixa, logo acima do rodape: nunca cobre o painel nem o desenho */
        rect(0, 394, 640, 422, CA(0, 0, 12, 0x58));
        rect(0, 394, 640, 395, CA(255, 205, 60, 0x44));
        textCF(320.0f, 402.0f, 0.3f, COL(205, 214, 228), hint, 600.0f);
    }

    if (setStep == 2) {                                   /* previa grande da mesa */
        if (tourney) textC(184, 0.4f, COL(255,215,70), "A MESA MUDA A CADA PARTIDA DO TORNEIO");
        drawTablePreview(320.0f, 326.0f, 230.0f, &TABLES[tourney ? (menuT / 150) % NTABLES : effTable()]);
    } else if (setStep == 3) {                            /* bola branca e linha guia em destaque */
        const u8 *c = WB_COL[wbSel[0]];
        float bx = 118.0f, by = 326.0f;
        int r, gg, bb;
        if (gdSel[0] == NGD - 1) hue3(menuT * 0.01f, &r, &gg, &bb);
        else { r = GD_COL[gdSel[0]][0]; gg = GD_COL[gdSel[0]][1]; bb = GD_COL[gdSel[0]][2]; }
        discN(bx + 5, by + 8, 30.0f, CA(0, 0, 0, 0x30), 18);
        discN(bx, by, 30.0f, shade(c, 0.55f, 0), 20);
        discN(bx - 1.0f, by - 1.0f, 27.5f, shade(c, 1.0f, 0), 20);
        discN(bx - 10.0f, by - 11.0f, 7.0f, CA(255, 255, 255, 0x58), 10);
        text(bx - tw(0.3f, "BOLA BRANCA") * 0.5f, by + 40, 0.3f, COL(175,185,195), "BOLA BRANCA");
        drawTablePreview(320.0f, 330.0f, 190.0f, &TABLES[tourney ? (menuT / 150) % NTABLES : effTable()]);
        beam(432.0f, by, 560.0f, by, 8.0f, CA(r, gg, bb, 0x18));
        beam(432.0f, by, 560.0f, by, 4.0f, CA(r, gg, bb, 0x34));
        beam(432.0f, by, 560.0f, by, 1.8f, COL(r, gg, bb));
        ringN(574.0f, by, 9.0f, 1.4f, 18, COL(r, gg, bb));
        text(500.0f - tw(0.3f, "LINHA GUIA") * 0.5f, by + 40, 0.3f, COL(175,185,195), "LINHA GUIA");
    } else {                                              /* etapa 1: so uma linha de resumo abaixo do painel (personagens ficam na etapa 2) */
        if (SOLO) textC(y2 + 22.0f, 0.4f, COL(255,215,70), training ? "TREINO LIVRE: SEM ADVERSARIO" : "MATA-MATA: PERDEU, ESTA FORA!");
        else if (tourney) textC(y2 + 22.0f, 0.4f, COL(255,215,70), "MATA-MATA COM AMIGO: PERDEU, ESTA FORA!");
        else {
            char vs[64];
            sprintf(vs, "%s  VS  %s", pnames[0], oppSel ? pnames[1] : "BOT");
            if (duoSel && !training && !tourney) strcpy(vs, oppSel ? "JOGADOR 1+3  VS  JOGADOR 2+4" : "JOGADOR 1+3  VS  BOT 1+2");
            textC(y2 + 22.0f, 0.4f, COL(255,215,70), vs);
        }
    }
    {
        static const int fk[4] = { 6, 7, 8, 1 };
        static const char *const fl[4] = { "ESCOLHER", "MUDAR", "ETAPA", "VOLTAR" };
        uiFoot(4, fk, fl);                                /* por ultimo: nada cobre o rodape */
    }
}

static void drawNameScreen(void)
{
    const float x0 = 82.0f, y0 = 118.0f, cw = 44.0f, ch = 34.0f, gap = 4.0f;
    char one[2] = { 0, 0 }, ttl[32], dflt[16];
    int i;

    sprintf(ttl, "NOME DO JOGADOR %d", nameWho + 1);
    sprintf(dflt, "JOGADOR %d", nameWho + 1);
    uiTitle(ttl);

    hbox(170, 72, 470, 106, CA(255, 215, 60, 0x7c), CA(6, 10, 20, 0x78));
    if (nameLen == 0) {
        textC(80, 0.5f, COL(110,118,132), dflt);
    } else {
        textC(78, 0.6f, COL(255,255,255), nameBuf);
        if ((menuT / 20) & 1) {
            float xe = 320.0f + tw(0.6f, nameBuf) * 0.5f;
            rect(xe + 3, 94, xe + 13, 97, COL(255,230,60));
        }
    }

    for (i = 0; i < 40; i++) {
        int col = i % 10, row = i / 10, sel = (nameCur == i) || (i == 38 && nameCur == 39);
        float x = x0 + col * (cw + gap), y = y0 + row * (ch + gap), w = cw;
        const char *lb;
        if (i == 39) continue;                          /* o OK ocupa duas celulas */
        if (i == 38) w = cw * 2 + gap;
        hbox(x, y, x + w, y + ch, sel ? CA(255, 215, 60, 0x7c) : CA(80, 88, 106, 0x60),
             sel ? CA(70, 60, 14, 0x78) : CA(8, 12, 22, 0x68));
        if (i < 36) { one[0] = KBCH[i]; lb = one; }
        else lb = i == 36 ? "ESP" : (i == 37 ? "APAG" : "OK");
        {
            float sc = i < 36 ? 0.5f : (i == 38 ? 0.5f : 0.3f);
            text(x + w * 0.5f - tw(sc, lb) * 0.5f, y + (ch - 24.0f * sc) * 0.5f, sc,
                 sel ? COL(255,240,150) : COL(190,198,210), lb);
        }
    }
    {
        static const int fk[4] = { 0, 1, 4, 5 };
        static const char *const fl[4] = { "ESCOLHER", "APAGAR", "CONFIRMAR", "VOLTAR" };
        uiFoot(4, fk, fl);
    }
}

/* ---------- OPCOES (som, musica, volume, efeitos, dicas, creditos) ---------- */
enum { OP_SND, OP_MUS, OP_VOL, OP_FX, OP_TIPS, OP_CAM, OP_SAVE, OP_LOAD, OP_CRED, NOP };
static int optSel;
static int slScr, slSel, slAsk;                       /* tela de slots: 0 = fechada, 1 = salvar, 2 = carregar; slAsk = esperando confirmacao */
static const char *slMsg = "";
static void slotInput(u32 pr)
{
    if (pr & PAD_UP)   { slSel = (slSel + NSLOT - 1) % NSLOT; slAsk = 0; slMsg = ""; }
    if (pr & PAD_DOWN) { slSel = (slSel + 1) % NSLOT; slAsk = 0; slMsg = ""; }
    if (pr & (PAD_CIRCLE | PAD_START)) { if (slAsk) { slAsk = 0; slMsg = ""; } else slScr = 0; return; }
    if (!(pr & PAD_CROSS)) return;
    if (slScr == 2 && !slOk[slSel]) { slMsg = "SLOT VAZIO"; return; }
    if (!slAsk && (slScr == 2 || slOk[slSel])) { slAsk = 1; slMsg = ""; return; }       /* sobrescrever / carregar: pede confirmacao */
    slAsk = 0;
    if (slScr == 1) slMsg = slotSave(slSel) ? "JOGO SALVO!" : "ERRO AO SALVAR (MEMORY CARD 1)";
    else            slMsg = slotLoad(slSel) ? "JOGO CARREGADO!" : "ERRO AO CARREGAR";
    slotRefresh();
}
static void slotDraw(void)
{
    static const int fk[3] = { 6, 0, 1 };
    static const char *const fl[3] = { "ESCOLHER", "CONFIRMAR", "VOLTAR" };
    char buf[64];
    int i;
    uiTitle(slScr == 1 ? "SALVAR JOGO" : "CARREGAR JOGO");
    panel(70, 44, 570, 330);
    for (i = 0; i < NSLOT; i++) {
        float y = 60.0f + i * 53.0f;
        int sel = (i == slSel);
        u64 tc = sel ? COL(255,240,150) : COL(180,190,200);
        if (sel) selBar(78, 562, y, 34);
        sprintf(buf, "SLOT %d", i + 1);
        text(112, y + 2, 0.46f, tc, buf);
        if (!slOk[i]) { text(300, y + 8, 0.36f, COL(120,130,145), "VAZIO"); continue; }
        {
            int k, mx = 0;
            for (k = 0; k < NSLOT; k++) if (slOk[k] && slSeq[k] > mx) mx = slSeq[k];
            if (slMe[i] >= 0) sprintf(buf, "SALVO #%d%s   %s", slSeq[i], slSeq[i] == mx ? " (ULTIMO)" : "", CHAR_NAME[slMe[i]]);
            else sprintf(buf, "SALVO #%d%s", slSeq[i], slSeq[i] == mx ? " (ULTIMO)" : "");
            text(230, y - 1, 0.28f, COL(255,235,150), buf);
        }
        if (slHasLg[i]) sprintf(buf, "SERIE %c  TEMP %d  MOEDAS %d  VIT %d", slDiv[i] ? 'B' : 'A', slSeason[i], slCoins[i], slWins[i]);
        else sprintf(buf, "SEM LIGA  MOEDAS %d  VIT %d", slCoins[i], slWins[i]);
        text(230, y + 15, 0.26f, COL(150,220,255), buf);
    }
    hbox(70, 344, 570, 394, CA(255, 215, 60, 0x50), CA(8, 14, 26, 0x70));
    if (slAsk) textC(358, 0.34f, COL(255,190,120), slScr == 1 ? "SOBRESCREVER ESTE SLOT? X CONFIRMA  O CANCELA" : "CARREGAR ESTE SLOT? O PROGRESSO ATUAL SERA SUBSTITUIDO");
    else if (slMsg[0]) textC(358, 0.34f, COL(150,255,170), slMsg);
    else textC(358, 0.32f, COL(150,220,255), slScr == 1 ? "ESCOLHA UM SLOT PARA GRAVAR SEU PROGRESSO" : "ESCOLHA UM SLOT PARA CARREGAR");
    if (slAsk) textC(374, 0.28f, COL(255,235,170), "X: CONFIRMAR");
    uiFoot(3, fk, fl);
}

static int pwDig[4], pwPos;
static const char *pwMsg = "";
static void pwInput(u32 pr)
{
    int k, code;
    if (pr & PAD_LEFT)  pwPos = (pwPos + 3) % 4;
    if (pr & PAD_RIGHT) pwPos = (pwPos + 1) % 4;
    if (pr & PAD_UP)    pwDig[pwPos] = (pwDig[pwPos] + 1) % 10;
    if (pr & PAD_DOWN)  pwDig[pwPos] = (pwDig[pwPos] + 9) % 10;
    if (pr & (PAD_CIRCLE | PAD_START)) { pScr = 0; return; }
    if (!(pr & PAD_CROSS)) return;
    code = pwDig[0] * 1000 + pwDig[1] * 100 + pwDig[2] * 10 + pwDig[3];
    if (code == 7777) { cheatInf = 1; shCoins = 999999; shopSave(); pwMsg = "DINHEIRO INFINITO LIGADO!"; }
    else if (code == 2580) {
        for (k = 0; k < SH_CATS; k++) shOwn[k] = (int)(SH_N[k] >= 32 ? 0xFFFFFFFFu : (1u << SH_N[k]) - 1u);
        rareOwn = (1 << NRARE) - 1; shopSave(); pwMsg = "TUDO DA LOJA LIBERADO!";
    }
    else if (code == 1308) { superCue = 1; pwMsg = "TACO LIBERADO NA ABA SECRETO!"; }
    else if (code == 4040) { devMode = !devMode; pwMsg = devMode ? "MODO DEV LIGADO (QUADRADO NA LIGA)" : "MODO DEV DESLIGADO"; }
    else pwMsg = "SENHA ERRADA";
}
static void pwDraw(void)
{
    char d[2] = { 0, 0 };
    int i;
    uiTitle("SENHAS");
    panel(150, 100, 490, 330);
    for (i = 0; i < 4; i++) {
        d[0] = (char)('0' + pwDig[i]);
        cham(190.0f + i * 70.0f, 160, 240.0f + i * 70.0f, 220, 6.0f, i == pwPos ? COL(160,110,20) : COL(40,36,70));
        textCF(215.0f + i * 70.0f, 178.0f, 0.7f, COL(255,255,255), d, 44.0f);
    }
    textCF(320.0f, 250.0f, 0.34f, COL(255,215,60), pwMsg, 320.0f);
    textCF(320.0f, 292.0f, 0.28f, COL(190,200,215), "DIRECIONAL, X: CONFIRMAR, O: VOLTAR", 320.0f);
}

static void optInput(u32 pr)
{
    int d = ((pr & PAD_RIGHT) ? 1 : 0) - ((pr & PAD_LEFT) ? 1 : 0), tog = d || (pr & PAD_CROSS);
    if (pScr == 3) { pwInput(pr); return; }
    if (slScr) { slotInput(pr); return; }
    if (pr & PAD_SQUARE) { pScr = 3; pwPos = 0; pwMsg = ""; return; }
    if (pr & PAD_UP)   optSel = (optSel + NOP - 1) % NOP;
    if (pr & PAD_DOWN) optSel = (optSel + 1) % NOP;
    if (pr & (PAD_CIRCLE | PAD_START)) { state = S_MENU; return; }
    switch (optSel) {
    case OP_SND:  if (tog) sndOn = !sndOn; break;
    case OP_MUS:  if (tog) { musOn = !musOn; musicSetEnabled(musOn); } break;
    case OP_VOL:  if (d) { volLvl += d; if (volLvl < 0) volLvl = 0; if (volLvl > 10) volLvl = 10; musicSetVolume(volLvl); } break;
    case OP_FX:   if (tog) fxOn = !fxOn; break;
    case OP_TIPS: if (tog) tipsOn = !tipsOn; break;
    case OP_CAM:  if (tog) camMode = (camMode + (d ? d : 1) + 4) % 4; break;
    case OP_SAVE: if (pr & PAD_CROSS) { slScr = 1; slSel = 0; slAsk = 0; slMsg = ""; slotRefresh(); } break;
    case OP_LOAD: if (pr & PAD_CROSS) { slScr = 2; slSel = 0; slAsk = 0; slMsg = ""; slotRefresh(); } break;
    case OP_CRED: if (pr & PAD_CROSS) state = S_CREDITS; break;
    }
}

/* linha de selecao animada (faixa dourada + seta) */
static void selBar(float x1, float x2, float y, float h)
{
    float bob = 3.0f * sinf(menuT * 0.2f), sk = 7.0f, top = y - 6.0f, bot = y + h, mid = (top + bot) * 0.5f;
    int pul = 0x0c + (int)(0x0c * (1.0f + sinf(menuT * 0.12f)));
    quad(x1 + sk, top - 2, x2, top - 2, x2 - sk, bot + 2, x1 - 1, bot + 2, CA(255, 205, 60, 0xa0));           /* contorno dourado */
    slantG(x1, top, x2 - sk, bot, sk, COL(190, 50, 38), COL(104, 20, 36));                                      /* corpo vermelho */
    slantSeg(x1, x2 - sk, top, bot - top, sk, 0.0f, 0.45f, CA(255, 255, 255, 0x1a));                            /* brilho de vidro */
    slant(x1, top, x2 - sk, bot, sk, CA(255, 215, 60, pul));                                                    /* pulso */
    slantSeg(x1, x1 + 5, top, bot - top, sk, 0.0f, 1.0f, COL(255, 230, 60));                                    /* barra da esquerda */
    tri(x1 + 10 + bob, mid - 7, x1 + 10 + bob, mid + 7, x1 + 23 + bob, mid, COL(255, 230, 60));
}

static void drawOptionsScreen(void)
{
    static const char *LB[NOP] = { "SOM", "MUSICA", "VOLUME DA MUSICA", "EFEITOS DA MESA", "DICAS NA TELA", "CAMERA", "SALVAR JOGO", "CARREGAR JOGO", "CREDITOS" };
    static const char *DS[NOP] = { "EFEITOS SONOROS DA MESA, DOS MENUS E DA VITORIA", "LIGA E DESLIGA AS MUSICAS DO PEN DRIVE",
                                   "VOLUME DAS MUSICAS (OS EFEITOS NAO MUDAM)", "ANIMACOES DAS MESAS E BRILHO DA MIRA",
                                   "BARRA DE TECLAS E DICAS NA MIRA", "VISAO: 3D, NORMAL, 1A PESSOA OU TV",
                                   "GRAVA SEU PROGRESSO EM UM DOS 5 SLOTS", "CARREGA O PROGRESSO DE UM DOS 5 SLOTS", "CRIADOR E VERSAO DO JOGO" };
    static const float OY0[NOP] = { 68, 92, 116, 164, 188, 212, 260, 284, 332 };
    static const int fk[5] = { 6, 7, 0, 1, 3 };
    static const char *const fl[5] = { "ESCOLHER", "MUDAR", "OK", "VOLTAR", "SENHAS" };
    char buf[32];
    int i;
    if (pScr == 3) { pwDraw(); return; }
    if (slScr) { slotDraw(); return; }
    uiTitle("OPCOES");
    panel(70, 42, 570, 360);
    uiSection(94, 548, 48, COL(120,200,255), "AUDIO");
    uiSection(94, 548, 144, COL(200,140,255), "VISUAL");
    uiSection(94, 548, 240, COL(120,230,150), "SALVAR E CARREGAR");
    uiSection(94, 548, 310, COL(255,190,110), "SOBRE");
    for (i = 0; i < NOP; i++) {
        float y = OY0[i];
        int sel = (i == optSel);
        u64 tc = sel ? COL(255,240,150) : COL(180,190,200);
        if (sel) selBar(78, 562, y, 22);
        else {                                                  /* marca da secao + divisoria fina */
            static const u8 SC[4][3] = { {120,200,255}, {200,140,255}, {120,230,150}, {255,190,110} };
            const u8 *sk = SC[i <= OP_VOL ? 0 : (i <= OP_CAM ? 1 : (i <= OP_LOAD ? 2 : 3))];
            rect(80, y + 2, 83, y + 18, CA(sk[0], sk[1], sk[2], 0x90));
            rect(100, y + 22, 548, y + 23, CA(255, 255, 255, 0x0c));
        }
        text(112, y + 1, 0.46f, tc, LB[i]);
        switch (i) {
        case OP_SND:  uiToggle(544, y, sndOn, "LIGADO", "DESLIGADO"); break;
        case OP_MUS:  uiToggle(544, y, musOn, "LIGADA", "DESLIGADA"); break;
        case OP_FX:   uiToggle(544, y, fxOn, "LIGADOS", "DESLIGADOS"); break;
        case OP_TIPS: uiToggle(544, y, tipsOn, "LIGADAS", "DESLIGADAS"); break;
        case OP_CAM:  uiChoice(544, y, CAM_NAME[camMode]); break;
        case OP_VOL: {
            int q;
            for (q = 0; q < 10; q++) {
                float bx = 412.0f + q * 13.0f;
                int on = q < volLvl;
                rect(bx, y + 2, bx + 10, y + 20, on ? COL(255, 205 - q * 6, 60) : COL(40,46,60));
            }
            sprintf(buf, "%d%%", volLvl * 10);
            text(404 - tw(0.34f, buf), y + 4, 0.34f, COL(255,255,255), buf);
            break; }
        default:
            text(544 - tw(0.5f, ">"), y + 1, 0.5f, COL(255,230,60), ">");
            break;
        }
    }
    hbox(70, 368, 570, 418, CA(255, 215, 60, 0x50), CA(8, 14, 26, 0x70));
    text(86, 372, 0.28f, COL(150,160,178), "SOBRE");
    textC(388, 0.32f, COL(150,220,255), DS[optSel]);
    if (optSel == OP_SND && !musicReady())            textC(402, 0.28f, COL(255,190,120), musicStatus());
    else if (optSel == OP_MUS || optSel == OP_VOL)    textC(402, 0.28f, COL(255,235,170), musicStatus());
    uiFoot(5, fk, fl);
}

/* ---------- chaveamento do torneio ---------- */
#define TBW (tN == 16 ? 104.0f : 124.0f)                       /* largura da caixa (com 16 jogadores as caixas ficam mais baixas e estreitas) */
static float tCx(int c) { return tN == 16 ? 8.0f + c * 126.0f : 14.0f + c * 152.0f; }
static float tCy(int c, int i) { float y0 = tN == 16 ? 66.0f : 68.0f, sp = tN == 16 ? 17.5f : 36.5f; return y0 + sp * ((float)(i << c) + 0.5f * (float)((1 << c) - 1)); }
static int tVis(int c, int i) { return (c == 0 || tRoundDone(c - 1)) ? tSlot[c][i] : -1; }   /* os resultados de uma fase so aparecem quando todos os jogos dela acabam */

static void tLink(int c, int i, float th, u64 col)            /* caminho da caixa i da rodada c ate a proxima */
{
    float ya = tCy(c, i), ym = tCy(c + 1, i / 2), xr = tCx(c) + TBW, xm = xr + (tN == 16 ? 11.0f : 14.0f), h = th * 0.5f;
    float y1 = ya < ym ? ya : ym, y2 = ya < ym ? ym : ya;
    rect(xr, ya - h, xm + h, ya + h, col);
    rect(xm - h, y1 - h, xm + h, y2 + h, col);
    rect(xm - h, ym - h, tCx(c + 1), ym + h, col);
}

static void tCartao(int pl)                                    /* lado do confronto: pl 0 = voce (esquerda), 1 = rival (direita) */
{
    int comp = pl ? tOpp : tSeat, id = tChar[comp];
    float x1 = pl ? 366.0f : 40.0f, x2 = x1 + 234.0f, bx = pl ? x2 - 28.0f : x1 + 28.0f, tx = pl ? x1 + 90.0f : x2 - 90.0f;
    cham(x1 - 2, 342, x2 + 2, 396, 7.0f, pl ? CA(230, 90, 90, 0x80) : CA(90, 160, 255, 0x80));
    gradV(x1, 344, x2, 394, pl ? COL(96, 30, 40) : COL(26, 58, 110), COL(12, 14, 28));
    drawChar(id, bx, 372.0f, 0.42f, 0, menuT, 0);
    textCF(tx, 351.0f, 0.4f, pl ? COL(255, 255, 255) : COL(255, 240, 150), tName[comp], 160.0f);
    if (THUM(comp)) textCF(tx, 374.0f, 0.26f, rarCol(CHAR_RAR[id]), CHAR_NAME[id], 160.0f);
    else            textCF(tx, 374.0f, 0.26f, COL(150,160,180), "BOT", 160.0f);
}

static void drawBracketScreen(void)
{
    static const char *const CN8[4] = { "QUARTAS", "SEMIFINAL", "FINAL", "CAMPEAO" };
    static const char *const CN16[5] = { "OITAVAS", "QUARTAS", "SEMIFINAL", "FINAL", "CAMPEAO" };
    const char *const *CN = tN == 16 ? CN16 : CN8;
    char buf[96], rl[96];
    int c, i, n, pass;
    float pulse = 0.5f + 0.5f * sinf(menuT * 0.12f);

    uiTitle("TORNEIO");
    for (c = 0; c <= tRounds; c++) {
        int atual = (c == tRound && tRes <= 1);
        if (atual) cham(tCx(c) + 8, 35, tCx(c) + TBW - 8.0f, 50, 6.0f, CA(255, 205, 60, 0x50));
        textCF(tCx(c) + TBW * 0.5f, 38, 0.26f, atual ? COL(255,240,150) : COL(140,150,168), CN[c], TBW - 16.0f);
    }

    for (pass = 0; pass < 3; pass++)                              /* ligacoes: apagadas, depois quem passou, depois o seu caminho */
        for (c = 0; c < tRounds; c++)
            for (i = 0; i < (tN >> c); i++) {
                int comp = tVis(c, i), won = comp >= 0 && tRoundDone(c) && tSlot[c + 1][i / 2] == comp;
                int kind = won ? (THUM(comp) ? 2 : 1) : 0;
                if (kind != pass) continue;
                tLink(c, i, kind ? 3.0f : 1.5f, kind == 2 ? COL(255,205,60) : (kind == 1 ? COL(150,200,235) : COL(52,66,86)));
            }

    for (c = 0; c <= tRounds; c++) {                              /* caixas */
        n = (c == tRounds) ? 1 : (tN >> c);
        for (i = 0; i < n; i++) {
            int comp = tVis(c, i), me = comp >= 0 && THUM(comp), lost = 0, now;
            float x = tCx(c), y = tCy(c, i) - (tN == 16 ? 7.5f : 15.0f);
            if (c < tRounds && comp >= 0 && tRoundDone(c)) { int nx = tSlot[c + 1][i / 2]; lost = (nx >= 0 && nx != comp); }
            now = (c == tRound && tRes <= 1 && comp >= 0 && (comp == tSeat || comp == tOpp));
            if (tN == 16) {                                                           /* 16 jogadores: caixas compactas de uma linha */
                const float bh = 15.0f;
                if (now) cham(x - 3, y - 3, x + TBW + 3, y + bh + 3, 5.0f, me ? CA(255, 220, 70, 0x30 + (int)(0x40 * pulse)) : CA(255, 100, 90, 0x30 + (int)(0x40 * pulse)));
                cham(x - 1, y - 1, x + TBW + 1, y + bh + 1, 3.0f, me ? COL(255,215,70) : COL(70,84,108));
                if (me) gradV(x, y, x + TBW, y + bh, COL(104,80,16), COL(48,36,8));
                else    gradV(x, y, x + TBW, y + bh, COL(30,44,70), COL(10,16,30));
                if (comp < 0) { textCF(x + TBW * 0.5f, y + 2, 0.36f, COL(80,92,112), "?", 20.0f); continue; }
                rect(x + 1, y + 2, x + 3, y + bh - 2, rarCol(CHAR_RAR[tChar[comp]]));  /* faixa da raridade */
                drawChar(tChar[comp], x + 12, y + 8.5f, 0.13f, 0, menuT, 0);
                textFit(x + 22, y + 4, 0.26f, lost ? COL(135,140,155) : (me ? (comp ? COL(120,235,255) : COL(255,240,150)) : rarCol(CHAR_RAR[tChar[comp]])), tName[comp], TBW - 26.0f);
                if (lost) {                                                           /* eliminado: apagado e riscado */
                    rect(x, y, x + TBW, y + bh, CA(0, 0, 0, 0x28));
                    line(x + 6, y + 3, x + 18, y + bh - 3, COL(225,70,70)); line(x + 18, y + 3, x + 6, y + bh - 3, COL(225,70,70));
                }
                continue;
            }
            if (now) cham(x - 4, y - 4, x + 128, y + 34, 7.0f, me ? CA(255, 220, 70, 0x30 + (int)(0x40 * pulse)) : CA(255, 100, 90, 0x30 + (int)(0x40 * pulse)));
            cham(x - 1, y - 1, x + 125, y + 31, 5.0f, me ? COL(255,215,70) : COL(70,84,108));
            if (me) gradV(x + 1, y + 1, x + 123, y + 29, COL(104,80,16), COL(48,36,8));
            else    gradV(x + 1, y + 1, x + 123, y + 29, COL(30,44,70), COL(10,16,30));
            if (comp < 0) { textCF(x + 62, y + 6, 0.5f, COL(80,92,112), "?", 40.0f); continue; }
            rect(x + 1, y + 3, x + 4, y + 27, rarCol(CHAR_RAR[tChar[comp]]));          /* faixa da raridade */
            drawChar(tChar[comp], x + 20, y + 17, 0.26f, 0, menuT, 0);
            if (me) {                                                                 /* jogador: nome digitado e personagem */
                textFit(x + 40, y + 3, 0.3f, lost ? COL(135,140,155) : (comp ? COL(120,235,255) : COL(255,240,150)), tName[comp], 82.0f);
                textFit(x + 40, y + 18, 0.2f, lost ? COL(120,126,140) : rarCol(CHAR_RAR[tChar[comp]]), CHAR_NAME[tChar[comp]], 82.0f);
            } else                                                                    /* rival: so o nome do personagem */
                textFit(x + 40, y + 10, 0.28f, lost ? COL(135,140,155) : rarCol(CHAR_RAR[tChar[comp]]), tName[comp], 82.0f);
            if (lost) {                                                               /* eliminado: apagado e riscado */
                rect(x + 1, y + 1, x + 123, y + 29, CA(0, 0, 0, 0x28));
                line(x + 8, y + 6, x + 32, y + 26, COL(225,70,70)); line(x + 32, y + 6, x + 8, y + 26, COL(225,70,70));
                line(x + 9, y + 6, x + 33, y + 26, COL(225,70,70)); line(x + 33, y + 6, x + 9, y + 26, COL(225,70,70));
            }
        }
    }
    if (tRes == 3) drawTrophy(tCx(tRounds) + TBW * 0.5f, 126.0f, tN == 16 ? 0.58f : 0.7f, menuT);
    else if (tSlot[tRounds][0] < 0) drawTrophy(tCx(tRounds) + TBW * 0.5f, 126.0f, tN == 16 ? 0.36f : 0.45f, 0);

    if (tRes <= 1) {                                              /* cartaz do proximo confronto */
        static const int fk[2] = { 0, 5 };
        static const char *const fl[2] = { "JOGAR", "SAIR DO TORNEIO" };
        tCartao(0); tCartao(1);
        textCF(320.0f, 346.0f, 0.6f, COL(255,215,60), "VS", 80.0f);
        textCF(320.0f, 377.0f, 0.22f, COL(150,220,255), TABLES[tTable].name, 84.0f);
        if (turnSecs()) sprintf(buf, "TEMPO %dS", turnSecs());
        else         sprintf(buf, "SEM TEMPO");
        sprintf(rl, "%s | %s | %s | %s", GMN[gmode], tClassic ? "TACO PADRAO" : (tAbil ? "COM HABILIDADES" : "TACOS LIVRES"), buf, LVL_NAME[botLevel]);
        if (tDuo && !THUM(tOpp)) sprintf(rl, "VEZ DE %s: USE O CONTROLE %d", tName[tSeat], tSeat + 1);
        else if (tDuo && THUM(tOpp)) sprintf(rl, "CONFRONTO ENTRE AMIGOS!");
        textC(403, 0.26f, COL(150,160,180), rl);
        uiFoot(2, fk, fl);
    } else {
        static const int fk[1] = { 0 };
        static const char *const fl[1] = { "VOLTAR AO MENU" };
        if (tRes == 2) sprintf(buf, "%s! CAMPEAO: %s", tDuo ? "VOCES FORAM ELIMINADOS" : "VOCE FOI ELIMINADO", tName[tChamp]);
        else           sprintf(buf, "PARABENS, %s! VOCE E O CAMPEAO!", tName[tChamp]);
        cham(40, 342, 600, 396, 7.0f, CA(255, 205, 60, 0x60));
        gradV(42, 344, 598, 394, COL(40,30,70), COL(12,14,28));
        drawChar(tChar[tChamp], 72.0f, 372.0f, 0.42f, 0, menuT, 0);
        {
            int prize = (tRes == 3 && tChamp == 0 && tNewPrize);                  /* ganhou agora a moldura e o titulo */
            textCF(340.0f, prize ? 351.0f : 361.0f, 0.4f, tRes == 2 ? COL(255,160,140) : COL(255,240,170), buf, 470.0f);
            if (prize) textCF(340.0f, 376.0f, 0.28f, COL(255,215,70), "NOVA MOLDURA E TITULO: CAMPEAO DO TORNEIO (VEJA NA LOJA)", 470.0f);
        }
        uiFoot(1, fk, fl);
    }
}

