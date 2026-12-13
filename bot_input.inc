/* ---------- BOT ---------- */
static int pathClear(float x1, float y1, float x2, float y2, int ignore)
{
    int i;
    float dx = x2 - x1, dy = y2 - y1, l2 = dx*dx + dy*dy;
    for (i = 1; i < 16; i++) {
        float t, px, py, ex, ey;
        if (!b[i].in || i == ignore) continue;
        t = l2 > 0 ? ((b[i].x-x1)*dx + (b[i].y-y1)*dy) / l2 : 0;
        if (t < 0) t = 0;
        if (t > 1) t = 1;
        px = x1 + dx*t; py = y1 + dy*t;
        ex = b[i].x - px; ey = b[i].y - py;
        if (ex*ex + ey*ey < (2*BALL_R-1)*(2*BALL_R-1)) return 0;
    }
    return 1;
}

static float normAng(float a)
{
    while (a >  3.14159265f) a -= 6.2831853f;
    while (a < -3.14159265f) a += 6.2831853f;
    return a;
}

/* inicio da jogada: a mira ja aponta para uma bola sua (a mais reta/no meio da mesa, com caminho livre).
   Se houver bola do adversario (ou qualquer bola) no caminho de todas, a mira fica como estava */
static void autoAim(void)
{
    int t, best = -1;
    float bd = 1e9f;
    if (!b[0].in) return;
    for (t = 1; t < 16; t++) {
        float dx, dy, d;
        if (!b[t].in || LOCKED(t) || !ownBall(t)) continue;
        dx = b[t].x - b[0].x; dy = b[t].y - b[0].y; d = sqrtf(dx * dx + dy * dy);
        if (d < 2 * BALL_R) continue;
        d = fabsf(dy) / d + d * 0.00001f;                /* quanto mais reta (no meio), melhor; empate: a mais perto */
        if (d >= bd) continue;
        if (!pathClear(b[0].x, b[0].y, b[t].x, b[t].y, t)) continue;
        bd = d; best = t;
    }
    if (best > 0) {
        float tx = b[best].x, ty = b[best].y;
        if (gmode == GM_BR) {                            /* sinuca brasileira: as 2 bolas coladas da cabeceira ficam uma em cima da outra; a mira vai reta no meio das duas */
            int k, pr = -1;
            float pd2 = 1e9f;
            for (k = 1; k < 16; k++) {
                float dx, dy, d2;
                if (k == best || !b[k].in || LOCKED(k) || !ownBall(k)) continue;
                dx = b[k].x - b[best].x; dy = b[k].y - b[best].y; d2 = dx * dx + dy * dy;
                if (fabsf(dx) < 1.0f && d2 < (2 * BALL_R + 4) * (2 * BALL_R + 4) && d2 < pd2) { pd2 = d2; pr = k; }
            }
            if (pr > 0) { tx = (b[best].x + b[pr].x) * 0.5f; ty = (b[best].y + b[pr].y) * 0.5f; }
        }
        ang = atan2f(ty - b[0].y, tx - b[0].x);
    }
}

/* MESTRE: o bot escolhe o taco e o poder conforme a situacao da mesa
   (quebra: POTENCIA | tacada dificil: ENTERRO, PUXAO ou CHAMINE | sem tacada: NOVA VIDA | tacada facil: ALGEMAS, RESSUSCITAR, MALDICAO ou SIRENE) */
static void botKit(int found, int tgt, float dist, float cc)
{
    int ab = AB_NONE, k, p, r = (int)(rnd() % 100), hard;
    float nd = 1e9f;
    botCue = 0; abilArm = 0; graveOpen = 0; copOpen = 0; chOpen = 0; conOpen = 0; ilOpen = 0;
    if (!botMaster()) return;
    if (breakShot) { botCue = 1; return; }               /* quebra: taco de POTENCIA */
    if (abilCD[cur] > 0) return;
    hard = !found || dist > 380.0f || cc < 0.7f;
    k = copBest();                                       /* bola do jogador mais perto de uma cacapa */
    if (k > 0) for (p = 0; p < 6; p++) { float dx = b[k].x - PX[p], dy = b[k].y - PY[p], d = sqrtf(dx * dx + dy * dy); if (d < nd) nd = d; }
    if (found && hard) {
        ab = r < 45 ? AB_ENTERRO : (r < 75 ? AB_SUGAR : AB_CHAMINE);
        if (tgt <= 0) ab = AB_CHAMINE;
    } else if (!found) {
        ab = r < 40 ? AB_VIDAS : (r < 65 ? AB_ENTERRO : (k > 0 ? AB_PRENDER : AB_VIDAS));
    } else {
        if (graveFindRevive() >= 0 && r < 35) ab = AB_RESSUS;
        else if (k > 0 && nd < 110.0f && r < 75) ab = AB_PRENDER;
        else if (r < 88) ab = AB_MALDICAO;
        else ab = AB_SIRENE;
    }
    switch (ab) {
    case AB_ENTERRO:  botCue = 30; graveSel = 0; graveOpen = 1; break;
    case AB_RESSUS:   botCue = 30; graveSel = 2; graveOpen = 1; break;
    case AB_PRENDER:  botCue = 31; copSel = 0; copOpen = 1; copTgt = k; break;
    case AB_SIRENE:   botCue = 31; copSel = 1; copOpen = 1; break;
    case AB_SUGAR:    botCue = 14; break;
    case AB_CHAMINE:  botCue = 15; break;
    case AB_VIDAS:    botCue = 29; break;
    case AB_MALDICAO: botCue = 28; break;
    default: break;
    }
    if (ab != AB_NONE) {
        abilArm = 1;
        botPow *= cuePowMul(0) / cuePowMul(botCue);      /* o taco muda a forca: compensa para a tacada sair igual */
        if (botPow > 1.0f) botPow = 1.0f;
        setmsg("BOT TROCOU DE TACO E USOU UM PODER");
    }
}

static float speedForDist(float d);              /* definida mais abaixo (usa o atrito da mesa) */
static float botPowFix(float p)                   /* a heuristica do bot foi feita para a fisica antiga: converte para a mesma distancia na nova */
{
    const float h = OLD_FRIC_C / OLD_FRIC_K, vo = p * OLD_MAXV;
    float dOld = (vo - h * logf(1.0f + vo / h)) / OLD_FRIC_K;
    float np = speedForDist(dOld) / MAXV;
    return np > 1.0f ? 1.0f : np;
}

static void botPlan(void)
{
    int t, p, found = 0, gr = grp[cur], bt = 0, bpk = -1;
    float best = 1e9f, cx = b[0].x, cy = b[0].y, bdist = 0.0f, bcc = 1.0f;

    for (t = 1; t < 16; t++) {
        if (!b[t].in) continue;
        if (LOCKED(t)) continue;                  /* bola presa pelo policial: nao da para encacapar */
        if (IS8(t)) { if (!(gr >= 0 && countGroup(gr) == 0)) continue; }
        else if (gr >= 0 && ballGroup(t) != gr) continue;
        for (p = 0; p < 6; p++) {
            float tx = b[t].x, ty = b[t].y, dx = PX[p]-tx, dy = PY[p]-ty;
            float dl = sqrtf(dx*dx + dy*dy), gx, gy, ax, ay, al, cc, sc;
            dx /= dl; dy /= dl;
            gx = tx - dx*2*BALL_R; gy = ty - dy*2*BALL_R;
            if (gx < TX0+BALL_R || gx > TX1-BALL_R || gy < TY0+BALL_R || gy > TY1-BALL_R) continue;
            ax = gx - cx; ay = gy - cy; al = sqrtf(ax*ax + ay*ay);
            if (al < 1) continue;
            ax /= al; ay /= al;
            cc = ax*dx + ay*dy;
            if (cc < 0.35f) continue;
            if (!pathClear(cx, cy, gx, gy, t)) continue;
            if (!pathClear(tx, ty, PX[p], PY[p], t)) continue;
            sc = al + dl + (1.0f - cc) * (botLevel >= 3 ? 900.0f : 400.0f) * (botStyle() == ST_AGR ? 0.5f : (botStyle() == ST_DEF ? 1.6f : 1.0f));   /* profissional prefere tacadas retas; agressivo arrisca, defensivo so reto */
            if (sc < best) {
                best = sc; found = 1; bt = t; bdist = al + dl; bcc = cc; bpk = p;
                botAng = atan2f(gy - cy, gx - cx);
                botPow = (botLevel >= 3 ? 0.30f : 0.35f) + (al + dl) / (botLevel >= 3 ? 640.0f : 600.0f);
            }
        }
    }
    if ((int)(rnd() % 100) < (int)(BOT_MISS[botLevel] * (botStyle() == ST_PREC ? 0.5f : 1.0f)) + (botStyle() == ST_CAOS ? 8 : 0) + (botStyle() == ST_TRAP ? 3 : 0)) found = 0;   /* jogada ruim */
    if (!found) {
        float bd = 1e9f;
        for (t = 1; t < 16; t++) {
            float dx, dy, d;
            if (!b[t].in) continue;
            if (IS8(t) && !(gr >= 0 && countGroup(gr) == 0)) continue;
            if (gr >= 0 && !IS8(t) && ballGroup(t) != gr) continue;
            dx = b[t].x - cx; dy = b[t].y - cy; d = dx*dx + dy*dy;
            if (d < bd) { bd = d; botAng = atan2f(dy, dx); }
        }
        if (bd > 1e8f) botAng = atan2f(TCY - cy, FOOTX - cx);
        botPow = 0.65f;
    }
    botPow = botPowFix(botPow);
    if (botStyle() == ST_AGR) botPow += 0.15f; else if (botStyle() == ST_DEF) botPow -= 0.12f;
    botPow += (((int)(rnd() % 2001)) - 1000) / 1000.0f * (BOT_POWV[botLevel] + (botStyle() == ST_CAOS ? 0.12f : 0.0f));
    if (botPow < botPowFix(0.25f)) botPow = botPowFix(0.25f);
    if (breakShot) botPow = 1.0f;
    if (botPow > 1.0f) botPow = 1.0f;
    botAng += (((int)(rnd() % 2001)) - 1000) / 1000.0f * (BOT_ERR[botLevel] * (botStyle() == ST_PREC ? 0.4f : 1.0f) + (botStyle() == ST_CAOS ? 0.006f : (botStyle() == ST_AGR ? 0.003f : 0.0f)) + (curse[cur] ? 0.03f : 0.0f) + (sirenT[cur] ? 0.05f : 0.0f));   /* maldicao e sirene: o bot erra mais */
    if (eightCall()) {                                       /* MESTRE: o bot canta a cacapa da bola 8 (a da tacada que ele planejou) */
        callPk = (found && bt == 8 && bpk >= 0) ? bpk : eightBestPocket();
        { char cb[64]; sprintf(cb, "BOT CANTOU A CACAPA DA 8: %s", PK_NAME[callPk]); setmsg(cb); }
    }
    botKit(found, bt, bdist, bcc);
}

/* ---------- entrada ---------- */
/* analogico: sticks de -1 a 1 (zona morta radial); stX/stY = esquerdo, rsX/rsY = direito; anX.. = versao suavizada usada no jogo */
static float stX[2], stY[2], rsX[2], rsY[2], anX, anY, anRX, anRY;
static int padAnalogSet[2];
#ifndef PAD_STATE_DISCONN
#define PAD_STATE_DISCONN 0x00
#endif
#ifndef PAD_STATE_ERROR
#define PAD_STATE_ERROR 0x07
#endif
static u32 padLastBtn[2];                    /* ultimo estado bom dos botoes: leitura que falha NAO vira "soltou" (causava duplo clique) */
static int stOff[2][4], stPrevRaw[2][4], stSame[2][2];   /* centro real de cada stick (corrige analogico que "anda sozinho") */
static float frameK = 1.0f;                      /* escala de tempo do quadro: 1.0 = 60 FPS; maior se o quadro demorou (mira nao fica lenta) */

#define STICK_DEAD 0.30f
static void stickDead(int hx, int vy, int ox, int oy, float *ox_, float *oy_)
{
    float x = (hx - 128 - ox) / 128.0f, y = (vy - 128 - oy) / 128.0f, m0 = sqrtf(x * x + y * y), m;
    if (m0 < STICK_DEAD) { *ox_ = 0.0f; *oy_ = 0.0f; return; }
    m = (m0 > 1.0f ? 1.0f : m0);
    { float k = (m - STICK_DEAD) / (1.0f - STICK_DEAD) / m0; *ox_ = x * k; *oy_ = y * k; }
}

/* QUALIDADE AUTOMATICA: se o quadro demora (frameK > 1.3) por ~1,5 s seguidos, baixa um nivel do antisserrilhado (2 > 1 > 0);
   se ficar liso por ~10 s, tenta subir de novo (no maximo 2 vezes, para nao ficar oscilando). Nao mexe nos menus parados. */
static void aaAdapt(void)
{
#if GFX_AA
    static int slow, fast, drops, started;
    if (!started) { started = 1; }
    if (frameK > 1.3f) { slow++; fast = 0; } else { fast++; if (slow > 0) slow--; }
    if (slow > 90 && aaLvl > 0) { aaLvl--; slow = 0; drops++; }
    else if (fast > 600 && aaLvl < 2 && drops < 3) { aaLvl++; fast = 0; }
#endif
}
static unsigned int frameClock(void) { unsigned int v; __asm__ volatile ("mfc0 %0, $9" : "=r"(v)); return v; }   /* contador do EE (294,912 MHz) */

static u32 readpad(int port)
{
    struct padButtonStatus s;
    int st = padGetState(port, 0), k;
    if (st != PAD_STATE_DISCONN && st != PAD_STATE_ERROR && st != PAD_STATE_STABLE && st != PAD_STATE_FINDCTP1)
        return padLastBtn[port];                               /* pad ocupado um instante (EXECCMD/FINDPAD): mantem o ultimo estado em vez de "soltar tudo" */
    if (st != PAD_STATE_STABLE && st != PAD_STATE_FINDCTP1) {
        padAnalogSet[port] = 0; padLastBtn[port] = 0;
        stX[port] = stY[port] = rsX[port] = rsY[port] = 0.0f;
        for (k = 0; k < 4; k++) { stOff[port][k] = 0; stPrevRaw[port][k] = 128; }
        stSame[port][0] = stSame[port][1] = 0;
        return 0;
    }
    if (!padAnalogSet[port] && st == PAD_STATE_STABLE) {          /* liga o modo analogico (o jogador ainda pode trocar no botao ANALOG) */
        padAnalogSet[port] = 1;
        if (padInfoMode(port, 0, PAD_MODETABLE, -1) > 0) padSetMainMode(port, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_UNLOCK);
    }
    if (padRead(port, 0, &s) == 0) return padLastBtn[port];      /* sem dado novo neste quadro: mantem o ultimo estado (sticks tambem) */
    if ((s.mode >> 4) == PAD_TYPE_DUALSHOCK) {
        int v[4];
        v[0] = s.ljoy_h; v[1] = s.ljoy_v; v[2] = s.rjoy_h; v[3] = s.rjoy_v;
        for (k = 0; k < 2; k++) {                                /* stick parado ~1,5 s perto do meio: esse e o novo "zero" */
            int *pr = &stPrevRaw[port][k * 2], h = v[k * 2], w = v[k * 2 + 1];
            int same = (abs(h - pr[0]) <= 1 && abs(w - pr[1]) <= 1);
            pr[0] = h; pr[1] = w;
            stSame[port][k] = same ? (stSame[port][k] < 1000 ? stSame[port][k] + 1 : 1000) : 0;
            if (stSame[port][k] >= 90 && abs(h - 128) <= 40 && abs(w - 128) <= 40) { stOff[port][k * 2] = h - 128; stOff[port][k * 2 + 1] = w - 128; }
        }
        stickDead(v[0], v[1], stOff[port][0], stOff[port][1], &stX[port], &stY[port]);
        stickDead(v[2], v[3], stOff[port][2], stOff[port][3], &rsX[port], &rsY[port]);
    } else stX[port] = stY[port] = rsX[port] = rsY[port] = 0.0f;
    padLastBtn[port] = 0xffff ^ s.btns;
    return padLastBtn[port];
}

