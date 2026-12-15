/* ---------- logica ---------- */
static int ballGroup(int i)
{
    if (gmode == GM_PARIMPAR) return i == 0 ? -1 : (i == 1 ? 2 : (i & 1));   /* pares = grupo 0, impares = grupo 1 */
    return i == 0 ? -1 : (i == 8 ? 2 : (i < 8 ? 0 : 1));
}

static int countGroup(int gr)
{
    int i, n = 0;
    for (i = 1; i < 16; i++) if (b[i].in && ballGroup(i) == gr) n++;
    return n;
}

static int plBall(int pl, int k)                      /* k e uma bola do jogador pl? (mesa aberta: todas, menos a 8) */
{
    int gr = grp[pl];
    if (k <= 0) return 0;
    if (gr < 0 || gr > 1) return k != 8;
    return countGroup(gr) > 0 ? ballGroup(k) == gr : k == 8;
}
static int chiqBall(int k) { return chiqOn && chiqOwner >= 0 && plBall(1 - chiqOwner, k); }   /* CHIQUITOLINA: bola do adversario do Chapolin */
static float ballRad(int k) { return chiqBall(k) ? BALL_R * CHIQ_R : BALL_R; }

static void setmsg(const char *s) { strncpy(msg, s, 63); msg[63] = 0; msgTimer = 150; }
static int isBot(void) { return mode == 0 && cur == 1; }
static const char *pname1(int pl);
/* 2x2 e cara ou coroa. toss: 0 nada, 1 formato, 2 cara/coroa, 3 lado ou bola, 4 lado, 5 bola */
static int duoSel, tAnim, toss, tSel, tWin, tFirst, tBallDone, tSideDone, duo, member[2], lastCur, brkRight;
static int cueAlt[2];                                 /* 2x2: taco do parceiro que esta esperando */
static void duoSwap(int t)                            /* charSel[t] = quem joga agora no time t; charSel[t + 2] = parceiro */
{
    int v = charSel[t]; charSel[t] = charSel[t + 2]; charSel[t + 2] = v;
    v = cueSel[t]; cueSel[t] = cueAlt[t]; cueAlt[t] = v;
}
static void duoRestore(void) { int t; for (t = 0; t < 2; t++) if (member[t]) { duoSwap(t); member[t] = 0; } }
#define HEADB (brkRight ? TX0 + TX1 - HEADX : HEADX)
static const char *pname(int pl)
{
    static const char *const H[2][2] = { { "JOGADOR 1", "JOGADOR 3" }, { "JOGADOR 2", "JOGADOR 4" } };
    static const char *const B[2] = { "BOT 1", "BOT 2" };
    if (duo) return (pl == 1 && mode == 0) ? B[member[1]] : H[pl][member[pl]];
    return pname1(pl);
}
static const char *pname1(int pl) { if (tourney) return tName[pl ? tOpp : tSeat];
    return (pl == 1 && mode == 0) ? "BOT" : pnames[pl]; }
static int botCue;                                       /* MESTRE: taco que o bot escolheu para esta tacada */
/* PERSONALIDADE DOS BOTS: cada personagem joga de um jeito quando e o adversario (no BOT) */
enum { ST_EQ, ST_AGR, ST_DEF, ST_TRAP, ST_PREC, ST_CAOS, NSTY };
static const char *STY_NAME[NSTY] = { "EQUILIBRADO", "AGRESSIVO", "DEFENSIVO", "TRAPACEIRO", "PRECISO", "CAOTICO" };
static const char *STY_DESC[NSTY] = { "JOGA NO MEIO TERMO", "BATE FORTE E ARRISCA TACADAS DIFICEIS", "JOGA SEGURO: SO TACADAS RETAS E SUAVES",
                                      "USA OS PODERES O TEMPO TODO", "QUASE NUNCA ERRA A MIRA", "IMPREVISIVEL: ERRA E ACERTA DO NADA" };
static const unsigned char CHAR_STY[21] = { 0, 4, 3, 4, 5,  1, 1, 3, 1, 2,  5, 3, 2, 4, 3,  1, 2, 0, 0, 2,  3 };
static int botStyle(void) { return (mode == 0 && charSel[1] >= 0 && charSel[1] < 21) ? CHAR_STY[charSel[1]] : ST_EQ; }
static int botMaster(void) { return mode == 0 && cur == 1 && (botLevel >= 4 || (botLevel >= 2 && botStyle() == ST_TRAP)) && abilOn && !onlyClassic; }   /* dificuldade MESTRE: o bot usa tacos e poderes */
/* MESTRE: na tacada da bola 8 e preciso escolher (cantar) a cacapa; a bola 8 cair em outra cacapa e derrota */
static int callPk = -1, callManual = 0, callAnn = 0, callShotPk = -1, pk8 = -1;   /* cacapa escolhida, se o jogador mexeu, aviso ja dado, cacapa cantada na tacada, cacapa onde a 8 caiu */
static const char *const PK_NAME[6] = { "CIMA ESQUERDA", "CIMA MEIO", "CIMA DIREITA", "BAIXO ESQUERDA", "BAIXO MEIO", "BAIXO DIREITA" };
static int eightCall(void)       /* esta e a tacada da bola 8 numa partida contra o BOT MESTRE? */
{
    return mode == 0 && botLevel >= 4 && gmode != GM_BR && gmode != GM_PARIMPAR && grp[cur] >= 0 && b[8].in && countGroup(grp[cur]) == 0;
}
static int eightBestPocket(void) /* cacapa mais alinhada com a linha branca -> 8 (padrao, ate o jogador escolher outra) */
{
    int q, best = 0;
    float ux = b[8].x - b[0].x, uy = b[8].y - b[0].y, ul = sqrtf(ux * ux + uy * uy), bs = -1e9f;
    if (ul < 1.0f) ul = 1.0f;
    ux /= ul; uy /= ul;
    for (q = 0; q < 6; q++) {
        float vx = PX[q] - b[8].x, vy = PY[q] - b[8].y, vl = sqrtf(vx * vx + vy * vy), sc;
        if (vl < 1.0f) vl = 1.0f;
        sc = (ux * vx + uy * vy) / vl - vl * 0.0006f;
        if (sc > bs) { bs = sc; best = q; }
    }
    return best;
}
static int curCue(void) { return botMaster() ? botCue : (runOn && cur == 0 ? runCue : ((isBot() || onlyClassic) ? 0 : cueSel[cur])); }   /* SINUCA RUN: o taco do jogador vem das cartas */
static int curAb(void) { return (botMaster() || (abilOn && !isBot() && !onlyClassic)) ? CUE_AB[curCue()] : AB_NONE; }   /* SO TACO PADRAO: todos usam o taco CLASSICO */
/* VAMPIRO: barra de sangue. Cada tacada que encacapa uma bola sua enche 1/3; se errar, a barra seca.
   Com 3 bolas seguidas a barra enche e a 4a tacada vira SEDE DE SANGUE (mais forte e a bola alvo curva para a cacapa) */
#define BLOOD_MAX 3
static int blood[2], bloodShot;
/* MORCEGOS (Vampiro): apos uma tacada SEDE DE SANGUE, na jogada do
 * adversario aparecem morcegos na mesa; as bolas batem neles (fisica). */
#define NBAT  6
#define BATR  9.0f
static float batX[NBAT], batY[NBAT], batVX[NBAT], batVY[NBAT];
static int batOn, batWait, batFor;
static int vampOn(int p)                                 /* a barra de sangue e do TACO VAMPIRO (o BOT usa o taco do personagem Vampiro) */
{
    if (onlyClassic || !abilOn) return 0;
    if (mode == 0 && p == 1) return charSel[1] == 6;
    return abilOn && cueSel[p] == 14;
}
static float cuePowMul(int c)     { return 0.60f + 0.0060f * CUES[c].force; }
static float cueSpinK(int c)      { return 0.08f + 0.0055f * CUES[c].effect; }
static float cueGuideScale(int c) { return 0.45f + 0.004f * CUES[c].aim; }
static float cueBarSpeed(int c)   { return 0.026f - 0.00016f * CUES[c].ctl; }
static float cueVSpin(int c)      { return 0.30f + 0.0050f * CUES[c].effect; }   /* forca do rola/puxa */
static float cueJumpMul(int c)    { return 0.80f + 0.0040f * CUES[c].effect; }   /* altura do pulo */

/* ---- ALEATORIEDADE DA QUEBRA: semente nova a cada partida, triangulo embaralhado e levemente solto ---- */
static float rndSym(void) { return ((int)(rnd() % 2001) - 1000) / 1000.0f; }   /* -1..1 */
static float rnd01(void)  { return (float)(rnd() % 1001) / 1000.0f; }            /* 0..1 */
static void reseedRack(void)
{
#ifdef _EE
    unsigned int t;
    __asm__ __volatile__("mfc0 %0, $9" : "=r"(t));      /* contador de ciclos do EE: muda a cada instante */
    rs ^= t * 2654435761u;
#else
    rs ^= (unsigned int)time(NULL) * 2654435761u;
#endif
    if (rs == 0) rs = 2463534242u;
    rnd(); rnd(); rnd(); rnd();
}

/* deixa o triangulo "de verdade": folga aleatoria entre as bolas (rack mais solto ou mais apertado),
   pequeno desvio em cada bola e a branca nunca sai exatamente do mesmo ponto */
static void rackLoosen(void)
{
    int i;
    float gx = rnd01() * 0.12f, gy = rnd01() * 0.12f;
    for (i = 1; i < 16; i++) {
        if (!b[i].in) continue;
        b[i].x += (b[i].x - FOOTX) * (gx / (BALL_R * 1.76f));
        b[i].y += (b[i].y - TCY)   * (gy / (2.0f * BALL_R + 0.4f));
        b[i].x += rndSym() * 0.08f;
        b[i].y += rndSym() * 0.08f;
    }
    b[0].x = HEADX + rndSym() * 2.0f;
    b[0].y = TCY   + rndSym() * 2.5f;
}

/* embaralha o triangulo: bola 1 na ponta e a 8 no centro (como antes); uma lisa e uma listrada nos cantos de tras;
   o resto em ordem aleatoria */
static void rackShuffle(int order[15])
{
    int pool[13], n = 0, i, j, t, cA = -1, cB = -1, wantSolid = (int)(rnd() & 1);
    static const int rest[11] = { 1, 2, 3, 5, 6, 7, 8, 9, 11, 12, 13 };
    for (i = 2; i <= 7; i++)  pool[n++] = i;
    for (i = 9; i <= 15; i++) pool[n++] = i;
    for (i = n - 1; i > 0; i--) { j = (int)(rnd() % (unsigned)(i + 1)); t = pool[i]; pool[i] = pool[j]; pool[j] = t; }
    for (i = 0; i < n; i++) if ((pool[i] <= 7) == (wantSolid != 0)) { cA = pool[i]; break; }
    for (i = 0; i < n; i++) if ((pool[i] <= 7) != (wantSolid != 0)) { cB = pool[i]; break; }
    order[0] = 1; order[4] = 8; order[10] = cA; order[14] = cB;
    for (i = 0, j = 0; i < n; i++) if (pool[i] != cA && pool[i] != cB) order[rest[j++]] = pool[i];
}

static void rack(void)
{
    int order[15] = {1,9,2,10,8,3,11,4,12,5,13,6,14,7,15};
    int i, r, c, k = 0;
    rackShuffle(order);
    memset(fallT, 0, sizeof(fallT));
    for (i = 0; i < 16; i++) { b[i].vx = b[i].vy = 0; b[i].z = b[i].vz = 0; b[i].in = 1; resetOrient(i); }
    b[0].x = HEADX; b[0].y = TCY;
    for (r = 0; r < 5; r++)
        for (c = 0; c <= r; c++) {
            int id = order[k++];
            b[id].x = FOOTX + r * (BALL_R * 1.76f);
            b[id].y = TCY + (c - r * 0.5f) * (2 * BALL_R + 0.4f);
        }
    rackLoosen();
}

/* posicoes iniciais da sinuca brasileira (mesa real): cada cor com 2 bolas coladas no meio da sua
   cabeceira e 1 bola em cada tabela comprida; a branca no centro. s: 0..3 jogador 1 | 4..7 jogador 2 */
static void brPos(int s, float *x, float *y)
{
    float ex0 = TX0 + BALL_R + 1.5f, ex1 = TX1 - BALL_R - 1.5f, ey0 = TY0 + BALL_R + 1.5f, ey1 = TY1 - BALL_R - 1.5f;
    float sx0 = TX0 + 0.308f * (TX1 - TX0), sx1 = TX0 + 0.692f * (TX1 - TX0), pd = BALL_R + 1.2f;
    switch (s) {
    case 0:  *x = ex0; *y = TCY - pd; break;
    case 1:  *x = ex0; *y = TCY + pd; break;
    case 2:  *x = sx0; *y = ey0;      break;
    case 3:  *x = sx0; *y = ey1;      break;
    case 4:  *x = ex1; *y = TCY - pd; break;
    case 5:  *x = ex1; *y = TCY + pd; break;
    case 6:  *x = sx1; *y = ey0;      break;
    default: *x = sx1; *y = ey1;      break;
    }
}

/* modo brasileiro: branca no meio e 4 bolas de cada jogador (disposicao da mesa real) */
static void rackBR(void)
{
    int i, k;
    memset(fallT, 0, sizeof(fallT));
    for (i = 0; i < 16; i++) { b[i].vx = b[i].vy = 0; b[i].z = b[i].vz = 0; b[i].in = 0; resetOrient(i); }
    b[0].in = 1; b[0].x = TCX; b[0].y = TCY;
    for (k = 0; k < 4; k++) {
        b[1 + k].in = 1; brPos(k, &b[1 + k].x, &b[1 + k].y);
        b[9 + k].in = 1; brPos(4 + k, &b[9 + k].x, &b[9 + k].y);
    }
}

/* PAR OU IMPAR: 14 bolas (2 a 15) no triangulo; so falta um lugar no canto de tras (a bola 1 nao existe) */
static void rackPI(void)
{
    int order[14] = { 2,3,4,5,6,7,8,9,10,11,12,13,14,15 };
    int i, r, c, k = 0;
    for (i = 13; i > 1; i--) { int j = 1 + (int)(rnd() % (unsigned)i), t = order[i]; order[i] = order[j]; order[j] = t; }   /* a bola 2 fica na ponta */
    memset(fallT, 0, sizeof(fallT));
    for (i = 0; i < 16; i++) { b[i].vx = b[i].vy = 0; b[i].z = b[i].vz = 0; b[i].in = 0; resetOrient(i); }
    b[0].in = 1; b[0].x = HEADX; b[0].y = TCY;
    for (r = 0; r < 5 && k < 14; r++)
        for (c = 0; c <= r && k < 14; c++) {
            int id = order[k++];
            b[id].in = 1;
            b[id].x = FOOTX + r * (BALL_R * 1.76f);
            b[id].y = TCY + (c - r * 0.5f) * (2 * BALL_R + 0.4f);
        }
    rackLoosen();
}

/* BOLA 8 MINI: 3 lisas, 3 listradas e a 8 (no meio) num triangulo pequeno */
static void rackMini(void)
{
    int ids[7] = { 1, 9, 2, 10, 8, 3, 11 };
    static const int pr[7] = { 0, 1, 1, 2, 2, 2, 3 }, pc[7] = { 0, 0, 1, 0, 1, 2, 1 };
    int i, n = (gmode == GM_DUEL) ? 5 : 7;                  /* duelo: 2 lisas, 2 listradas e a 8 */
    rack();
    {   /* embaralha as bolas que nao sao a da ponta (1) nem a 8 do centro */
        static const int sl7[5] = { 1, 2, 3, 5, 6 }, sl5[3] = { 1, 2, 3 };
        const int *sl = (n == 7) ? sl7 : sl5; int ns = (n == 7) ? 5 : 3, q;
        for (q = ns - 1; q > 0; q--) { int j = (int)(rnd() % (unsigned)(q + 1)), t = ids[sl[q]]; ids[sl[q]] = ids[sl[j]]; ids[sl[j]] = t; }
    }
    for (i = 1; i < 16; i++) b[i].in = 0;
    for (i = 0; i < n; i++) {
        int id = ids[i];
        b[id].in = 1;
        b[id].x = FOOTX + pr[i] * (BALL_R * 1.76f);
        b[id].y = TCY + (pc[i] - pr[i] * 0.5f) * (2 * BALL_R + 0.4f);
    }
    rackLoosen();
}

static int piFirst;                                  /* PAR OU IMPAR: a tacada de quebra ainda nao foi dada (nela nao ha falta por bola errada) */
static void autoAim(void);
static void newGame(int m)
{
    char buf[40];
    mode = m;
    reseedRack();                                    /* semente nova: cada quebra sai diferente */
    piFirst = (gmode == GM_PARIMPAR);
    if (gmode == GM_BR) { rackBR(); grp[0] = 0; grp[1] = 1; }
    else if (gmode == GM_PARIMPAR) { rackPI(); grp[0] = 0; grp[1] = 1; }
    else                { if (gmode == GM_MINI || gmode == GM_DUEL) rackMini(); else rack();   grp[0] = grp[1] = -1; }
    cur = 0; ang = 0; pwr = 0;
    charging = 0; breakShot = (gmode != GM_BR); botTimer = 0; botPlanned = 0; state = S_AIM;
    spinSel = spinCur = 0; barDir = 1.0f;
    spinV = spinVCur = 0; jumpArm = 0; overT = 0;
    chalk[0] = chalk[1] = 1.0f; chalkAnim = 0;
    abilArm = 0; abilKind = AB_NONE; abilT = 0; abilFx = 0; fricMul = 1.0f; pockMul = 1.0f; abilForgive = 0; abilExtra = 0; rastT = -1; grinchPend = 0; curse[0] = curse[1] = 0; hackOn = 0; abilCD[0] = abilCD[1] = 0;
    blood[0] = blood[1] = 0; bloodShot = 0; batOn = 0; batWait = 0;
    graveSel = 0; graveOpen = 0; graveOn = 0; buryBall = 0; buryT = 0; potN = 0; memset(graveIn, 0, sizeof(graveIn));
    raceCnt[0] = raceCnt[1] = 0;
    copSel = 0; copOpen = 0; copTgt = 0; lockBall = 0; lockOwner = 0; sirenT[0] = sirenT[1] = 0; ghostBall = 0; chSel = 0; chOpen = 0; cornBall = 0; cornOwner = 0; chiqOn = 0; chiqOwner = -1; conSel = 0; conOpen = 0; blkN = 0; blkOwner = -1; ilSel = 0; ilOpen = 0; ilTgt = 0; hatBall = 0; hatOwner = -1; trocaT = 0;
    turnReset = 1; turnCur = -1;
    repKeepN = 0;                                        /* partida nova: nenhum replay guardado */
    brkRight = 0; duoRestore(); cueAlt[0] = cueAlt[1] = 0; lastCur = 0;
    duo = (training || tourney) ? 0 : duoSel;
    toss = training ? 0 : 2; tSel = 0; tAnim = 0;
    sprintf(buf, gmode == GM_BR ? "%s COMECA" : "%s - QUEBRA", pname(0));
    setmsg(buf);
    autoAim();                                           /* ja comeca mirando numa bola sua (no meio), nao no angulo 0 */
}

/* ---------- TELA DE VERSUS: aparece antes de toda partida (jogar, torneio, revanche, reiniciar) ---------- */
#define VS_LEN 300                                    /* quadros ate a partida comecar sozinha (5 s); X ou START comeca na hora */
static int vsT;

static void vsBegin(int m)                            /* prepara a partida e mostra a tela de VS (o treino nao tem adversario: vai direto) */
{
    newGame(m);
    if (training) return;
    vsT = 0; state = S_VS;
}

/* BAGUNCA: sacode as bolas do adversario (cada uma ganha um empurrao em direcao aleatoria) */
static void bagunca(void)
{
    int k, og = grp[1 - cur];
    if (og < 0 && grp[cur] >= 0 && grp[cur] < 2) og = 1 - grp[cur];
    for (k = 1; k < 16; k++) {
        float an, sp;
        if (!b[k].in) continue;
        if (og >= 0 ? ballGroup(k) != og : k == 8) continue;      /* mesa aberta: bagunca todas, menos a 8 */
        an = (rnd() % 6283) / 1000.0f; sp = 90.0f + (rnd() % 1000) / 10.0f;
        b[k].vx += cosf(an) * sp; b[k].vy += sinf(an) * sp;
    }
    fxX = TCX; fxY = TCY;
}

/* POSEIDON (MARE ALTA): uma onda empurra todas as bolas da mesa (menos a branca) para a cacapa mais proxima de cada uma.
   Forca fraca: so as bolas que ja estao perto de uma cacapa chegam la */
static void marePush(void)
{
    int k, p;
    for (k = 1; k < 16; k++) {
        float bd = 1e9f, dx = 0.0f, dy = 0.0f, d;
        if (!b[k].in) continue;
        for (p = 0; p < 6; p++) {
            float ddx = PX[p] - b[k].x, ddy = PY[p] - b[k].y, d2 = ddx * ddx + ddy * ddy;
            if (d2 < bd) { bd = d2; dx = ddx; dy = ddy; }
        }
        d = sqrtf(bd);
        if (d < 1.0f) continue;
        b[k].vx += dx / d * 85.0f; b[k].vy += dy / d * 85.0f;
    }
    fxX = TCX; fxY = TCY;
}

/* ROBO (IMA): puxa as bolas do jogador para a cacapa mais proxima de cada uma (forca fraca).
   Mesa aberta: todas, menos a 8. So sobrou a 8: ela tambem */
static int ownBall(int k)
{
    int gr = grp[cur];
    if (gr < 0) return k != 8;
    return countGroup(gr) > 0 ? ballGroup(k) == gr : k == 8;
}
static void imaPull(void)
{
    int k, p;
    for (k = 1; k < 16; k++) {
        float bd = 1e9f, dx = 0.0f, dy = 0.0f, d;
        if (!b[k].in || !ownBall(k)) continue;
        for (p = 0; p < 6; p++) {
            float ddx = PX[p] - b[k].x, ddy = PY[p] - b[k].y, d2 = ddx * ddx + ddy * ddy;
            if (d2 < bd) { bd = d2; dx = ddx; dy = ddy; }
        }
        d = sqrtf(bd);
        if (d < 1.0f) continue;
        b[k].vx += dx / d * 70.0f; b[k].vy += dy / d * 70.0f;
    }
    fxX = TCX; fxY = TCY;
}

/* GRINCH: ao usar a habilidade, sorteia um dos poderes. O sorteio e "viciado" pela situacao da mesa:
   poucas bolas -> mais PUXAO VERDE | adversario perto de ganhar ou com muitas bolas -> mais BAGUNCA */
static const char *GR_NAME[2] = { "PUXAO VERDE", "BAGUNCA" };
static int grinchPick(void)
{
    static const int KIND[2] = { AB_SUGAR, AB_BAGUNCA };
    int w[2] = { 10, 10 }, i, k, alive = 0, oppN, og = grp[1 - cur];
    if (og < 0 && grp[cur] >= 0 && grp[cur] < 2) og = 1 - grp[cur];
    for (k = 1; k < 16; k++) if (b[k].in) alive++;
    oppN = og >= 0 ? countGroup(og) : alive;
    if (alive <= 6) w[0] += 25; else if (alive <= 9) w[0] += 8;
    if (oppN <= 2) w[1] += 30; else if (oppN >= 5) w[1] += 10;
    i = ((int)(rnd() % (unsigned)(w[0] + w[1])) < w[0]) ? 0 : 1;
    return KIND[i];
}
static void grinchEnsure(void) { if (!grinchPend) grinchPend = grinchPick(); }
static const char *grinchName(void) { grinchEnsure(); return GR_NAME[grinchPend == AB_SUGAR ? 0 : 1]; }

/* COVEIRO: 3 poderes que o jogador escolhe (O na mira arma e troca: ENTERRO > COVA > RESSUSCITAR > cancelar) */
static void respot(int id, float x, float y);
static int graveFindRevive(void)                      /* bola do adversario encacapada mais recentemente (ainda fora da mesa) */
{
    int n, og = grp[1 - cur];
    if (og < 0 || og > 1) return -1;
    for (n = 1; n <= 32 && n <= potN; n++) {
        int id = potLog[(potN - n) & 31];
        if (id > 0 && !IS8(id) && !b[id].in && ballGroup(id) == og) return id;
    }
    return -1;
}
static const char *graveWhy(int k)                    /* NULL = o poder pode ser usado agora; senao o motivo */
{
    if (k == 0) {
#if ENTERRO_SO_ULTIMA
        if (grp[cur] < 0 || grp[cur] > 1 || countGroup(grp[cur]) != 1)
            return gmode == GM_BR ? "ENTERRO: SO NA SUA ULTIMA BOLA" : "ENTERRO: SO NA SUA ULTIMA BOLA ANTES DA 8";
#endif
    } else if (k == 2 && graveFindRevive() < 0) return "RESSUSCITAR: NENHUMA BOLA DO ADVERSARIO NO CEMITERIO";
    return NULL;
}
/* POLICIAL: bola do adversario que pode ser presa (mesa aberta: qualquer uma, menos a 8; so sobrou a 8: ela tambem) */
static int copCand(int k)
{
    int og = grp[1 - cur];
    if (k < 1 || k > 15 || !b[k].in || k == cornBall) return 0;
    if (og < 0 && grp[cur] >= 0 && grp[cur] < 2) og = 1 - grp[cur];
    if (og < 0) return k != 8;
    return countGroup(og) > 0 ? ballGroup(k) == og : k == 8;
}
static int copNext(int from, int dir)                 /* proxima bola presavel (QUADRADO troca o alvo) */
{
    int n, k = from;
    for (n = 0; n < 16; n++) { k = (k + dir + 16) % 16; if (copCand(k)) return k; }
    return -1;
}
static int copBest(void)                              /* alvo inicial: a bola do adversario mais perto de uma cacapa */
{
    int k, p, best = -1;
    float bd = 1e9f;
    for (k = 1; k < 16; k++) {
        if (!copCand(k)) continue;
        for (p = 0; p < 6; p++) {
            float dx = b[k].x - PX[p], dy = b[k].y - PY[p], d2 = dx * dx + dy * dy;
            if (d2 < bd) { bd = d2; best = k; }
        }
    }
    return best;
}
static const char *copWhy(int k)                      /* NULL = o poder pode ser usado agora; senao o motivo */
{
    if (k == 0 && copBest() < 0) return "ALGEMAS: NENHUMA BOLA DO ADVERSARIO NA MESA";
    return NULL;
}
/* CHAPOLIN (corneta): bola do adversario que pode ser paralisada (nunca a 8; nunca a ultima da cor dele, que ficaria impossivel de encacapar) */
static int cornCand(int k) { return copCand(k) && k != 8 && !(ballGroup(k) < 2 && countGroup(ballGroup(k)) <= 1); }
static int cornNext(int from, int dir)
{
    int n, k = from;
    for (n = 0; n < 16; n++) { k = (k + dir + 16) % 16; if (cornCand(k)) return k; }
    return -1;
}
static int cornBest(void)                             /* alvo inicial: a bola do adversario mais perto de uma cacapa */
{
    int k, p, best = -1;
    float bd = 1e9f;
    for (k = 1; k < 16; k++) {
        if (!cornCand(k)) continue;
        for (p = 0; p < 6; p++) {
            float dx = b[k].x - PX[p], dy = b[k].y - PY[p], d2 = dx * dx + dy * dy;
            if (d2 < bd) { bd = d2; best = k; }
        }
    }
    return best;
}
static const char *chWhy(int k)                       /* NULL = o poder pode ser usado agora; senao o motivo */
{
    if (k == 0) {
        if (cornBall > 0 && b[cornBall].in) return "CORNETA: JA HA UMA BOLA PARALISADA";
        if (cornBest() < 0) return "CORNETA: NENHUMA BOLA DO ADVERSARIO PODE SER PARALISADA";
    }
    return NULL;
}
/* ---- CONSTRUTOR: blocos ---- */
static int blkCollide(Ball *q, float r, int bounce)   /* empurra a bola para fora dos blocos e rebate (1 = bateu) */
{
    int k, hit = 0;
    for (k = 0; k < blkN; k++) {
        float x0 = blkX[k] - BLK_H, x1 = blkX[k] + BLK_H, y0 = blkY[k] - BLK_H, y1 = blkY[k] + BLK_H;
        float cx = q->x, cy = q->y, dx, dy, d2;
        if (cx < x0) cx = x0; else if (cx > x1) cx = x1;
        if (cy < y0) cy = y0; else if (cy > y1) cy = y1;
        dx = q->x - cx; dy = q->y - cy; d2 = dx * dx + dy * dy;
        if (d2 >= r * r) continue;
        if (d2 > 0.0001f) {
            float d = sqrtf(d2), nx = dx / d, ny = dy / d, vn;
            q->x += nx * (r - d); q->y += ny * (r - d);
            vn = q->vx * nx + q->vy * ny;
            if (bounce && vn < 0.0f) { q->vx -= 1.78f * vn * nx; q->vy -= 1.78f * vn * ny; hit = 1; }
        } else {                                      /* centro dentro do bloco: sai pelo lado mais perto */
            float m = q->x - x0; int side = 0;
            if (x1 - q->x < m) { m = x1 - q->x; side = 1; }
            if (q->y - y0 < m) { m = q->y - y0; side = 2; }
            if (y1 - q->y < m) { m = y1 - q->y; side = 3; }
            if (side == 0)      { q->x = x0 - r; if (bounce && q->vx > 0.0f) q->vx = -q->vx * 0.78f; }
            else if (side == 1) { q->x = x1 + r; if (bounce && q->vx < 0.0f) q->vx = -q->vx * 0.78f; }
            else if (side == 2) { q->y = y0 - r; if (bounce && q->vy > 0.0f) q->vy = -q->vy * 0.78f; }
            else                { q->y = y1 + r; if (bounce && q->vy < 0.0f) q->vy = -q->vy * 0.78f; }
            hit = 1;
        }
    }
    return hit;
}
static int blkPass(int i)                             /* CONSTRUTOR: as bolas do DONO dos blocos atravessam (a branca so na vez dele); so as do adversario batem */
{
    if (blkOwner < 0) return 0;
    if (i == 0) return cur == blkOwner;
    if (grp[blkOwner] < 0 || grp[blkOwner] > 1) return 0;   /* mesa aberta: ainda nao se sabe de quem e cada bola */
    return plBall(blkOwner, i);
}
static void blkSettle(void)                           /* bola que estava no lugar do bloco e empurrada para fora */
{
    int i;
    for (i = 0; i < 16; i++) if (b[i].in) blkCollide(&b[i], ballRad(i), 0);
}
static void blkWallPos(int t, float *xs, float *ys)   /* onde ficaria a PAREDE da bola t: entre ela e a cacapa mais proxima */
{
    int p, bp = 0, k, vert;
    float bd = 1e9f, ux, uy, dl, dw, cx, cy, lo, hi;
    for (p = 0; p < 6; p++) {
        float dx = PX[p] - b[t].x, dy = PY[p] - b[t].y, d2 = dx * dx + dy * dy;
        if (d2 < bd) { bd = d2; bp = p; }
    }
    dl = sqrtf(bd); if (dl < 1.0f) dl = 1.0f;
    ux = (PX[bp] - b[t].x) / dl; uy = (PY[bp] - b[t].y) / dl;
    dw = dl * 0.55f; if (dw < BALL_R + BLK_H + 2.0f) dw = BALL_R + BLK_H + 2.0f;
    cx = b[t].x + ux * dw; cy = b[t].y + uy * dw;
    vert = fabsf(ux) > fabsf(uy);                     /* caminho mais horizontal: a parede fica em pe */
    for (k = 0; k < BLK_MAX; k++) {
        xs[k] = cx + (vert ? 0.0f : (k - 1) * 2.0f * BLK_H);
        ys[k] = cy + (vert ? (k - 1) * 2.0f * BLK_H : 0.0f);
        lo = TX0 + BLK_H + 1.0f; hi = TX1 - BLK_H - 1.0f; if (xs[k] < lo) xs[k] = lo; if (xs[k] > hi) xs[k] = hi;
        lo = TY0 + BLK_H + 1.0f; hi = TY1 - BLK_H - 1.0f; if (ys[k] < lo) ys[k] = lo; if (ys[k] > hi) ys[k] = hi;
    }
}
static void blkRubble(void)                           /* ENTULHO: 3 blocos soltos, longe das bolas e entre si */
{
    int n = 0, tries = 0, i;
    while (n < BLK_MAX && tries++ < 300) {
        float x = TX0 + 50.0f + rnd01() * ((TX1 - TX0) - 100.0f), y = TY0 + 36.0f + rnd01() * ((TY1 - TY0) - 72.0f);
        int ok = 1;
        for (i = 0; i < 16 && ok; i++)
            if (b[i].in && hypotf(b[i].x - x, b[i].y - y) < BALL_R + BLK_H * 1.45f + BALL_R + 3.0f) ok = 0;
        for (i = 0; i < n && ok; i++)
            if (hypotf(blkX[i] - x, blkY[i] - y) < BLK_H * 2.0f + BALL_R * 3.0f) ok = 0;
        if (ok) { blkX[n] = x; blkY[n] = y; n++; }
    }
    blkN = n;
}
static const char *conWhy(int k)                      /* NULL = o poder pode ser usado agora; senao o motivo */
{
    if (k == 0 && copBest() < 0) return "PAREDE: NENHUMA BOLA DO ADVERSARIO NA MESA";
    return NULL;
}

static int hatCand(int k);
static void rvNotePower(int ab) { if (RV_ON() && ab > 0 && ab < NAB) rvPow[ab]++; }
static void rvEval(void)                              /* depois de cada tacada do jogador: anota, provoca e aprende (um evento por tacada) */
{
    int k, best = 0, bn = 0, bp = 0, pk;
    if (!(mode == 0 && !training && botLevel >= 1)) return;
    for (k = 1; k < NAB; k++) if (rvPow[k] > bn) { bn = rvPow[k]; best = k; }
    for (pk = 1; pk < 6; pk++) if (rvPock[pk] > rvPock[bp]) bp = pk;
    if (bn >= 2 && !rvNoted[0]) { rvNoted[0] = 1; sprintf(rvMsg, "O BOT ANOTOU: VOCE ADORA %s", AB_NAME[best]); }
    else if (bn >= 4 && !rvLearnAb) { rvLearnAb = best; sprintf(rvMsg, "O BOT APRENDEU: %s DEMORA MAIS PARA VOLTAR", AB_NAME[best]); }
    else if (rvPots >= 4 && rvPock[bp] * 2 >= rvPots && !rvNoted[1]) { rvNoted[1] = 1; strcpy(rvMsg, "O BOT NOTOU: SEMPRE NA MESMA CACAPA, NE?"); }
    else if (rvPots >= 6 && rvPock[bp] >= 4 && rvPock[bp] * 100 >= rvPots * 40 && rvBlindPk < 0) { rvBlindPk = bp; strcpy(rvMsg, "O BOT BLINDOU A SUA CACAPA FAVORITA!"); }
    else if (rvHardBreaks >= 2 && !rvBreakL) { rvBreakL = 1; strcpy(rvMsg, "O BOT APRENDEU A SEGURAR A SUA QUEBRA"); }
    else if (rvShots >= 8 && rvBrute * 100 >= rvShots * 60 && !rvFastL) { rvFastL = 1; strcpy(rvMsg, "O BOT TE CONHECE: SEMPRE FORCA MAXIMA! BARRA RAPIDA"); }
}
static void bossGhost(void)                           /* CHEFE O FANTASMA: uma bola dele some na sua jogada e volta quando e a vez dele */
{
    int k, n = 0, pool[16];
    for (k = 1; k < 16; k++) if (hatCand(k)) pool[n++] = k;
    if (n <= 0) return;
    k = pool[(int)(rnd() % (unsigned int)n)];
    hatBall = k; hatOwner = 0; fxX = b[k].x; fxY = b[k].y;
    b[k].in = 0; b[k].vx = b[k].vy = 0.0f; fallT[k] = 0; pocketed[k] = 0;
    setmsg("CHEFE: UMA BOLA DELE SUMIU!");
}
static int validPlace(float x, float y);
static int ilCand(int k)                              /* TROCA: bola SUA (mesa aberta: qualquer uma, menos a 8) que pode trocar de lugar com a branca */
{
    if (k < 1 || k > 15 || !b[k].in || LOCKED(k) || k == ghostBall || b[k].z > 0.5f) return 0;
    return plBall(cur, k);
}
static int ilNext(int from, int dir)
{
    int n, k = from;
    for (n = 0; n < 16; n++) { k = (k + dir + 16) % 16; if (ilCand(k)) return k; }
    return -1;
}
static int ilBest(void)                               /* alvo inicial: a sua bola mais longe da branca */
{
    int k, best = -1;
    float bd = -1.0f;
    for (k = 1; k < 16; k++) {
        float dx, dy, d2;
        if (!ilCand(k)) continue;
        dx = b[k].x - b[0].x; dy = b[k].y - b[0].y; d2 = dx * dx + dy * dy;
        if (d2 > bd) { bd = d2; best = k; }
    }
    return best;
}
static int hatCand(int k) { return copCand(k) && !IS8(k); }   /* CARTOLA: bola do adversario (nunca a bola 8) */
static int hatNext(int from, int dir)
{
    int n, k = from;
    for (n = 0; n < 16; n++) { k = (k + dir + 16) % 16; if (hatCand(k)) return k; }
    return -1;
}
static int hatBest(void)                              /* alvo inicial: a bola do adversario mais perto de uma cacapa */
{
    int k, p, best = -1;
    float bd = 1e9f;
    for (k = 1; k < 16; k++) {
        if (!hatCand(k)) continue;
        for (p = 0; p < 6; p++) {
            float dx = b[k].x - PX[p], dy = b[k].y - PY[p], d2 = dx * dx + dy * dy;
            if (d2 < bd) { bd = d2; best = k; }
        }
    }
    return best;
}
static const char *ilWhy(int k)                       /* NULL = o poder pode ser usado agora; senao o motivo */
{
    if (k == 0 && ilBest() < 0) return "TROCA: NENHUMA BOLA SUA NA MESA";
    if (k == 1 && hatBest() < 0) return "CARTOLA: NENHUMA BOLA DO ADVERSARIO VALIDA";
    return NULL;
}
static void hatReturn(void)                           /* CARTOLA: a bola volta num ponto aleatorio, longe das cacapas e das outras bolas */
{
    int t = hatBall, tries, p;
    char tb[64];
    hatBall = 0; hatOwner = -1;
    if (t <= 0 || b[t].in) return;
    for (tries = 0; tries < 600; tries++) {
        float x = TX0 + 30.0f + rnd01() * ((TX1 - TX0) - 60.0f), y = TY0 + 30.0f + rnd01() * ((TY1 - TY0) - 60.0f);
        int ok = validPlace(x, y);
        for (p = 0; p < 6 && ok; p++) if (hypotf(x - PX[p], y - PY[p]) < 75.0f) ok = 0;
        if (ok && b[0].in && hypotf(x - b[0].x, y - b[0].y) < 2.0f * BALL_R + 3.0f) ok = 0;
        if (ok) { respot(t, x, y); fxX = b[t].x; fxY = b[t].y; sprintf(tb, "A BOLA %d VOLTOU DA CARTOLA", t); setmsg(tb); return; }
    }
    respot(t, TCX, TCY);
}
static void trocaDo(void)                             /* TROCA: a branca e a bola escolhida trocam de lugar (teleporte tatico) */
{
    int t = ilTgt;
    float ax, ay;
    char tb[64];
    if (t < 1 || !ilCand(t)) { setmsg("TROCA: BOLA INVALIDA"); return; }
    ax = b[0].x; ay = b[0].y;
    trocaAX = ax; trocaAY = ay; trocaBX = b[t].x; trocaBY = b[t].y;
    b[0].x = b[t].x; b[0].y = b[t].y;
    b[t].x = ax; b[t].y = ay;
    trocaT = 40;
    abilCD[cur] = AB_COOL + 1 + ((RV_ON() && rvLearnAb == AB_TROCA) ? 1 : 0);   /* a recarga conta a partir da tacada que vem agora (o rival aprendeu: +1) */
    rvNotePower(AB_TROCA);
    abilArm = 0; ilOpen = 0; ilSel = 0;
    sprintf(tb, "TROCA COM A BOLA %d! MIRE DE AQUI", t); setmsg(tb);
    SFX(SFX_ABIL, 70);
}

static const char *abLabel(int ab)                    /* nome mostrado na tela (Grinch: poder sorteado; Coveiro: poder escolhido) */
{
    if (ab == AB_GRINCH) return grinchName();
    if (ab == AB_COVEIRO && graveOpen) return GV_NAME[graveSel];
    if (ab == AB_POLICIAL && copOpen) return CP_NAME[copSel];
    if (ab == AB_MARRETA && chOpen) return CH_NAME[chSel];
    if (ab == AB_CONSTRUTOR && conOpen) return CN_NAME[conSel];
    if (ab == AB_ILUSIONISTA && ilOpen) return IL_NAME[ilSel];
    return AB_NAME[ab];
}

#define CURSE_FAIL 35                                 /* % de chance da forca falhar sob a MALDICAO do mago */
static int lineTrue;                                  /* tacada com mira de rebote: a branca rebate igual a linha */
static void shoot(float p)
{
    int cursedNow = curse[cur];                       /* MALDICAO do mago: vale so para esta tacada */
    curse[cur] = 0;
    tmSnap = 0; tmArmed = 0;
    if (abilArm && curAb() == AB_TEMPO) {             /* guarda a mesa antes da tacada */
        memcpy(tmB, b, sizeof(b)); tmGrp[0] = grp[0]; tmGrp[1] = grp[1];
        tmSnap = 1; tmArmed = 1;
    }
    float ch = isBot() ? 1.0f : chalk[cur], a = ang, pm = 1.0f;
    int hk = hackOn;                                  /* HACK: tacada certeira, sem desvio de giz */
    memset(pocketed, 0, sizeof(pocketed));
    firstHit = -1;
    gAtStart = grp[cur];
    startOwnLeft = gAtStart >= 0 ? countGroup(gAtStart) : 99;
    hitX = b[0].x; hitY = b[0].y; hitCue = curCue();
    lineTrue = !isBot() && (hk || hitCue == CUE_SNIPER || hitCue == CUE_SECRETO || CUES[hitCue].aim >= 100);
    if (!isBot()) {                                   /* giz: ponta sem giz escorrega e a tacada sai torta */
        float miss = hk ? 0.0f : (1.0f - ch) * 0.045f, dev = ((int)(rnd() % 2001) - 1000) / 1000.0f;
        if (hk) { }
        else if (ch < 0.25f && (fabsf(spinSel) > 0.6f || fabsf(spinV) > 0.6f || jumpArm)) { miss *= 2.0f; pm = 0.9f; setmsg("ESCORREGOU! PASSE GIZ NO TACO"); }
        else if (ch < 0.25f) setmsg("POUCO GIZ! PASSE GIZ NO TACO");
        a += dev * miss;
        chalk[cur] -= 0.035f + 0.03f * fabsf(spinSel) + 0.02f * fabsf(spinV) + (jumpArm ? 0.03f : 0.0f);   /* gasta devagar: ~28 tacadas normais */
        if (chalk[cur] < 0.0f) chalk[cur] = 0.0f;
    }
    if (RV_ON()) { rvShots++; if (p >= 0.9f) rvBrute++; if (breakShot && p >= 0.88f) rvHardBreaks++; }   /* RIVAL: anota os seus habitos */
    if (breakShot) {                                  /* quebra: ninguem acerta o triangulo sempre no mesmo ponto nem com a mesma forca */
        if (RV_ON() && rvBreakL) p *= 0.92f;          /* RIVAL: aprendeu a segurar a sua quebra */
        a += rndSym() * 0.010f;                       /* ~0,6 grau de desvio */
        p *= 1.0f - rnd01() * 0.04f;                  /* 96% a 100% da forca marcada */
    }
    if (cursedNow && !isBot() && (int)(rnd() % 100) < CURSE_FAIL) {   /* MALDICAO: a forca falha (marcou 100, sai 10) */
        p *= 0.10f; setmsg("MALDICAO! A FORCA FALHOU");
    }
    if (chiqOn && cur != chiqOwner) p *= CHIQ_POW;    /* CHIQUITOLINA: o adversario do Chapolin bate mais fraco */
    b[0].vx = cosf(a) * p * MAXV * cuePowMul(hitCue) * pm;
    b[0].vy = sinf(a) * p * MAXV * cuePowMul(hitCue) * pm;
    SFX(SFX_HIT, 35 + (int)(p * 65.0f));                 /* toc do taco na bola */
    { float se = fabsf(spinSel) > fabsf(spinV) ? fabsf(spinSel) : fabsf(spinV); if (se > 0.2f) SFX(SFX_SPIN, 35 + (int)(se * 45.0f)); }   /* tacada com efeito: "zip" do giro */
    spinCur = spinSel * (0.8f + 0.2f * ch); spinK = cueSpinK(hitCue); spinSel = 0;
    spinVCur = spinV * (0.8f + 0.2f * ch); spinVK = cueVSpin(hitCue); spinV = 0;
    if (abilCD[cur] > 0) abilCD[cur]--;
    abilKind = AB_NONE; abilT = 0; fricMul = 1.0f; pockMul = 1.0f; abilForgive = 0; hackOn = 0; grinchOn = 0; abilExtra = 0; rastT = -1;
    graveOn = 0; buryBall = 0; buryT = 0; ghostBall = 0;
    bloodShot = (vampOn(cur) && blood[cur] >= BLOOD_MAX) || (curCue() == CUE_SECRETO);
    if (bloodShot) {                                     /* VAMPIRO: SEDE DE SANGUE */
        b[0].vx *= 1.5f; b[0].vy *= 1.5f;
        if (abilKind == AB_NONE) abilKind = AB_SUGAR;    /* a bola alvo curva suave para a cacapa */
        abilFx = 36; fxX = hitX; fxY = hitY;
        setmsg(curCue() == CUE_SECRETO ? "TACO SUPER SECRETO!" : "SEDE DE SANGUE! TACADA MAIS FORTE");
    }
    if (hk && abilKind == AB_NONE) abilKind = AB_SUGAR;   /* HACK: depois da batida a bola alvo ainda curva para a cacapa (tacada certeira) */
    if (abilArm && curAb() != AB_NONE) {                 /* habilidade do taco de personagem */
        abilKind = curAb(); abilCD[cur] = AB_COOL; abilFx = 36; fxX = hitX; fxY = hitY;
        if (abilKind == AB_GRINCH) {                      /* vira o poder que ja estava sorteado e mostrado na tela */
            char tb[64];
            grinchEnsure(); abilKind = grinchPend; grinchOn = 1;
            sprintf(tb, "GRINCH USOU: %s!", GR_NAME[abilKind == AB_SUGAR ? 0 : 1]); setmsg(tb);
        }
        if (abilKind == AB_COVEIRO) {                     /* vira o poder escolhido */
            char tb[64];
            abilKind = GV_KIND[graveSel]; graveOn = 1;
            if (graveSel == 0) abilCD[cur] = ENTERRO_RECARGA;      /* NERF: o enterro demora mais para recarregar */
            sprintf(tb, "COVEIRO USOU: %s!", GV_NAME[graveSel]); setmsg(tb);
        }
        if (abilKind == AB_POLICIAL) {                    /* vira o poder escolhido */
            char tb[64];
            abilKind = CP_KIND[copSel];
            sprintf(tb, "POLICIAL USOU: %s!", CP_NAME[copSel]); setmsg(tb);
        }
        if (abilKind == AB_CONSTRUTOR) {                  /* vira o poder escolhido */
            char tb[64];
            abilKind = CN_KIND[conSel];
            sprintf(tb, "CONSTRUTOR USOU: %s!", CN_NAME[conSel]); setmsg(tb);
        }
        if (abilKind == AB_ILUSIONISTA) {                 /* vira o poder escolhido */
            char tb[64];
            abilKind = IL_KIND[ilSel];
            sprintf(tb, "ILUSIONISTA USOU: %s!", IL_NAME[ilSel]); setmsg(tb);
        }
        if (runHas(RC_RECARGA) && cur == 0 && abilCD[cur] > 1) abilCD[cur]--;      /* SINUCA RUN: RECARGA RAPIDA */
        if (abilKind == AB_MARRETA) {                     /* CHAPOLIN: vira o poder escolhido */
            char tb[64];
            abilKind = CH_KIND[chSel];
            sprintf(tb, "CHAPOLIN USOU: %s!", CH_NAME[chSel]); setmsg(tb);
        }
        switch (abilKind) {
        case AB_COVA:     { int q; memset(graveIn, 0, sizeof(graveIn)); for (q = 1; q < 16; q++) { graveOX[q] = b[q].x; graveOY[q] = b[q].y; } fxX = TCX; fxY = TCY; } break;
        case AB_RESSUS:   { int id = graveFindRevive(); if (id > 0) { respot(id, TCX, TCY); ghostBall = id; fxX = b[id].x; fxY = b[id].y; } } break;   /* a ressuscitada e um fantasma: sem fisica ate o fim desta jogada */
        case AB_PRENDER:  if (copTgt > 0 && b[copTgt].in) { lockBall = copTgt; lockOwner = cur; lockX = b[copTgt].x; lockY = b[copTgt].y; fxX = lockX; fxY = lockY; } break;   /* POLICIAL: prende a bola */
        case AB_CORNETA:  if (copTgt > 0 && b[copTgt].in && cornCand(copTgt)) { cornBall = copTgt; cornOwner = cur; cornX = b[copTgt].x; cornY = b[copTgt].y; fxX = cornX; fxY = cornY; }
                          else { abilCD[cur] = 0; abilKind = AB_NONE; setmsg("CORNETA: NENHUMA BOLA VALIDA"); } break;   /* CHAPOLIN: paralisa a bola por 1 rodada */
        case AB_CHIQUI:   chiqOn = 1; chiqOwner = cur; fxX = TCX; fxY = TCY; break;                                   /* CHAPOLIN: bolas do adversario menores e lentas */
        case AB_BIONICA:  b[0].vx *= BION_VEL; b[0].vy *= BION_VEL; fricMul = BION_FRIC; break;                        /* CHAPOLIN: tudo mais rapido, demora para parar */
        case AB_PAREDE:   if (copTgt > 0 && b[copTgt].in) { blkWallPos(copTgt, blkX, blkY); blkN = BLK_MAX; blkOwner = cur; blkSettle(); fxX = blkX[1]; fxY = blkY[1]; }
                          else { abilCD[cur] = 0; abilKind = AB_NONE; setmsg("PAREDE: NENHUMA BOLA VALIDA"); } break;   /* CONSTRUTOR: 3 blocos na frente da cacapa da bola alvo */
        case AB_ENTULHO:  blkRubble(); blkOwner = cur; blkSettle(); fxX = TCX; fxY = TCY; break;                      /* CONSTRUTOR: 3 blocos soltos na mesa */
        case AB_TROCA:    abilCD[cur] = 0; abilKind = AB_NONE; break;                                                  /* ILUSIONISTA: a TROCA ja foi feita na mira (X) */
        case AB_CARTOLA:  if (copTgt > 0 && hatCand(copTgt)) {                                                         /* ILUSIONISTA: a bola some e volta na jogada do adversario */
                              hatBall = copTgt; hatOwner = cur; fxX = b[hatBall].x; fxY = b[hatBall].y;
                              b[hatBall].in = 0; b[hatBall].vx = b[hatBall].vy = 0.0f; fallT[hatBall] = 0; pocketed[hatBall] = 0;
                          } else { abilCD[cur] = 0; abilKind = AB_NONE; setmsg("CARTOLA: NENHUMA BOLA VALIDA"); } break;
        case AB_CORINGA:  abilForgive = 4; abilExtra = 0; break;                                                         /* ILUSIONISTA: falta ou suicidio perdoado */
        case AB_SIRENE:   sirenT[1 - cur] = 1; fxX = TCX; fxY = TCY; break;                                                                        /* POLICIAL: o adversario joga sem linha guia */
        case AB_TIRO:     b[0].vx *= 1.5f; b[0].vy *= 1.5f; spinCur = 0.0f; spinVCur = 0.0f; jumpArm = 0; break;
        case AB_CORTE:    b[0].vx *= 1.2f; b[0].vy *= 1.2f; break;
        case AB_MARE:     spinK *= 2.6f; if (fabsf(spinCur) < 0.3f) spinCur = spinCur < 0.0f ? -0.8f : 0.8f; break;
        case AB_CONGELAR: fricMul = 0.22f; break;
        case AB_CHAMINE:  pockMul = 1.45f; break;
        case AB_MAREALTA: marePush(); break;                /* POSEIDON: onda empurra as bolas para as cacapas */
        case AB_IMA:      imaPull(); break;                 /* ROBO: puxa as suas bolas para as cacapas */
        case AB_MALDICAO: curse[1 - cur] = 1; break;        /* MAGO: amaldicoa a proxima tacada do adversario */
        case AB_VIDAS:    abilExtra = 1; abilForgive = 4; break;   /* GATO: nao perde a vez (joga de novo) e a falta / suicidio e perdoado */
        case AB_BAGUNCA:  bagunca(); break;                 /* CHAMINE: cacapas bem maiores nesta tacada */
        default: break;
        }
    }
    if (abilArm && abilKind != AB_NONE) {              /* RIVAL: anota o poder e, se ja aprendeu, deixa a recarga maior */
        rvNotePower(abilKind);
        if (RV_ON() && rvLearnAb == abilKind && abilCD[cur] > 0) abilCD[cur]++;
    }
    if (runOn && runBoss == 3 && fricMul > 0.45f) fricMul = 0.45f;     /* CHEFE O MAGO GELADO */
    if (runOn && cur == 0) {                          /* SINUCA RUN: cartas passivas */
        if (runHas(RC_GORDA) && pockMul < 1.2f) pockMul = 1.2f;
        if (runHas(RC_GIZ)) chalk[0] = 1.0f;
    }
    abilArm = 0; graveOpen = 0; copOpen = 0; chOpen = 0; conOpen = 0; ilOpen = 0; grinchPend = 0;                        /* GRINCH: usando ou nao, o proximo poder e sorteado de novo */
    if (jumpArm && !isBot()) {                        /* pulo: a branca sobe e passa por cima das outras bolas */
        b[0].vz = (150.0f + 90.0f * p) * cueJumpMul(hitCue);
        b[0].z = 0.01f; b[0].vx *= 0.9f; b[0].vy *= 0.9f;
    }
    jumpArm = 0;
    breakShot = 0; pwr = 0; charging = 0; follow = FOLLOWN; repReset(); repRecord(); state = S_ROLL;   /* quadro 0 do replay = mesa no instante da tacada */
}

/* menu de tacos (SELECT) */
static void openCueMenu(void)
{
    if (runOn) { setmsg("SINUCA RUN: O TACO VEM DAS CARTAS"); return; }
    if (onlyClassic) { setmsg("SO TACO PADRAO NESTA PARTIDA"); return; }
    cueMenuSel = cueSel[cur]; cueRet = state; charging = 0; state = S_CUES;
}

/* o taco vai para tras com a forca e e disparado para a bola */
static void startStrike(float p)
{
    strikePwr = p; strikeD0 = BALL_R + 4 + pwr * 70; strikeK = 0;
    callShotPk = eightCall() ? (callPk >= 0 ? callPk : eightBestPocket()) : -1;   /* MESTRE: cacapa cantada para a bola 8 */
    pk8 = -1;
    callPk = -1; callManual = 0; callAnn = 0;                                     /* a escolha vale so para esta tacada */
    charging = 0; state = S_STRIKE;
}

static float cushionE(float v)
{
    float e = 0.88f - 0.00018f * fabsf(v);      /* mais rapido = perde mais energia */
    return e < 0.62f ? 0.62f : e;
}

/* quina da cacapa: mantem a bola dentro da largura do buraco e rebate (alongX: 1 = trava o x, 0 = trava o y) */
static void jawHit(Ball *q, int alongX, float pc, float rr)
{
    if (alongX) {
        float sg = q->x > pc ? 1.0f : -1.0f;
        q->x = pc + sg * (rr - 0.05f);
        if (q->vx * sg > 0.0f) q->vx = -q->vx * 0.6f;
    } else {
        float sg = q->y > pc ? 1.0f : -1.0f;
        q->y = pc + sg * (rr - 0.05f);
        if (q->vy * sg > 0.0f) q->vy = -q->vy * 0.6f;
    }
}

/* BORDAS DAS CACAPAS (fisica): a ponta de cada tabela e uma quina redonda fixa. A bola que roça a quina rebate com o angulo certo
   (para dentro da cacapa ou de volta para a mesa) em vez de passar reto; bola bem na boca entra, bola na beirada "bate na trave".
   KN_R = raio da quina (maior = quina mais gorda, cacapa mais dificil); KN_E = quique (1.0 = sem perda); KN_FT = atrito de lado */
#define PK_TIP 18.0f                                    /* onde a ponta da tabela dos cantos termina (desenho E fisica usam o mesmo valor; era 13; 18 = boca fechada; maior = mais aberto (22 e 30 ficaram abertos demais)) */
#define KN_ON 1
#define KN_R  1.0f
#define KN_E  0.62f
#define KN_FT 0.97f
static int knuckleHit(Ball *q, float kx, float ky)       /* devolve a velocidade do impacto (0 = nao bateu) */
{
    float dx = q->x - kx, dy = q->y - ky, d2 = dx*dx + dy*dy, rr = BALL_R + KN_R, d, nx, ny, vn, tx, ty;
    if (d2 >= rr*rr || d2 < 0.0001f) return 0;
    d = sqrtf(d2); nx = dx / d; ny = dy / d;
    q->x = kx + nx * rr; q->y = ky + ny * rr;               /* tira a bola de dentro da quina */
    vn = q->vx * nx + q->vy * ny;
    if (vn >= 0.0f) return 0;                               /* ja esta saindo: so reposiciona */
    tx = q->vx - vn * nx; ty = q->vy - vn * ny;             /* parte que desliza pela quina */
    q->vx = tx * KN_FT - vn * KN_E * nx;
    q->vy = ty * KN_FT - vn * KN_E * ny;
    return (int)(-vn);
}

static int pocketKnuckles(Ball *q)                       /* testa as 12 quinas (2 por cacapa); devolve o maior impacto */
{
    float cm = PRC[1] * tabPock(), ce = PK_TIP;             /* ce/cm = onde a ponta da tabela termina (igual ao desenho: cushH / cushV) */
    float kx[12] = { TX0 + ce, TX0, TX1 - ce, TX1, TX0 + ce, TX0, TX1 - ce, TX1, TCX - cm, TCX + cm, TCX - cm, TCX + cm };
    float ky[12] = { TY0, TY0 + ce, TY0, TY0 + ce, TY1, TY1 - ce, TY1, TY1 - ce, TY0, TY0, TY1, TY1 };
    int k, hit = 0, h;
    for (k = 0; k < 12; k++) { h = knuckleHit(q, kx[k], ky[k]); if (h > hit) hit = h; }
    return hit;
}

/* habilidade acionada na primeira bola que a branca toca */
static void abilOnFirstHit(int j)
{
    int k;
    if (abilKind == AB_SUGAR) abilT = 600;
    else if (abilKind == AB_ENTERRO) {                /* COVEIRO: a pa enterra a bola alvo na cacapa mais proxima (NERF: so se estiver perto dela) */
        int ok = 1;
        float bd = 1e9f; int pp, bpp = 0;
#if ENTERRO_SO_ULTIMA
        ok = grp[cur] >= 0 && grp[cur] < 2 && ballGroup(j) == grp[cur] && countGroup(grp[cur]) == 1;
#endif
        {   /* NERF: escolhe a cacapa mais alinhada com o rumo da bola (nao a mais perto); sem nenhuma na frente, o poder falha */
            float vsp = sqrtf(b[j].vx * b[j].vx + b[j].vy * b[j].vy), bcs = -2.0f;
            for (pp = 0; pp < 6; pp++) {
                float ddx = PX[pp] - b[j].x, ddy = PY[pp] - b[j].y, dl2 = sqrtf(ddx * ddx + ddy * ddy), cs = 1.0f;
                if (dl2 < 1.0f) continue;
                if (vsp > 1.0f) cs = (ddx * b[j].vx + ddy * b[j].vy) / (dl2 * vsp);
                if (cs > bcs) { bcs = cs; bpp = pp; bd = dl2 * dl2; }
            }
            if (bcs < ENTERRO_COS) ok = 0;
        }
        if (LOCKED(j)) { ok = 0; setmsg("BOLA PRESA: O ENTERRO NAO FUNCIONA"); }
        else if (IS8(j) && !(grp[cur] >= 0 && grp[cur] < 2 && countGroup(grp[cur]) == 0)) { ok = 0; setmsg("ENTERRO NAO FUNCIONA NA BOLA 8 AINDA"); }   /* nao enterra a 8 antes da hora (seria derrota) */
        else if (bd > ENTERRO_ALCANCE * ENTERRO_ALCANCE) { ok = 0; setmsg("ENTERRO: A BOLA ESTA LONGE DA CACAPA"); }
        else if (!ok) setmsg("ENTERRO: SEM CACAPA NA FRENTE DA BOLA");
        if (ok) {
            float sp = sqrtf(b[j].vx * b[j].vx + b[j].vy * b[j].vy), pdx = PX[bpp] - b[j].x, pdy = PY[bpp] - b[j].y, pdl = sqrtf(pdx * pdx + pdy * pdy);
            buryP = bpp; buryBall = j; buryT = ENTERRO_TEMPO; abilFx = 36; fxX = b[j].x; fxY = b[j].y;
            if (sp > 1.0f && pdl > 1.0f) {                /* puxa so uma parte: mistura a direcao da bola com a direcao da cacapa */
                float nx2 = b[j].vx / sp * (1.0f - ENTERRO_PUXAO) + pdx / pdl * ENTERRO_PUXAO, ny2 = b[j].vy / sp * (1.0f - ENTERRO_PUXAO) + pdy / pdl * ENTERRO_PUXAO;
                float nl = sqrtf(nx2 * nx2 + ny2 * ny2);
                if (nl > 0.01f) { b[j].vx = nx2 / nl * sp; b[j].vy = ny2 / nl * sp; }
            }
        } else abilCD[cur] = 0;                       /* nao funcionou: devolve a recarga */
    }
    else if (abilKind == AB_CORTE) { b[0].vx = b[0].vy = 0; abilFx = 36; fxX = b[0].x; fxY = b[0].y; }
    else if (abilKind == AB_FOGO) {
        for (k = 1; k < 16; k++) {
            float dx, dy, d;
            if (k == j || !b[k].in) continue;
            dx = b[k].x - b[j].x; dy = b[k].y - b[j].y; d = sqrtf(dx * dx + dy * dy);
            if (d > 0.5f && d < 100.0f) { float f = 210.0f * (1.0f - d / 120.0f); b[k].vx += dx / d * f; b[k].vy += dy / d * f; }
        }
        abilFx = 36; fxX = b[j].x; fxY = b[j].y;
    }
}

static float normAng(float a);

static int stepPhysics(float dt)
{
    int i, j, p, moving = 0;
    float tpk = tabPock();
    if (cornBall > 0 && b[cornBall].in) {              /* CHAPOLIN: a bola paralisada nao se mexe de jeito nenhum durante a rodada */
        b[cornBall].x = cornX; b[cornBall].y = cornY; b[cornBall].vx = b[cornBall].vy = 0.0f; b[cornBall].vz = 0.0f; b[cornBall].z = 0.0f;
    }
    if (lockBall > 0 && b[lockBall].in) {              /* POLICIAL: a bola presa nao se mexe de jeito nenhum (nenhum poder a move) */
        b[lockBall].x = lockX; b[lockBall].y = lockY; b[lockBall].vx = b[lockBall].vy = 0.0f; b[lockBall].vz = 0.0f; b[lockBall].z = 0.0f;
    }
    if (abilKind == AB_SUGAR && abilT > 0 && firstHit > 0 && b[firstHit].in && b[firstHit].z <= 0.0f) {   /* vampiro/grinch: a bola alvo CURVA suave para a cacapa que ja esta mirando (nao e mais um ima) */
        Ball *q = &b[firstHit];
        float sp = sqrtf(q->vx * q->vx + q->vy * q->vy);
        if (sp > 25.0f) {
            float ux = q->vx / sp, uy = q->vy / sp, bc = bloodShot ? 0.25f : 0.55f;
            int bp = -1;
            for (p = 0; p < 6; p++) {                    /* so ajuda cacapas mais ou menos a frente (ate ~57 graus) */
                float ddx = PX[p] - q->x, ddy = PY[p] - q->y, dl = sqrtf(ddx * ddx + ddy * ddy), cs;
                if (dl < 1.0f) continue;
                cs = (ddx * ux + ddy * uy) / dl;
                if (cs > bc) { bc = cs; bp = p; }
            }
            if (bp >= 0) {                               /* gira a direcao aos poucos, sem dar velocidade extra */
                float da = normAng(atan2f(PY[bp] - q->y, PX[bp] - q->x) - atan2f(uy, ux)), mx = (bloodShot ? 3.6f : 2.0f) * dt, c, sn;
                if (da > mx) da = mx; else if (da < -mx) da = -mx;
                c = cosf(da); sn = sinf(da);
                q->vx = (ux * c - uy * sn) * sp; q->vy = (ux * sn + uy * c) * sp;
            }
        }
        abilT--;
    }
    if (abilKind == AB_ENTERRO && buryT > 0 && buryBall > 0 && b[buryBall].in && b[buryBall].z <= 0.0f) {   /* coveiro: a bola enterrada vai reto para a cacapa */
        Ball *q = &b[buryBall];
        float ddx = PX[buryP] - q->x, ddy = PY[buryP] - q->y, dl = sqrtf(ddx * ddx + ddy * ddy), sp = sqrtf(q->vx * q->vx + q->vy * q->vy);
        if (dl > 1.0f && sp > 12.0f) {                    /* guia a bola para a cacapa: gira rapido e mantem velocidade para chegar la */
            float ux = q->vx / sp, uy = q->vy / sp, da = normAng(atan2f(ddy, ddx) - atan2f(uy, ux)), mx = ENTERRO_GIRO * dt, c, sn, ns = sp;
            if (da > mx) da = mx; else if (da < -mx) da = -mx;
            c = cosf(da); sn = sinf(da);
            q->vx = (ux * c - uy * sn) * ns; q->vy = (ux * sn + uy * c) * ns;
        }
        buryT--;
    }
    if (abilKind == AB_RASTREIO && firstHit < 0 && b[0].in && b[0].z <= 0.0f) {   /* alien: a branca persegue a bola certa mais perto da mira */
        float sp = sqrtf(b[0].vx * b[0].vx + b[0].vy * b[0].vy);
        if (sp > 30.0f) {
            float ux = b[0].vx / sp, uy = b[0].vy / sp, bd = 1e9f;
            int k;
            if (rastT > 0 && !b[rastT].in) rastT = -1;
            if (rastT < 0) {
                for (k = 1; k < 16; k++) {
                    float dx, dy, d;
                    if (!b[k].in || !ownBall(k)) continue;
                    dx = b[k].x - b[0].x; dy = b[k].y - b[0].y; d = sqrtf(dx * dx + dy * dy);
                    if (d < 1.0f || (dx * ux + dy * uy) / d < 0.5f) continue;     /* so as bolas mais ou menos a frente */
                    if (d < bd) { bd = d; rastT = k; }
                }
            }
            if (rastT > 0) {
                float da = normAng(atan2f(b[rastT].y - b[0].y, b[rastT].x - b[0].x) - atan2f(uy, ux)), mx = 2.6f * dt, c, sn;
                if (da > mx) da = mx; else if (da < -mx) da = -mx;
                c = cosf(da); sn = sinf(da);
                b[0].vx = (ux * c - uy * sn) * sp; b[0].vy = (ux * sn + uy * c) * sp;
            }
        }
    }
    for (i = 0; i < 16; i++) {
        int inMouth = 0, air, wl = 0;
        float mdx = 0.0f, mdy = 0.0f, mpr = 0.0f, mpx = 0.0f, mpy = 0.0f;
        if (!b[i].in) continue;
        if (LOCKED(i)) { b[i].vx = b[i].vy = 0.0f; continue; }     /* presa / paralisada: sem movimento, sem cacapa */
        if (b[i].z > 0.0f) {                       /* pulo: sobe e desce sem atrito */
            b[i].vz -= JUMP_G * dt; b[i].z += b[i].vz * dt;
            if (b[i].z <= 0.0f) {
                b[i].z = 0.0f;
                if (b[i].vz < -45.0f) {            /* quica de leve ao cair */
                    b[i].vz = -b[i].vz * 0.38f; b[i].vx *= 0.92f; b[i].vy *= 0.92f; b[i].z = 0.001f;
                } else b[i].vz = 0.0f;
            }
        }
        air = b[i].z > 3.0f;
        if (i == 0 && spinCur != 0.0f && b[0].z <= 0.0f) {          /* efeito: a trajetoria curva */
            float a = spinCur * spinK * dt, c = cosf(a), sn = sinf(a);
            float ovx = b[0].vx, ovy = b[0].vy;
            b[0].vx = ovx * c - ovy * sn; b[0].vy = ovx * sn + ovy * c;
            spinCur *= 1.0f - 1.1f * dt;
        }
        b[i].x += b[i].vx * dt; b[i].y += b[i].vy * dt;
        for (p = 0; p < 6; p++) {
            float dx = b[i].x - PX[p], dy = b[i].y - PY[p], d2 = dx*dx + dy*dy, prc = PRC[p] * pockMul * tpk * ((p == rvBlindPk && cur == 0 && mode == 0 && !training) ? 0.85f : 1.0f), mouth = prc + BALL_R;
            if (!air && d2 < prc*prc) {
                fallT[i] = FALLN; fallP[i] = p; fallX[i] = b[i].x; fallY[i] = b[i].y; fallVX[i] = b[i].vx; fallVY[i] = b[i].vy;
                b[i].in = 0; b[i].vx = b[i].vy = 0; b[i].z = b[i].vz = 0; pocketed[i] = 1; if (i == 8) pk8 = p; if (i > 0 && RV_ON()) { rvPock[p]++; rvPots++; } SFX(SFX_POCKET, 90); if (!sfxMute) pfxBurst(shEq[SC_CACAPA], PX[p], PY[p]); break;
            }
            if (d2 < mouth*mouth) {                       /* na boca da cacapa: a tabela abre, a bola pode entrar */
                float d = sqrtf(d2), toward = -(b[i].vx * dx + b[i].vy * dy);
                inMouth = 1; mdx = fabsf(dx); mdy = fabsf(dy); mpr = prc; mpx = PX[p]; mpy = PY[p];
                if (d > 0.001f && toward > 0.0f && POCK_PULL > 0.0f) {   /* so ajuda quem vai em direcao ao buraco */
                    b[i].vx -= dx / d * POCK_PULL * dt;
                    b[i].vy -= dy / d * POCK_PULL * dt;
                }
            }
        }
        if (b[i].in && i > 0 && abilKind == AB_COVA && !air) {       /* coveiro: a cova e uma cacapa extra no meio da mesa; a bola que cai conta como encacapada */
            float gdx = b[i].x - TCX, gdy = b[i].y - TCY;
            if (gdx * gdx + gdy * gdy < GRAVE_R * GRAVE_R) {
                pocketed[i] = 1; fallT[i] = FALLN; fallP[i] = 6; fallX[i] = b[i].x; fallY[i] = b[i].y; fallVX[i] = b[i].vx; fallVY[i] = b[i].vy;
                b[i].in = 0; b[i].vx = b[i].vy = 0; b[i].z = b[i].vz = 0; SFX(SFX_POCKET, 60);
            }
        }
        if (!b[i].in) continue;
        /* a tabela so abre na largura do buraco. Fora dela a bola bate na tabela; se ela ja entrou
           fundo na boca e tenta sair pelo lado, bate na "quina" (jaw) em vez de ser jogada de volta */
        if (b[i].x < TX0+BALL_R && !(inMouth && mdy < mpr)) {
            if (inMouth && TX0+BALL_R - b[i].x > 2.0f) jawHit(&b[i], 0, mpy, mpr);
            else { b[i].x = TX0+BALL_R; if (b[i].vx < 0) { float e = cushionE(b[i].vx); wl = 1; b[i].vx = -b[i].vx * e; b[i].vy *= (i == 0 && lineTrue && firstHit < 0 && spinCur == 0.0f) ? e : 0.985f; } }
        }
        if (b[i].x > TX1-BALL_R && !(inMouth && mdy < mpr)) {
            if (inMouth && b[i].x - (TX1-BALL_R) > 2.0f) jawHit(&b[i], 0, mpy, mpr);
            else { b[i].x = TX1-BALL_R; if (b[i].vx > 0) { float e = cushionE(b[i].vx); wl = 1; b[i].vx = -b[i].vx * e; b[i].vy *= (i == 0 && lineTrue && firstHit < 0 && spinCur == 0.0f) ? e : 0.985f; } }
        }
        if (b[i].y < TY0+BALL_R && !(inMouth && mdx < mpr)) {
            if (inMouth && TY0+BALL_R - b[i].y > 2.0f) jawHit(&b[i], 1, mpx, mpr);
            else { b[i].y = TY0+BALL_R; if (b[i].vy < 0) { float e = cushionE(b[i].vy); wl = 1; b[i].vy = -b[i].vy * e; b[i].vx *= (i == 0 && lineTrue && firstHit < 0 && spinCur == 0.0f) ? e : 0.985f; } }
        }
        if (b[i].y > TY1-BALL_R && !(inMouth && mdx < mpr)) {
            if (inMouth && b[i].y - (TY1-BALL_R) > 2.0f) jawHit(&b[i], 1, mpx, mpr);
            else { b[i].y = TY1-BALL_R; if (b[i].vy > 0) { float e = cushionE(b[i].vy); wl = 1; b[i].vy = -b[i].vy * e; b[i].vx *= (i == 0 && lineTrue && firstHit < 0 && spinCur == 0.0f) ? e : 0.985f; } }
        }
        if (blkN > 0 && b[i].z <= 6.0f && i != ghostBall && !blkPass(i) && blkCollide(&b[i], ballRad(i), 1)) SFX(SFX_CUSHION, 40);   /* CONSTRUTOR: os blocos sao duros */
#if KN_ON
        if (!air && pockMul <= 1.0f) {                    /* quinas das cacapas (CHAMINE abre as cacapas: ai nao tem quina) */
            int kh = pocketKnuckles(&b[i]);
            if (kh > 25) SFX(SFX_CUSHION, 20 + (int)(kh * 0.14f));
        }
#endif
        if (wl) {                                         /* som da tabela (mais forte quanto mais rapida a bola) */
            float cs = sqrtf(b[i].vx * b[i].vx + b[i].vy * b[i].vy);
            if (cs > 25.0f) SFX(SFX_CUSHION, 20 + (int)(cs * 0.14f));
        }
        if (wl && i == 0 && spinCur != 0.0f) {          /* efeito lateral muda o angulo do rebote na tabela */
            float kx = -b[0].vy, ky = b[0].vx;
            b[0].vx += kx * spinCur * 0.12f; b[0].vy += ky * spinCur * 0.12f;
            spinCur *= 0.55f;
        }
    }
    for (i = 0; i < 16; i++) {
        if (!b[i].in) continue;
        for (j = i + 1; j < 16; j++) {
            float dx, dy, d2, d, nx, ny, rv, ov, rs;
            if (!b[j].in) continue;
            if (b[i].z > JUMP_CLEAR || b[j].z > JUMP_CLEAR) continue;      /* pulando (branca ou bola do CHAPULIN): passa por cima das outras */
            if (ghostBall > 0 && (i == ghostBall || j == ghostBall)) continue;   /* RESSUSCITAR: a bola que voltou e um fantasma (sem fisica) */
            dx = b[j].x - b[i].x; dy = b[j].y - b[i].y; d2 = dx*dx + dy*dy;
            rs = ballRad(i) + ballRad(j);                  /* CHIQUITOLINA: bolas menores */
            if (d2 >= rs*rs || d2 < 0.0001f) continue;
            d = sqrtf(d2); nx = dx / d; ny = dy / d;
            if (LOCKED(i) || LOCKED(j)) {          /* POLICIAL / CHAPOLIN: a bola presa ou paralisada e como uma parede - quem bate nela rebate e ela nao cede */
                int mv = LOCKED(i) ? j : i, lk = LOCKED(i) ? i : j;
                float mnx = LOCKED(i) ? nx : -nx, mny = LOCKED(i) ? ny : -ny, vn;
                if (LOCKED(mv)) continue;
                b[mv].x = b[lk].x + mnx * rs; b[mv].y = b[lk].y + mny * rs;
                vn = b[mv].vx * mnx + b[mv].vy * mny;
                if (vn < 0.0f) {
                    if (-vn > 8.0f) SFX(SFX_BALL, 15 + (int)(-vn * 0.16f));
                    b[mv].vx -= 1.85f * vn * mnx; b[mv].vy -= 1.85f * vn * mny;
                    if (mv == 0 && firstHit < 0) { firstHit = lk; abilOnFirstHit(lk); }
                }
                continue;
            }
            ov = (rs - d) * 0.5f;
            b[i].x -= nx*ov; b[i].y -= ny*ov; b[j].x += nx*ov; b[j].y += ny*ov;
            rv = (b[i].vx - b[j].vx) * nx + (b[i].vy - b[j].vy) * ny;
            if (rv > 0) {
                float cvx = b[i].vx, cvy = b[i].vy;
                rv *= 0.98f;                      /* choque quase elastico */
                if (rv > 8.0f) SFX(SFX_BALL, 15 + (int)(rv * 0.16f));   /* clac */
                b[i].vx -= rv*nx; b[i].vy -= rv*ny;
                b[j].vx += rv*nx; b[j].vy += rv*ny;
                if (i == 0 && firstHit < 0) { firstHit = j; abilOnFirstHit(j); }
                if (i == 0 && spinVCur != 0.0f) {              /* rola (segue) ou puxa (volta) depois da batida */
                    float sp0 = sqrtf(cvx*cvx + cvy*cvy);
                    if (sp0 > 1.0f) {
                        float bst = spinVCur * spinVK * sp0;
                        b[0].vx += cvx / sp0 * bst; b[0].vy += cvy / sp0 * bst;
                    }
                    spinVCur = 0.0f;
                }
            }
        }
    }
    if (batOn) {                                         /* MORCEGOS: voam e as bolas batem neles */
        int k;
        for (k = 0; k < NBAT; k++) {
            if (!sfxMute) {                              /* na simulacao (hack) ficam parados e nao mudam o estado */
                batX[k] += batVX[k] * dt; batY[k] += batVY[k] * dt;
                if (batX[k] < TX0 + BATR) { batX[k] = TX0 + BATR; batVX[k] = fabsf(batVX[k]); }
                if (batX[k] > TX1 - BATR) { batX[k] = TX1 - BATR; batVX[k] = -fabsf(batVX[k]); }
                if (batY[k] < TY0 + BATR) { batY[k] = TY0 + BATR; batVY[k] = fabsf(batVY[k]); }
                if (batY[k] > TY1 - BATR) { batY[k] = TY1 - BATR; batVY[k] = -fabsf(batVY[k]); }
            }
            for (i = 0; i < 16; i++) {
                float dx, dy, d2, md, d, nx, ny, vn;
                if (!b[i].in) continue;
                if (i == 0 && b[0].z > 0.0f) continue;   /* a branca no ar passa por cima */
                if (b[i].z > 0.0f) continue;
                dx = b[i].x - batX[k]; dy = b[i].y - batY[k];
                md = BALL_R + BATR; d2 = dx * dx + dy * dy;
                if (d2 >= md * md) continue;
                d = sqrtf(d2); if (d < 0.001f) { dx = 1.0f; dy = 0.0f; d = 1.0f; }
                nx = dx / d; ny = dy / d;
                b[i].x += nx * (md - d); b[i].y += ny * (md - d);
                vn = (b[i].vx - batVX[k]) * nx + (b[i].vy - batVY[k]) * ny;
                if (vn < 0.0f) {
                    b[i].vx -= 1.8f * vn * nx; b[i].vy -= 1.8f * vn * ny;
                    if (!sfxMute) {
                        float vx0 = batVX[k], vy0 = batVY[k];
                        batVX[k] = vx0 + 0.5f * vn * nx; batVY[k] = vy0 + 0.5f * vn * ny;
                    }
                    SFX(SFX_BALL, 40);
                }
            }
            if (!sfxMute) {                              /* mantem os morcegos voando */
                float s = sqrtf(batVX[k] * batVX[k] + batVY[k] * batVY[k]);
                if (s < 40.0f) { if (s < 1.0f) { batVX[k] = 60.0f; batVY[k] = 40.0f; } else { batVX[k] *= 40.0f / s; batVY[k] *= 40.0f / s; } }
                else if (s > 220.0f) { batVX[k] *= 220.0f / s; batVY[k] *= 220.0f / s; }
            }
        }
    }
    for (i = 0; i < 16; i++) {
        float sp, s2;
        if (!b[i].in) continue;
        if (b[i].z > 0.0f) { moving = 1; continue; }       /* no ar nao ha atrito */
        sp = sqrtf(b[i].vx*b[i].vx + b[i].vy*b[i].vy);
        if (sp < 9.0f) { b[i].vx = b[i].vy = 0; continue; }
        s2 = sp * (1.0f - FRIC_K * dt * fricMul) - FRIC_C * dt * fricMul;
        if (sp < 40.0f) s2 -= 30.0f * dt * fricMul;     /* freio suave no final */
        if (chiqBall(i)) s2 -= sp * CHIQ_DRAG * dt;      /* CHIQUITOLINA: as bolas do adversario perdem velocidade mais rapido */
        if (s2 < 0) s2 = 0;
        b[i].vx *= s2 / sp; b[i].vy *= s2 / sp;
        if (s2 > 0) moving = 1;
    }
    return moving;
}

static int validPlace(float x, float y)
{
    int i;
    if (x < TX0+BALL_R || x > TX1-BALL_R || y < TY0+BALL_R || y > TY1-BALL_R) return 0;
    for (i = 1; i < 16; i++) {
        float dx, dy;
        if (!b[i].in) continue;
        dx = b[i].x - x; dy = b[i].y - y;
        if (dx*dx + dy*dy < (2*BALL_R+1)*(2*BALL_R+1)) return 0;
    }
    if (batOn) {                                         /* nao posiciona em cima de um morcego */
        int k;
        for (k = 0; k < NBAT; k++) {
            float dx = batX[k] - x, dy = batY[k] - y;
            if (dx*dx + dy*dy < (BALL_R+BATR+1)*(BALL_R+BATR+1)) return 0;
        }
    }
    return 1;
}

/* MORCEGOS: nascem em lugares livres, longe das bolas */
static void spawnBats(void)
{
    int k, tries;
    for (k = 0; k < NBAT; k++) {
        float x = (TX0 + TX1) * 0.5f, y = (TY0 + TY1) * 0.5f, a;
        for (tries = 0; tries < 200; tries++) {
            int i, ok = 1, j;
            x = TX0 + BATR + (rnd() % (int)(TX1 - TX0 - 2 * BATR));
            y = TY0 + BATR + (rnd() % (int)(TY1 - TY0 - 2 * BATR));
            for (i = 0; i < 16 && ok; i++) {
                float dx, dy;
                if (!b[i].in) continue;
                dx = b[i].x - x; dy = b[i].y - y;
                if (dx*dx + dy*dy < (BALL_R+BATR+14)*(BALL_R+BATR+14)) ok = 0;
            }
            for (j = 0; j < k && ok; j++) {
                float dx = batX[j] - x, dy = batY[j] - y;
                if (dx*dx + dy*dy < (2*BATR+6)*(2*BATR+6)) ok = 0;
            }
            if (ok) break;
        }
        batX[k] = x; batY[k] = y;
        a = (float)(rnd() % 628) / 100.0f;
        batVX[k] = cosf(a) * 80.0f; batVY[k] = sinf(a) * 80.0f;
    }
}

/* devolve uma bola a mesa num lugar livre (PRESENTE do Noel) */
static void respot(int id, float x, float y)
{
    int tries;
    b[id].in = 0; fallT[id] = 0; b[id].vx = b[id].vy = 0; b[id].z = b[id].vz = 0; pocketed[id] = 0;
    for (tries = 0; tries < 600; tries++) {
        int ok;
        if (tries > 0) {
            x = TX0 + BALL_R + (rnd() % (int)(TX1 - TX0 - 2 * BALL_R));
            y = TY0 + BALL_R + (rnd() % (int)(TY1 - TY0 - 2 * BALL_R));
        }
        ok = validPlace(x, y);
        if (ok && id != 0 && b[0].in) {
            float dx = b[0].x - x, dy = b[0].y - y;
            if (dx * dx + dy * dy < (2 * BALL_R + 1) * (2 * BALL_R + 1)) ok = 0;
        }
        if (ok) break;
    }
    b[id].x = x; b[id].y = y; b[id].in = 1;
}

static void seqConta(void);
static void endTurn(int foul, int ownPocket)
{
    if (!training && cur == 0 && !(tourney && tSeat)) { if (ownPocket && !foul) seqConta(); else seqNow = 0; }
    char buf[64];
    int forgiven = 0, saved = 0, keep = abilExtra, kept = 0;   /* keep: NOVA VIDA do gato */
    int spawnB = vampOn(cur) && bloodShot, shooter = cur;     /* MORCEGOS depois da SEDE DE SANGUE */
    abilExtra = 0;
    if (cur == 0) rvEval();                              /* RIVAL: o BOT aprende com a tacada */
    if (vampOn(cur)) {                                   /* VAMPIRO: barra de sangue */
        if (bloodShot) blood[cur] = 0;                   /* gastou a sede de sangue */
        else if (ownPocket && !foul) { if (blood[cur] < BLOOD_MAX) blood[cur]++; }
        /* errou: a barra NAO se perde, mantem os gomos */
    }
    bloodShot = 0;
    botTimer = 0; botPlanned = 0; botCue = 0;
    abilArm = 0; graveOpen = 0; copOpen = 0; chOpen = 0; conOpen = 0; ilOpen = 0; hackOn = 0;
    if (foul && FORGIVE_ON(abilForgive)) {               /* PRESENTE do Noel / NOVA VIDA do Gato: perdoa a falta */
        foul = 0; forgiven = 1;                          /* se encacapou uma bola sua, ainda joga de novo */
        if (!b[0].in) {
            int tries;
            b[0].in = 1; fallT[0] = 0; b[0].x = (gmode == GM_BR) ? TCX : HEADB; b[0].y = TCY;
            b[0].vx = b[0].vy = 0; b[0].z = b[0].vz = 0;
            for (tries = 0; tries < 500 && !validPlace(b[0].x, b[0].y); tries++) {
                b[0].x = TX0 + BALL_R + (rnd() % (int)(TX1 - TX0 - 2 * BALL_R));
                b[0].y = TY0 + BALL_R + (rnd() % (int)(TY1 - TY0 - 2 * BALL_R));
            }
        }
    } else if (abilForgive == 2) forgiven = 1;
    else if (abilForgive == 1) { abilCD[cur] = 0; saved = 1; }   /* PRESENTE armado e sem falta: nao gasta */
    abilForgive = 0;
    if (foul) {
        SFX(SFX_FOUL, 80);
        if (!b[0].in) { b[0].in = 1; fallT[0] = 0; b[0].x = (gmode == GM_BR) ? TCX : HEADB; b[0].y = TCY; }
        b[0].vx = b[0].vy = 0; b[0].z = b[0].vz = 0;
        cur = 1 - cur;
        state = S_PLACE;
        sprintf(buf, "FALTA! BOLA NA MAO - %s", pname(cur));
        setmsg(buf);
    } else {
        if (keep && ownPocket) { abilCD[cur] = 0; kept = 2; }     /* NOVA VIDA nao foi preciso: nao gasta */
        else if (keep) kept = 1;                                   /* NOVA VIDA: joga de novo */
        if (!ownPocket && !kept) cur = 1 - cur;
        state = S_AIM;
        sprintf(buf, kept == 1 ? "NOVA VIDA! %s JOGA DE NOVO" : (kept == 2 ? "NOVA VIDA GUARDADA! VEZ DE %s" :
                forgiven ? "FALTA PERDOADA! VEZ DE %s" : (saved ? "PRESENTE GUARDADO! VEZ DE %s" : "VEZ DE %s")), pname(cur));
        setmsg(buf);
    }
    if (spawnB) { batFor = 1 - shooter; batWait = 1; }   /* os morcegos chegam na proxima jogada do adversario */
    if (hatBall > 0 && cur != hatOwner) hatReturn();     /* ILUSIONISTA: a bola da CARTOLA volta no INICIO da jogada do adversario */
    if (runOn && runBoss == 1 && cur == 0 && state == S_AIM && hatBall <= 0) bossGhost();   /* CHEFE O FANTASMA */
}

