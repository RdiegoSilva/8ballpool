/* ---------- LIGA DOS 21 (estilo Brasileirao): pontos corridos entre os 21 personagens ---------- */
/* Cada personagem e um time. 21 times => 21 rodadas de 10 jogos + 1 folga (turno unico) ou 42 (turno e returno). Vitoria = 3 pontos (nao ha empate).
   Os jogos do jogador sao partidas MINI de verdade contra o BOT; os outros sao sorteados pela forca de cada time. Placar = bolas encacapadas (3 x 0..2).
   Save separado em mc0:8BALLREIS/liga.sav (nao mexe no perfil nem na loja) */
#define LG_N 21
#define LG_MAGIC 0x4C494733u
typedef struct {
    u32 magic;
    int season, fmt, me, round, done, prize;
    int pts[LG_N], w[LG_N], l[LG_N], gd[LG_N], pf[LG_N], rate[LG_N];
    int lastRound, lastN, lastBye, lastA[11], lastB[11], lastWA[11], lastLP[11];
    int div[LG_N], div2[LG_N];                        /* divisao de cada time nesta temporada (0 = SERIE A, 1 = SERIE B) e na proxima */
    int cupPh, cupOpp, cupPrize;                      /* copas: fase (1/2 Libertadores semi/final, 3/4 Sul-Americana, 5 Mundial, 6 fim), adversario do jogador, moedas ganhas */
    int libT[4], suT[4], libF[2], suF[2], libCh, suCh, mundOpp, mundRes;   /* classificados, finalistas, campeoes; mundRes: 0 = nao jogado, 1 = campeao da Libertadores venceu, 2 = perdeu */
    int titles[6];                                    /* titulos do jogador (somam entre temporadas): Libertadores, Sul-Americana, Mundial, Copa Nacional, Serie A, Serie B */
    int hist[8][6];                                   /* historico das ultimas 8 temporadas: temporada (0 = vazio), serie, posicao, campeao da serie, mascara de titulos, serie seguinte */
    int natStarted, natN, natB[8], natOpp, natCh, natPrize;   /* COPA NACIONAL (mata-mata de 8 no meio da temporada): chaveamento atual, adversario do jogador, campeao */
    u32 sum;
} LgSave;
static LgSave lg __attribute__((aligned(64)));
static int lgOn, lgShow, lgScr, lgSel, lgHave, lgNewFmt;
static int lgSaveGm, lgSaveLvl, lgSaveTab, lgSaveOpp, lgSaveMe, lgSaveRnd0, lgSaveRnd1, lgSaved, lgSaveTime;
static int lgCupMatch;                                           /* a partida em andamento e de copa (pos-temporada) */
static int lgDiff, lgTime, lgPrepSel, lgMode = 2;                 /* pre-jogo da liga: dificuldade (0 = AUTOMATICA, 1..NLEVELS), tempo por jogada, linha selecionada */
enum { LS_HUB, LS_NEW, LS_TABLE, LS_ROUND, LS_TOP, LS_END, LS_PREP, LS_HIST, LS_DEV };
#ifndef DEV_DEFAULT
#define DEV_DEFAULT 0                                 /* compile com -DDEV_DEFAULT=1 para um .elf que ja nasce com o MODO DEV ligado */
#endif
static int devMode = DEV_DEFAULT;                     /* MODO DEV (senha 4040): menu de testes da liga; vale ate desligar o console */
static int devSel;
static const char *devMsg = "";
static int turnSecs(void) { return timeSel ? TIME_SEC[timeSel] : (tourney ? 15 : 0); }   /* segundos por jogada; mata-mata (oitavas, quartas, semi, final): padrao 15 s */
static const unsigned char LG_RATE[LG_N] = { 45, 70, 58, 74, 52, 60, 66, 78, 62, 48, 40, 82, 50, 86, 64, 80, 56, 68, 55, 72, 84 };   /* forca base de cada personagem (0..100) */
static int ligaTeams(int d, int *t)                   /* times da divisao d, em ordem de indice; devolve quantos */
{
    int i, n = 0;
    for (i = 0; i < LG_N; i++) if (lg.div[i] == d) t[n++] = i;
    return n;
}
static int ligaDivRounds(int d) { int t[LG_N], n = ligaTeams(d, t), m = n + (n & 1); return (m > 1 ? m - 1 : 1) * (lg.fmt ? 2 : 1); }
static int lgRounds(void) { return ligaDivRounds(lg.div[lg.me]); }
static u32 lgSum(const LgSave *v)
{
    const u8 *q = (const u8 *)v; u32 h = 2166136261u; unsigned k;
    for (k = 0; k < sizeof(LgSave) - sizeof(u32); k++) { h ^= q[k]; h *= 16777619u; }
    return h;
}
static void ligaSave(void)
{
#if USE_MEMCARD
    int fd, r;
    lg.magic = LG_MAGIC; lg.sum = lgSum(&lg);
    mkdir("mc0:8BALLREIS", 0777);
    fd = open("mc0:8BALLREIS/liga.sav", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) { saveMark(0); return; }
    r = (int)write(fd, &lg, sizeof(lg));
    close(fd);
    saveMark(r == (int)sizeof(lg));
#endif
}
static int ligaLoad(void)
{
#if USE_MEMCARD
    int fd, r;
    fd = open("mc0:8BALLREIS/liga.sav", O_RDONLY);
    if (fd < 0) return 0;
    r = (int)read(fd, &lg, sizeof(lg));
    close(fd);
    if (r == (int)sizeof(lg) && lg.magic == LG_MAGIC && lg.sum == lgSum(&lg) && lg.round >= 0 && lg.round <= 42 && lg.me >= 0 && lg.me < LG_N) return 1;
    memset(&lg, 0, sizeof(lg));
#endif
    return 0;
}

/* ---------- SALVAR / CARREGAR: 5 slots (mc0:8BALLREIS/slot1.sav .. slot5.sav) ----------
   Cada slot guarda uma copia de todo o progresso: moedas e itens da loja, personagem criado, opcoes, estatisticas e a liga. */
#define NSLOT 5
#define SLOT_MAGIC 0x534C5433u
typedef struct { u32 magic; int coins; int own[SH_CATS]; int eq[SH_CATS]; Prof prof; int hasLiga; LgSave liga; int seq; u32 sum; } SlotSave;
static SlotSave slBuf __attribute__((aligned(64)));
static int slOk[NSLOT], slCoins[NSLOT], slWins[NSLOT], slHasLg[NSLOT], slSeason[NSLOT], slRound[NSLOT], slFmt[NSLOT], slSeq[NSLOT], slMe[NSLOT], slDiv[NSLOT];
static u32 slSum(const SlotSave *v)
{
    const u8 *q = (const u8 *)v; u32 h = 2166136261u; unsigned k;
    for (k = 0; k < sizeof(SlotSave) - sizeof(u32); k++) { h ^= q[k]; h *= 16777619u; }
    return h;
}
#if USE_MEMCARD
static void slPath(int i, char *p) { sprintf(p, "mc0:8BALLREIS/slot%d.sav", i + 1); }
static int slRead(int i)                              /* le o slot i para slBuf; 1 se o arquivo e valido */
{
    char p[40]; int fd, r;
    slPath(i, p);
    fd = open(p, O_RDONLY);
    if (fd < 0) return 0;
    memset(&slBuf, 0, sizeof(slBuf));
    r = (int)read(fd, &slBuf, sizeof(slBuf));
    close(fd);
    return r == (int)sizeof(slBuf) && slBuf.magic == SLOT_MAGIC && slBuf.sum == slSum(&slBuf) && slBuf.coins >= 0
           && slBuf.prof.magic == 0x50524631u && slBuf.prof.sum == prSum(&slBuf.prof);
}
#endif
static void slotRefresh(void)                         /* atualiza o resumo dos 5 slots (tela de salvar/carregar) */
{
    int i;
    for (i = 0; i < NSLOT; i++) {
        slOk[i] = 0; slCoins[i] = slWins[i] = slHasLg[i] = slSeason[i] = slRound[i] = slFmt[i] = slSeq[i] = slDiv[i] = 0; slMe[i] = -1;
#if USE_MEMCARD
        if (slRead(i)) {
            slOk[i] = 1; slCoins[i] = slBuf.coins; slWins[i] = slBuf.prof.st[ST_VIT];
            slHasLg[i] = slBuf.hasLiga; slSeason[i] = slBuf.liga.season; slRound[i] = slBuf.liga.round; slFmt[i] = slBuf.liga.fmt;
            slSeq[i] = slBuf.seq;
            if (slBuf.hasLiga && slBuf.liga.me >= 0 && slBuf.liga.me < LG_N) { slMe[i] = slBuf.liga.me; slDiv[i] = slBuf.liga.div[slBuf.liga.me]; }
        }
#endif
    }
}
static int slotSave(int i)                            /* 1 = gravou */
{
#if USE_MEMCARD
    char p[40]; int fd, r, k, mx = 0;
    slotRefresh();                                    /* descobre o numero de salvamento mais recente */
    for (k = 0; k < NSLOT; k++) if (slOk[k] && slSeq[k] > mx) mx = slSeq[k];
    memset(&slBuf, 0, sizeof(slBuf));
    slBuf.magic = SLOT_MAGIC; slBuf.coins = shCoins; slBuf.seq = mx + 1;
    for (k = 0; k < SH_CATS; k++) { slBuf.own[k] = shOwn[k]; slBuf.eq[k] = shEq[k]; }
    prFill(&slBuf.prof);
    fd = open("mc0:8BALLREIS/liga.sav", O_RDONLY);    /* a liga atual (o arquivo e regravado a cada rodada) */
    if (fd >= 0) {
        r = (int)read(fd, &slBuf.liga, sizeof(LgSave));
        close(fd);
        if (r == (int)sizeof(LgSave) && slBuf.liga.magic == LG_MAGIC && slBuf.liga.sum == lgSum(&slBuf.liga)) slBuf.hasLiga = 1;
        else memset(&slBuf.liga, 0, sizeof(LgSave));
    }
    slBuf.sum = slSum(&slBuf);
    mkdir("mc0:8BALLREIS", 0777);
    slPath(i, p);
    fd = open(p, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return 0;
    r = (int)write(fd, &slBuf, sizeof(slBuf));
    close(fd);
    saveMark(r == (int)sizeof(slBuf));
    return r == (int)sizeof(slBuf);
#else
    (void)i; return 0;
#endif
}
static int slotLoad(int i)                            /* 1 = carregou */
{
#if USE_MEMCARD
    int k, fd;
    const Prof *pf;
    if (!slRead(i)) return 0;
    pf = &slBuf.prof;
    shCoins = slBuf.coins > 999999 ? 999999 : slBuf.coins;
    for (k = 0; k < SH_CATS; k++) {
        shOwn[k] = slBuf.own[k] | 1;
        shEq[k] = (slBuf.eq[k] >= 0 && slBuf.eq[k] < SH_N[k] && ((shOwn[k] >> slBuf.eq[k]) & 1)) ? slBuf.eq[k] : 0;
    }
    rareOwn = pf->rare;
    for (k = 0; k < ST_N; k++) stats[k] = pf->st[k];
    for (k = 0; k < P_N; k++) if (pf->meu[k] >= 0 && pf->meu[k] < MMAX[k]) meu[k] = pf->meu[k];
    sndOn = !!pf->opt[0]; musOn = !!pf->opt[1]; fxOn = !!pf->opt[3]; tipsOn = !!pf->opt[4];
    if (pf->opt[2] >= 0 && pf->opt[2] <= 10) volLvl = pf->opt[2];
    if (pf->opt[5] >= 0 && pf->opt[5] <= 3) camMode = pf->opt[5];
    musicSetEnabled(musOn); musicSetVolume(volLvl);
    ballStyle = shEq[SC_BOLA];
    if (slBuf.hasLiga) {                              /* liga do slot vira a liga atual */
        memcpy(&lg, &slBuf.liga, sizeof(lg));
        fd = open("mc0:8BALLREIS/liga.sav", O_WRONLY | O_CREAT | O_TRUNC, 0666);
        if (fd >= 0) { if (write(fd, &lg, sizeof(lg)) < 0) { } close(fd); }
    } else {
        unlink("mc0:8BALLREIS/liga.sav");
        memset(&lg, 0, sizeof(lg));
    }
    lgHave = slBuf.hasLiga ? 1 : 0;
    shLoaded = 1; prLoaded = 1;                       /* nao somar com o que ja estava no cartao */
    shopSave();                                       /* grava loja e perfil com o conteudo carregado */
    return 1;
#else
    (void)i; return 0;
#endif
}
static void ligaNew(int fmt)
{
    int sn = lg.season + 1, i, j, fresh = (!lgHave || lg.season <= 0), tit[6], dv[LG_N], hs[8][6];
    memcpy(tit, lg.titles, sizeof(tit)); memcpy(hs, lg.hist, sizeof(hs));
    memcpy(dv, (!fresh && lg.done) ? lg.div2 : lg.div, sizeof(dv));      /* temporada encerrada: vale quem subiu e quem caiu */
    memset(&lg, 0, sizeof(lg));
    lg.season = sn; lg.fmt = fmt ? 1 : 0; lg.me = (charSel[0] >= 0 && charSel[0] < LG_N) ? charSel[0] : 0;
    for (i = 0; i < LG_N; i++) lg.rate[i] = LG_RATE[i] + (int)(rnd() % 13) - 6;     /* cada temporada tem forcas um pouco diferentes */
    if (fresh) {                                      /* primeira temporada: SERIE A (12) = seu time + os 11 mais fortes; SERIE B (9) = o resto */
        for (i = 0; i < LG_N; i++) lg.div[i] = 1;
        lg.div[lg.me] = 0;
        for (j = 0; j < 11; j++) {
            int best = -1;
            for (i = 0; i < LG_N; i++) if (lg.div[i] == 1 && (best < 0 || lg.rate[i] > lg.rate[best])) best = i;
            lg.div[best] = 0;
        }
    } else { memcpy(lg.div, dv, sizeof(dv)); memcpy(lg.titles, tit, sizeof(tit)); memcpy(lg.hist, hs, sizeof(hs)); }
    memcpy(lg.div2, lg.div, sizeof(lg.div2));
    lg.cupPh = 0; lg.cupOpp = -1; lg.libCh = lg.suCh = lg.mundOpp = -1;
    lg.natCh = -1; lg.natOpp = -1;
    lg.lastRound = -1;
    lgHave = 1;
    ligaSave();
}
static int ligaBetter(int i, int j)                   /* i fica na frente de j na tabela? pontos, vitorias, saldo de bolas, bolas pro */
{
    if (lg.pts[i] != lg.pts[j]) return lg.pts[i] > lg.pts[j];
    if (lg.w[i] != lg.w[j]) return lg.w[i] > lg.w[j];
    if (lg.gd[i] != lg.gd[j]) return lg.gd[i] > lg.gd[j];
    if (lg.pf[i] != lg.pf[j]) return lg.pf[i] > lg.pf[j];
    return i < j;
}
static int ligaOrderDiv(int d, int *ord)              /* tabela da divisao d; devolve quantos times */
{
    int i, j, t, n = 0;
    for (i = 0; i < LG_N; i++) if (lg.div[i] == d) ord[n++] = i;
    for (i = 1; i < n; i++) { t = ord[i]; for (j = i - 1; j >= 0 && ligaBetter(t, ord[j]); j--) ord[j + 1] = ord[j]; ord[j + 1] = t; }
    return n;
}
static int ligaOrder(int *ord) { return ligaOrderDiv(lg.div[lg.me], ord); }       /* tabela da divisao do jogador */
static int ligaPos(int team) { int ord[LG_N], i, n = ligaOrder(ord); for (i = 0; i < n; i++) if (ord[i] == team) return i + 1; return n; }
static void ligaRecord(int a, int b, int wa, int lp)
{
    int win = wa ? a : b, los = wa ? b : a;
    if (lp < 0) lp = 0;
    if (lp > 2) lp = 2;
    lg.pts[win] += 3; lg.w[win]++; lg.l[los]++;
    lg.gd[win] += 3 - lp; lg.gd[los] -= 3 - lp;
    lg.pf[win] += 3; lg.pf[los] += lp;
    if (lg.div[a] == lg.div[lg.me] && lg.lastN < 11) { lg.lastA[lg.lastN] = a; lg.lastB[lg.lastN] = b; lg.lastWA[lg.lastN] = wa; lg.lastLP[lg.lastN] = lp; lg.lastN++; }
}

/* jogos da rodada r da divisao d (metodo do circulo). Preenche pa[]/pb[] e devolve quantos jogos; *bye = time de folga ou -1 */
static int ligaPairs(int d, int r, int *pa, int *pb, int *bye)
{
    int t[LG_N], n = ligaTeams(d, t), m = n + (n & 1), q = m - 1, k, c = 0, x, y;
    *bye = -1;
    if (n < 2) return 0;
    r %= q;
    for (k = 0; k < m / 2; k++) {
        if (k == 0) { x = q; y = r; }
        else { x = (r + k) % q; y = (r + q - k) % q; }
        if (x >= n || y >= n) { *bye = t[x >= n ? y : x]; continue; }
        pa[c] = t[x]; pb[c] = t[y]; c++;
    }
    return c;
}
static void ligaRoundBegin(void)
{
    int pa[11], pb[11], bye;
    lg.lastN = 0; lg.lastRound = lg.round;
    ligaPairs(lg.div[lg.me], lg.round, pa, pb, &bye);
    lg.lastBye = bye;
}
static void histSync(void)                            /* grava/atualiza a linha da temporada atual no historico */
{
    int ord[LG_N], n, pos, d = lg.div[lg.me], i = (lg.season - 1) & 7, mask = 0;
    n = ligaOrder(ord); pos = ligaPos(lg.me);
    if (lg.libCh == lg.me) mask |= 1;
    if (lg.suCh == lg.me) mask |= 2;
    if (lg.mundRes == 1 && lg.libCh == lg.me) mask |= 4;
    if (lg.natCh == lg.me) mask |= 8;
    if (pos == 1) mask |= d ? 32 : 16;
    lg.hist[i][0] = lg.season; lg.hist[i][1] = d; lg.hist[i][2] = pos; lg.hist[i][3] = n > 0 ? ord[0] : 0;
    lg.hist[i][4] = mask; lg.hist[i][5] = lg.div2[lg.me];
}
static int cupPend(void) { return lg.done && lg.cupPh >= 1 && lg.cupPh <= 5 && lg.cupOpp >= 0; }   /* o jogador tem jogo de copa pela frente */
static int cupIn(const int *a, int n, int v) { int i; for (i = 0; i < n; i++) if (a[i] == v) return 1; return 0; }
static int cupWin(int a, int b)                       /* simula um jogo entre dois times: devolve o vencedor */
{
    int p = 50 + (lg.rate[a] - lg.rate[b]) * 11 / 10;
    if (p < 8) p = 8;
    if (p > 92) p = 92;
    return (int)(rnd() % 100) < p ? a : b;
}
static void cupChamp(int kind, int team)              /* kind 0 = Libertadores, 1 = Sul-Americana */
{
    if (kind == 0) lg.libCh = team; else lg.suCh = team;
    if (team == lg.me) lg.titles[kind]++;
}
static void cupAuto(void)                             /* avanca as fases em que o jogador nao joga; para na fase dele */
{
    int guard;
    for (guard = 0; guard < 10; guard++) {
        int ph = lg.cupPh;
        if (ph == 1 || ph == 3) {                     /* semifinais: 1 x 4 e 2 x 3 */
            const int *T = ph == 1 ? lg.libT : lg.suT;
            int *F = ph == 1 ? lg.libF : lg.suF;
            if (cupIn(T, 4, lg.me)) {
                if (T[0] == lg.me) lg.cupOpp = T[3]; else if (T[3] == lg.me) lg.cupOpp = T[0];
                else if (T[1] == lg.me) lg.cupOpp = T[2]; else lg.cupOpp = T[1];
                return;
            }
            F[0] = cupWin(T[0], T[3]); F[1] = cupWin(T[1], T[2]);
            lg.cupPh = ph + 1;
        } else if (ph == 2 || ph == 4) {              /* final */
            int *F = ph == 2 ? lg.libF : lg.suF;
            if (F[0] == lg.me || F[1] == lg.me) { lg.cupOpp = F[0] == lg.me ? F[1] : F[0]; return; }
            cupChamp(ph == 2 ? 0 : 1, cupWin(F[0], F[1]));
            lg.cupPh = ph + 1;
        } else if (ph == 5) {                         /* MUNDIAL: campeao da Libertadores x campeao europeu */
            if (lg.mundOpp < 0) {
                int c, tries = 0;
                do { c = (int)(rnd() % LG_N); } while ((cupIn(lg.libT, 4, c) || c == lg.me) && ++tries < 60);
                lg.mundOpp = c;
            }
            if (lg.libCh == lg.me) { lg.cupOpp = lg.mundOpp; return; }
            lg.mundRes = cupWin(lg.libCh, lg.mundOpp) == lg.libCh ? 1 : 2;
            lg.cupPh = 6;
        } else { lg.cupOpp = -1; return; }
    }
}
static void cupMatchEnd(int w)                        /* fim de um jogo de copa do jogador: w = 0 se venceu */
{
    int ph = lg.cupPh, opp = lg.cupOpp, win = (w == 0), pr = 0;
    if (ph == 1 || ph == 3) {
        const int *T = ph == 1 ? lg.libT : lg.suT;
        int *F = ph == 1 ? lg.libF : lg.suF;
        int m = (T[0] == lg.me || T[3] == lg.me) ? 0 : 1;
        F[m] = win ? lg.me : opp;
        F[1 - m] = (m == 1) ? cupWin(T[0], T[3]) : cupWin(T[1], T[2]);
        if (!win) pr = ph == 1 ? 250 : 120;
        lg.cupPh = ph + 1;
    } else if (ph == 2 || ph == 4) {
        cupChamp(ph == 2 ? 0 : 1, win ? lg.me : opp);
        pr = ph == 2 ? (win ? 1500 : 600) : (win ? 700 : 300);
        lg.cupPh = ph + 1;
    } else if (ph == 5) {
        lg.mundRes = win ? 1 : 2;
        if (win) lg.titles[2]++;
        pr = win ? 3000 : 800;
        lg.cupPh = 6;
    }
    if (pr > 0) { shCoins += pr; if (shCoins > 999999) shCoins = 999999; lg.cupPrize += pr; shopSave(); }
    lg.cupOpp = -1;
    cupAuto();
    histSync();
    ligaSave();
}
/* ---- COPA NACIONAL: 8 times (o seu + 7 sorteados das duas series), quartas / semi / final, jogada de uma vez no meio da temporada ---- */
static int natPend(void) { return !lg.done && lg.natStarted && lg.natN >= 2 && lg.natOpp >= 0; }
static void natAdvance(const int *w)                  /* w[0..natN/2-1] = vencedores dos jogos desta fase */
{
    int k, h = lg.natN / 2;
    for (k = 0; k < h; k++) lg.natB[k] = w[k];
    lg.natN = h;
    if (h == 1) { lg.natCh = lg.natB[0]; if (lg.natCh == lg.me) lg.titles[3]++; }
}
static void natAuto(void)                             /* simula as fases em que o jogador nao joga; para na fase dele */
{
    int guard;
    for (guard = 0; guard < 4 && lg.natN >= 2; guard++) {
        int k, pi = -1, w[4];
        for (k = 0; k < lg.natN; k++) if (lg.natB[k] == lg.me) pi = k;
        if (pi >= 0) { lg.natOpp = lg.natB[pi ^ 1]; return; }
        for (k = 0; k < lg.natN / 2; k++) w[k] = cupWin(lg.natB[2 * k], lg.natB[2 * k + 1]);
        natAdvance(w);
    }
    lg.natOpp = -1;
}
static void natStart(void)
{
    int k, j, t, n = 0, pool[LG_N];
    lg.natStarted = 1;
    for (k = 0; k < LG_N; k++) if (k != lg.me) pool[n++] = k;
    for (k = 0; k < 7; k++) { j = k + (int)(rnd() % (unsigned)(n - k)); t = pool[k]; pool[k] = pool[j]; pool[j] = t; }
    lg.natB[0] = lg.me;
    for (k = 0; k < 7; k++) lg.natB[k + 1] = pool[k];
    for (k = 7; k > 0; k--) { j = (int)(rnd() % (unsigned)(k + 1)); t = lg.natB[k]; lg.natB[k] = lg.natB[j]; lg.natB[j] = t; }
    lg.natN = 8; lg.natCh = -1; lg.natOpp = -1; lg.natPrize = 0;
    natAuto();
}
static void natMatchEnd(int w)                        /* fim de um jogo da Copa Nacional: w = 0 se o jogador venceu */
{
    int win = (w == 0), k, pi = -1, h = lg.natN / 2, ww[4], pr, n0 = lg.natN;
    for (k = 0; k < lg.natN; k++) if (lg.natB[k] == lg.me) pi = k;
    if (pi < 0 || h < 1) return;
    for (k = 0; k < h; k++) ww[k] = (k == pi / 2) ? (win ? lg.me : lg.natOpp) : cupWin(lg.natB[2 * k], lg.natB[2 * k + 1]);
    pr = win ? (n0 == 2 ? 800 : 0) : (n0 == 8 ? 100 : (n0 == 4 ? 200 : 400));
    natAdvance(ww);
    if (pr > 0) { shCoins += pr; if (shCoins > 999999) shCoins = 999999; lg.natPrize += pr; shopSave(); }
    lg.natOpp = -1;
    natAuto();
    ligaSave();
}
static void ligaSimRound(int d, int r, int skipMe)    /* sorteia os jogos da rodada r da divisao d (pela forca dos times) */
{
    int pa[11], pb[11], bye, n, k;
    n = ligaPairs(d, r, pa, pb, &bye);
    for (k = 0; k < n; k++) {
        int a = pa[k], b = pb[k], p;
        if (skipMe && (a == lg.me || b == lg.me)) continue;
        p = 50 + (lg.rate[a] - lg.rate[b]) * 11 / 10;
        if (p < 8) p = 8;
        if (p > 92) p = 92;
        ligaRecord(a, b, (int)(rnd() % 100) < p, (int)(rnd() % 3));
    }
}
static void ligaSeasonEnd(void)                       /* fim da temporada: premio, sobe/desce, vagas das copas */
{
    int ord[LG_N], n, i, pos, pr, d = lg.div[lg.me];
    pos = ligaPos(lg.me);
    if (d == 0) pr = pos == 1 ? 800 : (pos == 2 ? 500 : (pos == 3 ? 350 : (pos == 4 ? 250 : (pos <= 8 ? 120 : (pos <= 9 ? 60 : 20)))));
    else        pr = pos == 1 ? 150 : (pos == 2 ? 100 : (pos == 3 ? 70 : (pos <= 6 ? 40 : 20)));
    if (lg.fmt) pr *= 2;
    memcpy(lg.div2, lg.div, sizeof(lg.div2));
    n = ligaOrderDiv(0, ord);
    for (i = 0; i < 4 && i < n; i++) { lg.libT[i] = ord[i]; lg.suT[i] = ord[(4 + i < n) ? 4 + i : n - 1]; }   /* 1-4: Libertadores, 5-8: Sul-Americana */
    for (i = n - 3; i < n; i++) if (i >= 0) lg.div2[ord[i]] = 1;                                           /* os 3 ultimos da SERIE A caem */
    n = ligaOrderDiv(1, ord);
    for (i = 0; i < 3 && i < n; i++) lg.div2[ord[i]] = 0;                                                   /* os 3 primeiros da SERIE B sobem */
    lg.prize = pr; lg.done = 1;
    if (pos == 1) lg.titles[d ? 5 : 4]++;
    shCoins += pr; if (shCoins > 999999) shCoins = 999999;
    shopSave();
    lg.cupPh = 1; lg.cupOpp = -1; lg.libCh = lg.suCh = lg.mundOpp = -1; lg.mundRes = 0; lg.cupPrize = 0;
    cupAuto();
    histSync();
}
static void ligaFinishRound(int skipMe)               /* sorteia os outros jogos da rodada (das duas series) e avanca; na ultima rodada fecha a temporada */
{
    int d = lg.div[lg.me], od = 1 - d, rr;
    ligaSimRound(d, lg.round, skipMe);
    if (lg.round < ligaDivRounds(od)) ligaSimRound(od, lg.round, 0);
    lg.round++;
    if (lg.round >= lgRounds() && !lg.done) {
        for (rr = lg.round; rr < ligaDivRounds(od); rr++) ligaSimRound(od, rr, 0);    /* a outra serie termina junto */
        ligaSeasonEnd();
    } else if (!lg.natStarted && lg.round >= lgRounds() / 2) natStart();      /* meio da temporada: Copa Nacional */
    ligaSave();
}
static void ligaMatchEnd(int w)                       /* fim de uma partida da liga: w = 0 se o jogador venceu */
{
    int opp = charSel[1], lo = 1 - w, left, lp;
    if (!lgHave || opp < 0 || opp >= LG_N) return;
    if (lgCupMatch) { if (lg.done) { if (cupPend()) cupMatchEnd(w); } else if (natPend()) natMatchEnd(w); return; }
    if (lg.done) return;
    left = (grp[lo] >= 0) ? countGroup(grp[lo]) : 1;      /* bolas que ainda faltavam ao perdedor */
    if (left < 0) left = 0;
    if (left > 3) left = 3;
    lp = 3 - left;
    ligaRecord(lg.me, opp, w == 0, lp);
    ligaFinishRound(1);
}

/* SINUCA RUN: fim de cada partida (vitoria: sorteia 3 cartas; derrota: perde 1 vida; sem vidas: fim da corrida e premio) */
static void runBuildOffer(void)
{
    int pool[NRC], n = 0, k, i, j;
    for (k = 0; k < NRC; k++) {
        if (k == RC_VIDA) { if (runLives < 5) pool[n++] = k; }
        else if (k < RC_T_IL) { if (!(runCards & (1 << k))) pool[n++] = k; }
        else if (RC_CUE[k] != runCue) pool[n++] = k;
    }
    for (i = 0; i < 3; i++) {
        if (n <= 0) { runOffer[i] = RC_VIDA; continue; }
        j = (int)(rnd() % (unsigned int)n); runOffer[i] = pool[j]; pool[j] = pool[--n];
    }
}
static void runTake(int k)
{
    if (k == RC_VIDA) { if (runLives < 5) runLives++; }
    else if (k < RC_T_IL) runCards |= 1 << k;
    else runCue = RC_CUE[k];
}
static void runMatchEnd(int w)
{
    runPick = 0; runDead = 0; runPrize = 0; runSel = 0; runScr = RS_NONE;
    runBossWon = 0;
    if (w == 0) {
        if (runBoss >= 0) {                           /* chefe derrotado: devolve o que foi roubado e ganha 1 vida */
            if (runStolen >= 0) runCards |= 1 << runStolen;
            if (runStolenCue > 0) runCue = runStolenCue;
            runStolen = -1; runStolenCue = 0; runBossWon = 1;
            if (runLives < 5) runLives++;
        }
        runGold += (runNodeT == NT_BOSS ? 45 : (runNodeT == NT_ELITE ? 28 : 12));
        runPicksLeft = (runNodeT == NT_ELITE) ? 2 : 1;                         /* elite: 2 cartas */
        runWin++; if (runWin > runBest) runBest = runWin; runBuildOffer(); runPick = 1;
    }
    else {
        runLives--;
        if (runLives <= 0) {
            runDead = 1;
            runPrize = runWin * 30 * (runHas(RC_MOEDAS) ? 2 : 1);
            shCoins += runPrize; if (shCoins > 999999) shCoins = 999999;   /* o shopAward grava logo depois */
        }
    }
}

/* moedas no fim da partida */
static void shopAward(int w)
{
    int e;
    if (runOn && mode == 0) runMatchEnd(w);
    else if (lgOn && mode == 0) ligaMatchEnd(w);
    if (tourney && tSeat) { shLastEarn = 0; return; }
    if (mode == 0) {
        if (w == 0) e = prizeWin();
        else e = tourney ? 10 : 8;
    } else e = 15;
    shLastEarn = e;
    stats[ST_JOGOS]++; stats[w == 0 ? ST_VIT : ST_DER]++;
    if (w == 0 && cur == 0) seqConta();
    shCoins += e; if (shCoins > 999999) shCoins = 999999;
    shopSave();
}

static void endGame(int w)
{
    winner = w; overT = 0;
    if (!tourney) (mode == 0 ? winsBot : winsVs)[w]++;
    shopAward(w);
    state = S_OVER;
}

/* falta na brasileira: o adversario tira UMA DAS PROPRIAS bolas da mesa (nunca a do outro) */
static void takeInit(void)
{
    int i;
    takeN = 0; takeSel = 0;
    for (i = 1; i < 16; i++)                         /* so as bolas de quem vai tirar (cur) */
        if (b[i].in && ballGroup(i) == grp[cur]) takeList[takeN++] = i;
    takeBlind = 0; takeLow = 0;
    if (gmode == GM_PARIMPAR && takeN > 1) {         /* PAR OU IMPAR: so pode tirar a propria bola de MENOR numero (a lista vem em ordem crescente) */
        takeN = 1; takeLow = 1;
    } else if (sirenT[cur] && takeN > 1) {                  /* SIRENE (POLICIAL): cegado so tira a propria bola de MENOR numero (vale para os dois lados) */
        takeN = 1; takeBlind = 1;                    /* a lista vem em ordem crescente: a 1a e a menor */
    }
}

static void takeMove(int dx, int dy)
{
    int i, best = -1, wrap = -1;
    float bs = 1e9f, ws = 1e9f, cx, cy;
    if (takeN < 2) return;
    cx = b[takeList[takeSel]].x; cy = b[takeList[takeSel]].y;
    for (i = 0; i < takeN; i++) {
        float ex, ey, along, perp, sc;
        if (i == takeSel) continue;
        ex = b[takeList[i]].x - cx; ey = b[takeList[i]].y - cy;
        along = ex * dx + ey * dy; perp = fabsf(ex * dy - ey * dx);
        sc = along + 2.0f * perp;
        if (along > 2.0f) { if (sc < bs) { bs = sc; best = i; } }
        else if (along < -2.0f) { if (sc < ws) { ws = sc; wrap = i; } }  /* volta pelo outro lado */
    }
    if (best >= 0) takeSel = best; else if (wrap >= 0) takeSel = wrap;
}

static void takeConfirm(void)
{
    char buf[40];
    int mine, theirs;
    b[takeList[takeSel]].in = 0;                    /* a bola sai da mesa */
    mine = countGroup(grp[cur]); theirs = countGroup(grp[1 - cur]);
    if (mine == 0 || theirs == 0) {
        overNote[0] = 0;
        endGame(theirs == 0 ? 1 - cur : cur);
        return;
    }
    state = S_AIM; botTimer = 0; botPlanned = 0; pwr = 0;
    sprintf(buf, "VEZ DE %s", pname(cur));
    setmsg(buf);
}

static void botTakePick(void)                       /* o bot tira a propria bola mais dificil */
{
    int i, p, best = -1, n = 0;
    float bd = -1.0f;
    for (i = 0; i < takeN; i++) if (ballGroup(takeList[i]) == grp[cur]) n++;
    if (n == 0) return;
    if (botLevel == 0) {                            /* facil: escolhe qualquer uma */
        int k = (int)(rnd() % n);
        for (i = 0; i < takeN; i++)
            if (ballGroup(takeList[i]) == grp[cur] && k-- == 0) { takeSel = i; return; }
    }
    for (i = 0; i < takeN; i++) {
        float md = 1e9f;
        int id = takeList[i];
        if (ballGroup(id) != grp[cur]) continue;
        for (p = 0; p < 6; p++) {
            float dx = b[id].x - PX[p], dy = b[id].y - PY[p], d = sqrtf(dx*dx + dy*dy);
            if (d < md) md = d;
        }
        if (md > bd) { bd = md; best = i; }
    }
    if (best >= 0) takeSel = best;
}

/* regras da sinuca brasileira (4 bolas para cada jogador):
   - vence quem encacapar as 4 bolas da sua cor primeiro; encacapou a sua sem falta, joga de novo
   - nao acertar a sua bola primeiro (acertar a do adversario ou nenhuma): o adversario tira
     uma das PROPRIAS bolas da mesa e joga
   - suicidio (branca na cacapa): derrota na hora
   - meteu a ultima bola da sua cor COM falta: perde, mesmo que o adversario ainda tenha as 4 bolas */
/* Mestre do Tempo: depois de QUALQUER tacada com a habilidade, pergunta se quer voltar no tempo e refazer a jogada */
static int tmOffer(const char *note, int eight)
{
    if (!tmNow || !tmSnap) return 0;
    tmNow = 0; tmEight = eight; tmSel = 0;
    strncpy(tmNote, note, 47); tmNote[47] = 0;
    charging = 0; pwr = 0; botTimer = 0; botPlanned = 0;
    state = S_REWIND;
    return 1;
}

static void resolveBR(void)
{
    int i, foul, own = 0, mine, theirs, saved = 0;
    char buf[64];
    overNote[0] = 0;
    if (pocketed[0]) {
        if (FORGIVE_ON(abilForgive)) {                   /* PRESENTE / NOVA VIDA: salva do suicidio e devolve a branca ao centro */
            respot(0, TCX, TCY); pocketed[0] = 0; saved = 1;
        } else {
            strcpy(overNote, "SUICIDIO - BRANCA NA CACAPA");
            endGame(1 - cur);
            return;
        }
    }
    foul = firstHit < 0 || ballGroup(firstHit) != grp[cur];
    if (saved || (foul && FORGIVE_ON(abilForgive))) { foul = 0; abilForgive = 2; }       /* PRESENTE: perdoa a falta */
    for (i = 1; i < 16; i++)
        if (pocketed[i] && ballGroup(i) == grp[cur]) own = 1;
    mine = countGroup(grp[cur]); theirs = countGroup(grp[1 - cur]);
    if (foul && mine == 0) {                         /* meteu a ultima bola, mas com falta: perde mesmo assim */
        strcpy(overNote, firstHit < 0 ? "FALTA: NAO TOCOU NA PROPRIA BOLA" : "FALTA: BATEU NA BOLA DO ADVERSARIO");
        endGame(1 - cur);
        return;
    }
    if (mine == 0 || theirs == 0) { endGame(theirs == 0 ? 1 - cur : cur); return; }
    if (foul) {
        cur = 1 - cur;
        botTimer = 0; botPlanned = 0;
        b[0].vx = b[0].vy = 0;
        takeInit();
        state = S_TAKE;
        sprintf(buf, "FALTA! %s TIRA UMA BOLA", pname(cur));
        setmsg(buf);
        return;
    }
    endTurn(0, own);
}

/* regras do PAR OU IMPAR (pares 2,4,...,14 x impares 3,5,...,15):
   - vence quem encacapar todas as bolas do seu grupo primeiro; encacapou uma sua sem falta, joga de novo
   - a primeira bola tocada tem que ser do SEU grupo (na quebra vale qualquer uma); tocar na do adversario ou em nenhuma = FALTA
   - FALTA: perde a vez e o adversario tira UMA DAS PROPRIAS bolas da mesa antes de jogar
   - SUICIDIO (branca na cacapa): tambem passa a vez e o adversario tira uma bola sua; a branca volta da SAIDA (cabeceira), nao e bola na mao
   - meteu a ultima bola do seu grupo COM falta: perde */
static void resolvePI(void)
{
    int i, foul, own = 0, mine, theirs, saved = 0, brk = piFirst, suicide;
    char buf[64];
    overNote[0] = 0; piFirst = 0;
    suicide = pocketed[0];
    if (suicide && FORGIVE_ON(abilForgive)) {            /* PRESENTE / NOVA VIDA: salva do suicidio e devolve a branca a saida */
        respot(0, HEADB, TCY); pocketed[0] = 0; saved = 1; suicide = 0;
    }
    foul = suicide || firstHit < 0 || (!brk && ballGroup(firstHit) != grp[cur]);
    if (saved || (foul && FORGIVE_ON(abilForgive))) { foul = 0; abilForgive = 2; }       /* PRESENTE: perdoa a falta */
    for (i = 1; i < 16; i++)
        if (pocketed[i] && ballGroup(i) == grp[cur]) own = 1;
    mine = countGroup(grp[cur]); theirs = countGroup(grp[1 - cur]);
    if (foul && mine == 0) {                             /* meteu a ultima bola do grupo, mas com falta: perde mesmo assim */
        strcpy(overNote, suicide ? "SUICIDIO - BRANCA NA CACAPA" : (firstHit < 0 ? "FALTA: NAO TOCOU EM NENHUMA BOLA" : "FALTA: BATEU NA BOLA DO ADVERSARIO"));
        endGame(1 - cur);
        return;
    }
    if (mine == 0 || theirs == 0) { endGame(theirs == 0 ? 1 - cur : cur); return; }
    if (foul) {
        if (suicide) respot(0, HEADB, TCY);              /* a branca volta da saida: nao pode ser colocada onde quiser */
        cur = 1 - cur;
        botTimer = 0; botPlanned = 0;
        b[0].vx = b[0].vy = 0;
        takeInit();
        state = S_TAKE;
        sprintf(buf, suicide ? "SUICIDIO! %s TIRA UMA BOLA" : "FALTA! %s TIRA UMA BOLA", pname(cur));
        setmsg(buf);
        return;
    }
    endTurn(0, own);
}

/* RESSUSCITAR: terminou a rodada fantasma; afasta as bolas que ficaram em cima da ressuscitada */
static void ghostSettle(int g)
{
    int k;
    if (g <= 0 || !b[g].in) return;
    for (k = 0; k < 16; k++) {
        float dx, dy, d;
        if (k == g || !b[k].in) continue;
        dx = b[k].x - b[g].x; dy = b[k].y - b[g].y; d = sqrtf(dx * dx + dy * dy);
        if (d >= 2 * BALL_R) continue;
        if (d < 0.01f) { dx = 1.0f; dy = 0.0f; d = 1.0f; }
        b[k].x = b[g].x + dx / d * (2 * BALL_R + 0.5f); b[k].y = b[g].y + dy / d * (2 * BALL_R + 0.5f);
        if (b[k].x < TX0 + BALL_R) b[k].x = TX0 + BALL_R;
        if (b[k].x > TX1 - BALL_R) b[k].x = TX1 - BALL_R;
        if (b[k].y < TY0 + BALL_R) b[k].y = TY0 + BALL_R;
        if (b[k].y > TY1 - BALL_R) b[k].y = TY1 - BALL_R;
    }
}

/* MODO TREINO: sozinho na mesa, sem adversario, falta ou fim de partida. Bola encacapada sai da mesa; branca na cacapa volta como bola na mao;
   mesa limpa = novas bolas. A vez nunca passa para outro jogador */
static void resolveTrain(void)
{
    int i, left = 0, sc = pocketed[0];
    endTurn(0, 1);                                       /* ownPocket = 1: a vez continua sua */
    cur = 0; msgTimer = 0;
    for (i = 1; i < 16; i++) if (b[i].in) left++;
    if (left == 0) {                                     /* mesa limpa: arruma as bolas de novo (o replay guardado continua) */
        int kn = repKeepN, kp = repKeepPot;
        newGame(mode);
        repKeepN = kn; repKeepPot = kp;
        setmsg("MESA LIMPA! NOVA RODADA");
        return;
    }
    if (sc) {                                            /* branca na cacapa: bola na mao */
        b[0].in = 1; fallT[0] = 0; b[0].x = (gmode == GM_BR) ? TCX : HEADB; b[0].y = TCY;
        b[0].vx = b[0].vy = 0; b[0].z = b[0].vz = 0; pocketed[0] = 0;
        state = S_PLACE;
        setmsg("BRANCA NA CACAPA - BOLA NA MAO");
    }
}

static void resolve(void)
{
    int i, foul, ownPocket = 0;

    overNote[0] = 0;
    if (batOn && cur == batFor) batOn = 0;               /* MORCEGOS: somem quando o adversario termina a tacada */
    for (i = 1; i < 16; i++) {
        if (graveIn[i]) { graveIn[i] = 0; respot(i, graveOX[i], graveOY[i]); }     /* COVA: a bola volta ao lugar de origem */
        if (pocketed[i]) { potLog[potN & 31] = i; potN++; }                          /* cemiterio: lembra das bolas encacapadas */
    }
    tmNow = tmArmed && tmSnap; tmArmed = 0;
    abilKind = AB_NONE; abilT = 0; fricMul = 1.0f; pockMul = 1.0f;
    if (tmNow) {                                      /* MESTRE DO TEMPO: qualquer jogada pode ser desfeita */
        const char *nt = pocketed[0] ? "A BRANCA CAIU NA CACAPA" : (pocketed[8] ? "A BOLA 8 CAIU NA CACAPA" :
                         (firstHit < 0 ? "NAO TOCOU EM NENHUMA BOLA" : "A JOGADA TERMINOU"));
        if (tmOffer(nt, 0)) return;
    }
    if (blkN > 0 && cur != blkOwner && !(runOn && runBoss == 0)) { blkN = 0; setmsg("CONSTRUTOR: BLOCOS DESMONTADOS"); }   /* os blocos duram ate o fim da jogada do adversario */
    if (lockBall > 0 && cur != lockOwner) lockBall = 0;     /* POLICIAL: a prisao dura ate o fim da jogada do adversario */
    sirenT[cur] = 0;                                  /* POLICIAL: a sirene vale so para esta jogada */
    if (chiqOn && cur != chiqOwner) chiqOn = 0;       /* CHAPOLIN: a chiquitolina dura ate o fim da jogada do adversario */
    if (cornBall > 0) {                               /* CHAPOLIN: a corneta dura so 1 rodada (ate o fim da jogada do adversario), depois a bola volta ao normal */
        if (!b[cornBall].in) cornBall = 0;
        else if (cur != cornOwner) { cornBall = 0; setmsg("CORNETA ACABOU: BOLA LIBERADA"); }
    }
    ghostSettle(ghostBall); ghostBall = 0;            /* COVEIRO: a ressuscitada volta ao normal (so na proxima rodada ela tem fisica) */
    if (training) { resolveTrain(); return; }
    if (gmode == GM_BR) { resolveBR(); return; }
    if (gmode == GM_PARIMPAR) { resolvePI(); return; }

    if (pocketed[8]) {
        int ok = gAtStart >= 0 && countGroup(gAtStart) == 0 && !pocketed[0];
        int wrongPk = ok && callShotPk >= 0 && pk8 != callShotPk;      /* MESTRE: a 8 caiu fora da cacapa cantada */
        if (wrongPk) ok = 0;
        if (!ok && FORGIVE_ON(abilForgive)) {              /* PRESENTE / NOVA VIDA: devolve a bola 8 e perdoa */
            respot(8, FOOTX, TCY);
            endTurn(1, 0);
            return;
        }
        if (wrongPk) strcpy(overNote, "BOLA 8 NA CACAPA ERRADA");
        winner = ok ? cur : 1 - cur;
        (mode == 0 ? winsBot : winsVs)[winner]++;
        shopAward(winner);
        state = S_OVER;
        return;
    }
    foul = pocketed[0] || firstHit < 0;
    if (!foul && gAtStart >= 0) {
        int fg = ballGroup(firstHit);
        if (fg != gAtStart && !(fg == 2 && startOwnLeft == 0)) foul = 1;
    }
    if (!foul && gAtStart < 0 && firstHit == 8) foul = 1;

    if (gmode == GM_SUDDEN && !foul) {                /* MORTE SUBITA: a primeira bola encacapada sem falta vence */
        for (i = 1; i < 16; i++)
            if (i != 8 && pocketed[i]) { strcpy(overNote, "MORTE SUBITA"); endGame(cur); return; }
    }
    if (gmode == GM_RACE && !foul) {                  /* CORRIDA DE 3: o primeiro a encacapar 3 bolas (sem falta) vence */
        for (i = 1; i < 16; i++)
            if (i != 8 && pocketed[i]) { raceCnt[cur]++; ownPocket = 1; }
        if (raceCnt[cur] >= 3) { strcpy(overNote, "CORRIDA DE 3"); endGame(cur); return; }
    }
    if (!foul && grp[cur] < 0 && gmode != GM_RACE) {
        for (i = 1; i < 16; i++)
            if (pocketed[i]) { grp[cur] = ballGroup(i); grp[1-cur] = 1 - grp[cur]; break; }
    }
    if (grp[cur] >= 0)
        for (i = 1; i < 16; i++)
            if (pocketed[i] && ballGroup(i) == grp[cur]) ownPocket = 1;

    endTurn(foul, ownPocket);
}

