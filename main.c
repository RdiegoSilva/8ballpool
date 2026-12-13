/* 8 Ball Reis (PS2) - arquivo principal.
 * O jogo e compilado como UMA unidade (main.c): as partes abaixo sao incluidas na ordem, como se fossem um arquivo so.
 * A ordem importa (funcoes static precisam ser definidas antes do uso). Veja a secao "Estrutura do codigo" no README.md. */
#include "src/config.inc"      /* Configuracao, constantes, camera e tabelas de dados */
#include "src/gfx.inc"      /* Desenho basico, antisserrilhado, fonte e medidor de FPS */
#include "src/balls_replay.inc"      /* Bolas 3D com textura e replay da ultima bola */
#include "src/logic.inc"      /* Logica do jogo e tela de versus (dados) */
#include "src/shop_save.inc"      /* Loja: moedas, itens e save no memory card */
#include "src/liga_slots.inc"      /* Liga dos 21 (series, copas, Mundial) e slots de salvar/carregar */
#include "src/bot_input.inc"      /* BOT (IA do adversario) e entrada do controle */
#include "src/tables.inc"      /* Desenho do jogo e mesas tematicas */
#include "src/table_preview.inc"      /* Previa da mesa e desenhos auxiliares */
#include "src/characters.inc"      /* Personagens e personalizacao (MEU PERSONAGEM) */
#include "src/menus.inc"      /* Menu animado, visual dos menus, fim de jogo, configurar partida, torneio, seletor */
#include "src/run_liga_ui.inc"      /* SINUCA RUN e telas da Liga */
#include "src/setup_options.inc"      /* Seletor de modo, opcoes e chaveamento do torneio */
#include "src/shop_ui.inc"      /* Loja: efeitos e tela da loja */
#include "src/game_screens.inc"      /* Menu inicial, pausa, moeda, tela de versus, 1a pessoa e habilidades */

/* ---------- main ---------- */
int main(int argc, char *argv[])
{
    u32 in, prev = 0, pressed, p0, p1;
    int i;

    SifInitRpc(0);
    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:PADMAN", 0, NULL);
    shopInit();                                    /* LOJA: carrega moedas e itens do memory card */
    padInit(0);
    padPortOpen(0, 0, padbuf0);
    padPortOpen(1, 0, padbuf1);
    musicInit(argc > 0 ? argv[0] : NULL);          /* player de musicas (USB / pasta do jogo) */
    musicSetVolume(volLvl);

    g = gsKit_init_global_custom(1024 * 1024, 256 * 1024);   /* buffer maior: o menu de tacos desenha muita coisa num quadro so */
    g->ZBuffering = GS_SETTING_OFF;
    g->DoubleBuffering = GS_SETTING_ON;
    g->PrimAlphaEnable = GS_SETTING_ON;
    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC,
                D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);
    gsKit_init_screen(g);
    gsKit_mode_switch(g, GS_ONESHOT);
    gsKit_set_test(g, GS_ZTEST_OFF);
    gsKit_set_primalpha(g, GS_SETREG_ALPHA(0, 1, 0, 1, 0), 0);
    fm = gsKit_init_fontm();
    gsKit_fontm_upload(g, fm);
#if USE_TEXTURE_BALLS
    initBallTex();
#endif
    initFontTex();                                 /* fonte nitida com contorno (se falhar, usa a fonte padrao) */
#if GFX_MIP && USE_TEXTURE_BALLS
    initBallTex2();                                /* atlas fino das bolas (opcional: so se sobrar VRAM) */
#endif
    OX = (g->Width  - 640) / 2.0f; if (OX < 0) OX = 0;
    OY = (g->Height - 448) / 2.0f; if (OY < 0) OY = 0;
    menuInit();
    splashScreen();
    menuInit();

    for (;;) {
#if DEBUG_FPS
        { unsigned int t0 = dbgNow(); musicUpdate(); dbgMusic(dbgNow() - t0); }
#else
        musicUpdate();
#endif
        {   /* tempo do quadro (1.0 = 60 FPS). Se a musica/USB atrasar o quadro, a mira anda proporcional e nao fica lenta */
            static unsigned int fkLast; static int fkInit;
            unsigned int nowc = frameClock();
            if (fkInit) { frameK = (nowc - fkLast) / 4915200.0f; if (frameK < 1.0f) frameK = 1.0f; if (frameK > 3.0f) frameK = 3.0f; }
            fkInit = 1; fkLast = nowc;
            aaAdapt();
        }
        p0 = readpad(0);
        p1 = (mode == 1 || (tourney && tDuo) || state == S_MENU || state == S_OPTS || state == S_SETUP || state == S_NAME || state == S_PLAYER || state == S_BRACKET || state == S_SHOP) ? readpad(1) : 0;
        if (state == S_MENU || state == S_OVER || state == S_VS || state == S_REPLAY || state == S_CREDITS || state == S_OPTS || state == S_SETUP || state == S_NAME || state == S_PLAYER || state == S_BRACKET || state == S_SHOP) in = p0 | p1;
        else if (mode == 1) in = p0 | p1;
        else in = (cur == 0) ? ((tourney && tSeat) ? p1 : p0) : 0;
        if (paused || toss) in = p0 | p1;
        else if (state == S_AIM || state == S_ROLL || state == S_PLACE || state == S_TAKE || state == S_STRIKE)
            in |= (p0 | ((tourney && tSeat) ? p1 : 0)) & PAD_START;
        {   /* ANALOGICO: o direcional continua valendo. Stick esquerdo = mira / mover a bola / menus; direito = efeito */
            int rd1 = (mode == 1 || state == S_MENU || state == S_OPTS || state == S_SETUP || state == S_NAME || state == S_PLAYER || state == S_BRACKET || state == S_SHOP);
            int all = paused || mode == 1 || state == S_MENU || state == S_OVER || state == S_CREDITS || state == S_OPTS ||
                      state == S_SETUP || state == S_NAME || state == S_PLAYER || state == S_BRACKET || state == S_SHOP;
            float jx = 0.0f, jy = 0.0f, kx = 0.0f, ky = 0.0f;
            if (all || cur == 0) { int k0 = (!all && tourney && tSeat) ? 1 : 0; jx = stX[k0]; jy = stY[k0]; kx = rsX[k0]; ky = rsY[k0]; }
            if (all && rd1) {
                if (fabsf(stX[1]) + fabsf(stY[1]) > fabsf(jx) + fabsf(jy))   { jx = stX[1]; jy = stY[1]; }
                if (fabsf(rsX[1]) + fabsf(rsY[1]) > fabsf(kx) + fabsf(ky)) { kx = rsX[1]; ky = rsY[1]; }
            }
            if (jx > 1.0f) jx = 1.0f;
            if (jx < -1.0f) jx = -1.0f;
            if (jy > 1.0f) jy = 1.0f;
            if (jy < -1.0f) jy = -1.0f;
            if (kx > 1.0f) kx = 1.0f;
            if (kx < -1.0f) kx = -1.0f;
            if (ky > 1.0f) ky = 1.0f;
            if (ky < -1.0f) ky = -1.0f;
            {   /* fora da mira e da bola na mao o stick vira direcional (histerese: liga em 0.6, so desliga abaixo de 0.45 = nao pisca) */
                static u32 sd;
                if (paused || (state != S_AIM && state != S_PLACE)) {
                    if (jx < -0.6f) sd |= PAD_LEFT;  else if (jx > -0.45f) sd &= ~PAD_LEFT;
                    if (jx >  0.6f) sd |= PAD_RIGHT; else if (jx <  0.45f) sd &= ~PAD_RIGHT;
                    if (jy < -0.6f) sd |= PAD_UP;    else if (jy > -0.45f) sd &= ~PAD_UP;
                    if (jy >  0.6f) sd |= PAD_DOWN;  else if (jy <  0.45f) sd &= ~PAD_DOWN;
                    in |= sd;
                } else sd = 0;
            }
            anX += (jx - anX) * 0.4f;  if (jx == 0.0f && fabsf(anX) < 0.02f) anX = 0.0f;      /* suaviza: a mira desliza */
            anY += (jy - anY) * 0.4f;  if (jy == 0.0f && fabsf(anY) < 0.02f) anY = 0.0f;
            anRX += (kx - anRX) * 0.4f; if (kx == 0.0f && fabsf(anRX) < 0.02f) anRX = 0.0f;
            anRY += (ky - anRY) * 0.4f; if (ky == 0.0f && fabsf(anRY) < 0.02f) anRY = 0.0f;
        }
        {   /* ANTI DUPLO CLIQUE: botao que "pisca" (contato do pad/ruido) por menos de 40 ms nao conta como soltar e apertar de novo.
               So vale para o CLIQUE (pressed); 'in' fica cru, entao segurar/mirar continua igual */
            static u32 dbHeld; static unsigned int dbSeen[16];
            unsigned int nowc = frameClock(); int kk;
            for (kk = 0; kk < 16; kk++) {
                u32 m = 1u << kk;
                if (in & m) { dbSeen[kk] = nowc; dbHeld |= m; }
                else if ((dbHeld & m) && (nowc - dbSeen[kk]) > 11800000u) dbHeld &= ~m;     /* 40 ms a 294,9 MHz */
            }
            pressed = dbHeld & ~prev;
            prev = dbHeld;
        }
        {                                                 /* sons de menu */
            int ui = paused || state == S_MENU || state == S_OPTS || state == S_SETUP || state == S_NAME || state == S_PLAYER ||
                     state == S_BRACKET || state == S_SHOP || state == S_CUES || state == S_CREDITS || state == S_OVER || state == S_TAKE || state == S_VS;
            if (ui) {
                if (pressed & (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT | PAD_L1 | PAD_R1)) SFX(SFX_MOVE, 60);
                if (pressed & (PAD_CROSS | PAD_START)) SFX(SFX_OK, 70);
                else if (pressed & (PAD_CIRCLE | PAD_SELECT)) SFX(SFX_BACK, 60);
            } else if (state == S_PLACE && (pressed & PAD_CROSS)) SFX(SFX_OK, 60);
        }
        menuT++;
        if (state == S_OVER) overT++;
        if (state == S_MENU || state == S_CREDITS || state == S_OPTS || state == S_SETUP || state == S_NAME || state == S_PLAYER || state == S_BRACKET || state == S_SHOP) menuUpdate();

        if (duo && !toss && (state == S_AIM || state == S_PLACE) && cur != lastCur) {     /* 2x2: reveza a dupla */
            char m[48];
            member[lastCur] ^= 1; duoSwap(lastCur); lastCur = cur;
            sprintf(m, "VEZ DE %s", pname(cur)); setmsg(m);
        }
        if (toss && state == S_AIM) tossInput(pressed);
        else if (paused) pauseInput(pressed);
        else if ((pressed & PAD_START) && (state == S_AIM || state == S_ROLL || state == S_PLACE ||
                                           state == S_TAKE || state == S_STRIKE)) pauseOpen();
        else switch (state) {
        case S_MENU:
            if (runOn) runLeave();
            if (lgOn) ligaLeave();
            if (csEd) { edInput(pressed); break; }
            if (pScr == 1) { if (pressed & (PAD_CIRCLE | PAD_TRIANGLE)) pScr = 0; break; }
            prCheck();
            if (pressed & PAD_TRIANGLE) { pScr = 1; break; }
            if (pressed & (PAD_LEFT | PAD_UP))    menuSel = MENU_ORD[(menuSlot(menuSel) + 8) % 9];
            if (pressed & (PAD_RIGHT | PAD_DOWN)) menuSel = MENU_ORD[(menuSlot(menuSel) + 1) % 9];
            if (pressed & (PAD_CROSS | PAD_START)) {
                if (menuSel == 0) { training = 1; tourney = 0; oppSel = 0; state = S_SETUP; setSel = 0; setStep = 0; }   /* modo treino */
                else if (menuSel == 1) { training = 0; tourney = 0; state = S_SETUP; setSel = 0; setStep = 0; }
                else if (menuSel == 2) { training = 0; tourney = 1; oppSel = 0; duoSel = 0; state = S_SETUP; setSel = 0; setStep = 0; }   /* torneio */
                else if (menuSel == 3) { state = S_PLAYER; plSel = musicCur() > 0 ? musicCur() : 0; }
                else if (menuSel == 4) shopOpen();
                else if (menuSel == 6) { csEd = 1; csEdLin = 0; }
                else if (menuSel == 7) runStart();                                                  /* SINUCA RUN */
                else if (menuSel == 8) ligaOpen();                                                  /* LIGA DOS 21 */
                else { state = S_OPTS; optSel = 0; }
            }
            break;

        case S_OPTS:
            optInput(pressed);
            break;

        case S_PLAYER:
            if (playerInput(pressed)) { pauseView = 0; state = S_MENU; }
            break;

        case S_SETUP:
            setupInput(pressed);
            break;

        case S_NAME:
            nameInput(pressed);
            break;

        case S_BRACKET:
            bracketInput(pressed);
            break;

        case S_SHOP:
            shopInput(pressed);
            break;

        case S_CREDITS:
            if (pressed & (PAD_CROSS | PAD_CIRCLE | PAD_START)) state = S_OPTS;
            break;

        case S_AIM:
            if (!eightCall()) { callPk = -1; callManual = 0; callAnn = 0; }       /* MESTRE: so na tacada da bola 8 */
            else if (!isBot()) {
                if (!callManual) callPk = eightBestPocket();
                if (!callAnn) { callAnn = 1; setmsg("BOLA 8: ESCOLHA A CACAPA (L3/R3)"); }
                if (pressed & (PAD_R3 | PAD_L3)) {
                    callPk = (callPk + ((pressed & PAD_R3) ? 1 : 5)) % 6; callManual = 1;
                    { char cb[64]; sprintf(cb, "CACAPA DA 8: %s", PK_NAME[callPk]); setmsg(cb); }
                    SFX(SFX_OK, 70);
                }
            }
            if (!isBot()) {
                if (chalkAnim > 0) {                                  /* passando giz: espera a animacao */
                    chalkAnim--;
                    if (chalkAnim == 22) { chalk[cur] = 1.0f; setmsg("GIZ PASSADO NO TACO!"); }
                    break;
                }
                if (hackOn) { fineHold = 0; }                    /* HACK: mira, efeito e pulo travados */
                else {
                if (!charging && ((in & PAD_LEFT) != 0) != ((in & PAD_RIGHT) != 0)) {   /* direcional (travado enquanto a barra enche): comeca fino e acelera aos poucos */
                    float ds;
                    if (dpadHold < 60) dpadHold++;
                    ds = (0.006f + 0.018f * (dpadHold > 30 ? 1.0f : dpadHold / 30.0f)) * frameK;
                    ang += ((in & PAD_RIGHT) ? ds : -ds) * (curse[cur] ? -1.0f : 1.0f);   /* MALDICAO: botoes invertidos */
                } else dpadHold = 0;
                if (!charging && anX != 0.0f) ang += (anX < 0.0f ? -1.0f : 1.0f) * powf(fabsf(anX), 1.5f) * 0.032f * frameK * (curse[cur] ? -1.0f : 1.0f);   /* analogico: quanto mais inclina, mais gira */
                if (!charging && ((in & PAD_L1) != 0) != ((in & PAD_R1) != 0)) {
                    float st;                                   /* ajuste fino: comeca bem devagar e so acelera um pouco segurando */
                    if (fineHold < 600) fineHold++;
                    st = 0.0007f + (fineHold > 20 ? (fineHold - 20) * 0.00002f : 0.0f);
                    if (st > 0.0028f) st = 0.0028f;
                    st *= frameK;
                    ang += ((in & PAD_R1) ? st : -st) * (curse[cur] ? -1.0f : 1.0f);
                } else fineHold = 0;
                if (in & PAD_L2) { spinSel -= 0.03f * frameK; if (spinSel < -1.0f) spinSel = -1.0f; }
                if (in & PAD_R2) { spinSel += 0.03f * frameK; if (spinSel >  1.0f) spinSel =  1.0f; }
                if (in & PAD_UP)   { spinV += 0.03f * frameK; if (spinV >  1.0f) spinV =  1.0f; }   /* rola */
                if (in & PAD_DOWN) { spinV -= 0.03f * frameK; if (spinV < -1.0f) spinV = -1.0f; }   /* puxa */
                if (anRX != 0.0f) { spinSel += anRX * 0.03f * frameK; if (spinSel < -1.0f) spinSel = -1.0f; if (spinSel > 1.0f) spinSel = 1.0f; }   /* stick direito: efeito */
                if (anRY != 0.0f) { spinV -= anRY * 0.03f * frameK; if (spinV < -1.0f) spinV = -1.0f; if (spinV > 1.0f) spinV = 1.0f; }
                }
                if (!charging) {
                    if ((pressed & PAD_CROSS) && curAb() == AB_ILUSIONISTA && ilOpen && ilSel == 0 && abilArm) trocaDo();   /* TROCA: X teleporta (nao atira) */
                    else if ((pressed & PAD_CROSS) && hackOn) { pwr = hackPow; startStrike(hackPow); }          /* HACK: X atira na forca ideal exata */
                    else if (pressed & PAD_CROSS) { charging = 1; pwr = 0; barDir = 1.0f; }
                    else if (pressed & PAD_SELECT) { if (hackOn) setmsg("HACK ATIVO: TACO TRAVADO"); else openCueMenu(); }
                    else if ((pressed & PAD_TRIANGLE) && hackOn) setmsg("HACK ATIVO: MIRA TRAVADA");
                    else if (pressed & PAD_TRIANGLE) {
                        jumpArm = !jumpArm;
                        setmsg(jumpArm ? "PULO ATIVADO: A BRANCA VAI PULAR" : "PULO DESLIGADO");
                    }
                    else if (pressed & PAD_SQUARE) {
                        if (curAb() == AB_MARRETA && chOpen && chSel == 0 && abilArm) {   /* CHAPOLIN: QUADRADO troca a bola que sera paralisada */
                            char tb2[48];
                            int nt = cornNext(copTgt, 1);
                            if (nt > 0) copTgt = nt;
                            sprintf(tb2, "CORNETA NA BOLA %d", copTgt); setmsg(tb2);
                        }
                        else if (curAb() == AB_ILUSIONISTA && ilOpen && ilSel <= 1 && abilArm) {   /* ILUSIONISTA: QUADRADO troca a bola da TROCA / da CARTOLA */
                            char tb2[48];
                            if (ilSel == 0) { int nt = ilNext(ilTgt, 1); if (nt > 0) ilTgt = nt; sprintf(tb2, "TROCA COM A BOLA %d", ilTgt); }
                            else            { int nt = hatNext(copTgt, 1); if (nt > 0) copTgt = nt; sprintf(tb2, "CARTOLA NA BOLA %d", copTgt); }
                            setmsg(tb2);
                        }
                        else if (curAb() == AB_CONSTRUTOR && conOpen && conSel == 0 && abilArm) {   /* CONSTRUTOR: QUADRADO troca a bola da parede */
                            char tb2[48];
                            int nt = copNext(copTgt, 1);
                            if (nt > 0) copTgt = nt;
                            sprintf(tb2, "PAREDE NA BOLA %d", copTgt); setmsg(tb2);
                        }
                        else if (curAb() == AB_POLICIAL && copOpen && copSel == 0 && abilArm) {   /* POLICIAL: QUADRADO troca a bola que sera presa */
                            char tb2[48];
                            int nt = copNext(copTgt, 1);
                            if (nt > 0) copTgt = nt;
                            sprintf(tb2, "ALGEMAS NA BOLA %d", copTgt); setmsg(tb2);
                        }
                        else if (chalk[cur] < 0.97f) { chalkAnim = 50; SFX(SFX_CHALK, 70); }
                        else setmsg("O TACO JA ESTA COM GIZ");
                    }
                    else if (pressed & PAD_CIRCLE) useAbility();
                } else {
                    pwr += barDir * cueBarSpeed(curCue()) * (hackOn ? 0.6f : 1.0f) * ((rvFastL && mode == 0 && !training && cur == 0) ? 1.25f : 1.0f) * frameK;   /* sobe e desce sozinha (HACK: mais lenta) */
                    if (pwr >= 1.0f) { pwr = 1.0f; barDir = -1.0f; }
                    if (pwr <= 0.0f) { pwr = 0.0f; barDir = 1.0f; }
                    if (pressed & PAD_CIRCLE) { charging = 0; pwr = 0; }
                    else if (pressed & PAD_CROSS) {
                        charging = 0;
                        if (hackOn && fabsf(pwr - hackPow) <= 0.06f) pwr = hackPow;   /* HACK: ima na forca ideal */
                        if (pwr > 0.05f) startStrike(pwr); else pwr = 0;
                    }
                }
            } else {
                botTimer++;
                if (botTimer == BOT_DELAY[botLevel]) { botPlan(); botPlanned = 1; }
                if (botPlanned) {
                    float d = normAng(botAng - ang);
                    if (fabsf(d) > 0.04f) ang += d > 0 ? 0.04f : -0.04f;
                    else {
                        ang = botAng;
                        if (botTimer > BOT_DELAY[botLevel] + 40) {
                            pwr += 0.02f;
                            if (pwr >= botPow) startStrike(botPow);
                        }
                    }
                }
            }
            break;

        case S_CUES:
            {
                int p = catPos(cueMenuSel), t = catTab(p);
                if (pressed & PAD_UP)   cueMenuSel = CAT[p > CATT_S[t] ? p - 1 : CATT_S[t + 1] - 1];
                if (pressed & PAD_DOWN) cueMenuSel = CAT[p < CATT_S[t + 1] - 1 ? p + 1 : CATT_S[t]];
                if (pressed & (PAD_LEFT | PAD_L1))  cueMenuSel = CAT[CATT_S[(t + NCATT - 1) % NCATT]];
                if (pressed & (PAD_RIGHT | PAD_R1)) cueMenuSel = CAT[CATT_S[(t + 1) % NCATT]];
            }
            if (pressed & PAD_CROSS) {
                char tb[48];
                if (cueMenuSel == CUE_SECRETO && !superCue) { setmsg("BLOQUEADO: USE A SENHA"); break; }
                cueSel[cur] = cueMenuSel;
                sprintf(tb, "TACO: %s", CUES[cueMenuSel].name);
                setmsg(tb);
                state = cueRet;
            } else if (pressed & (PAD_CIRCLE | PAD_SELECT)) state = cueRet;
            break;

        case S_REWIND:
            if (pressed & (PAD_LEFT | PAD_RIGHT)) tmSel = !tmSel;
            if (pressed & PAD_CIRCLE) tmSel = 1;
            if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
                if (tmSel == 0) {                                   /* SIM: volta a mesa para antes da tacada */
                    memcpy(b, tmB, sizeof(b)); grp[0] = tmGrp[0]; grp[1] = tmGrp[1];
                    memset(pocketed, 0, sizeof(pocketed)); memset(fallT, 0, sizeof(fallT));
                    firstHit = -1; b[0].vx = b[0].vy = 0; pwr = 0; charging = 0; abilArm = 0; graveOpen = 0; hackOn = 0;
                    abilKind = AB_NONE; abilT = 0; fricMul = 1.0f; pockMul = 1.0f; abilForgive = 0; abilExtra = 0; memset(graveIn, 0, sizeof(graveIn)); buryBall = 0; buryT = 0;
                    overNote[0] = 0; botTimer = 0; botPlanned = 0; state = S_AIM;
                    setmsg("VOLTOU NO TEMPO! JOGUE DE NOVO");
                } else {                                            /* NAO: a jogada vale; resolve normalmente */
                    tmSnap = 0; tmArmed = 0; tmNow = 0;
                    resolve(); repMaybeStart();
                }
                tmSnap = 0;
            }
            break;

        case S_STRIKE:
            strikeK++;
            if (strikeK >= STRIKEN) shoot(strikePwr);
            break;

        case S_ROLL:
            for (i = 0; i < 8; i++) stepPhysics((1.0f / 60.0f) / 8.0f);
            for (i = 0; i < 16; i++)
                if (b[i].in && (b[i].vx != 0 || b[i].vy != 0)) spinBall(i, 1.0f / 60.0f);
            {
                int mv = 0, fl = 0;
                for (i = 0; i < 16; i++) {
                    if (b[i].in && (b[i].vx != 0 || b[i].vy != 0 || b[i].z > 0.0f)) mv = 1;
                    if (fallT[i] > 0) fl = 1;
                }
                repRecord();
                if (!mv && !fl) { resolve(); repMaybeStart(); }
            }
            break;

        case S_REPLAY:
            repUpdate(pressed);
            break;

        case S_PLACE:
            if (!isBot()) {
                if (in & PAD_LEFT)  b[0].x -= 2 * frameK;
                if (in & PAD_RIGHT) b[0].x += 2 * frameK;
                if (in & PAD_UP)    b[0].y -= 2 * frameK;
                if (in & PAD_DOWN)  b[0].y += 2 * frameK;
                b[0].x += anX * 2.6f * frameK; b[0].y += anY * 2.6f * frameK;           /* analogico: movimento suave */
                if (b[0].x < TX0+BALL_R) b[0].x = TX0+BALL_R;
                if (b[0].x > TX1-BALL_R) b[0].x = TX1-BALL_R;
                if (b[0].y < TY0+BALL_R) b[0].y = TY0+BALL_R;
                if (b[0].y > TY1-BALL_R) b[0].y = TY1-BALL_R;
                if ((pressed & PAD_CROSS) && validPlace(b[0].x, b[0].y)) { state = S_AIM; pwr = 0; }
                else if (pressed & PAD_SELECT) openCueMenu();
            } else {
                if (++botTimer > 40) {
                    int tries;
                    b[0].x = HEADB; b[0].y = TCY;
                    for (tries = 0; tries < 500 && !validPlace(b[0].x, b[0].y); tries++) {
                        b[0].x = TX0 + BALL_R + (rnd() % (int)(TX1 - TX0 - 2*BALL_R));
                        b[0].y = TY0 + BALL_R + (rnd() % (int)(TY1 - TY0 - 2*BALL_R));
                    }
                    state = S_AIM; botTimer = 0; botPlanned = 0; pwr = 0;
                }
            }
            break;

        case S_TAKE:
            msgTimer = 60;
            if (!isBot()) {
                if (pressed & PAD_LEFT)  takeMove(-1, 0);
                if (pressed & PAD_RIGHT) takeMove(1, 0);
                if (pressed & PAD_UP)    takeMove(0, -1);
                if (pressed & PAD_DOWN)  takeMove(0, 1);
                if (pressed & PAD_CROSS) takeConfirm();
            } else {
                botTimer++;
                if (botTimer == BOT_DELAY[botLevel]) botTakePick();
                if (botTimer > BOT_DELAY[botLevel] + 40) takeConfirm();
            }
            break;

        case S_VS:                                        /* tela de versus: X/START comeca (depois de uma pausinha), ou sozinha em 5 s */
            vsT++;
            if (vsT >= VS_LEN || (vsT > 15 && (pressed & (PAD_CROSS | PAD_START)))) {
                state = S_AIM; botTimer = 0; botPlanned = 0; msgTimer = 150;
            }
            break;

        case S_OVER:
            if (runOn) { runOverInput(pressed); break; }                      /* SINUCA RUN */
            if (lgOn) { ligaInput(pressed); break; }                           /* LIGA DOS 21 */
            if (tourney) { if (pressed & (PAD_CROSS | PAD_START)) tourneyAfter(); }
            else if (pressed & PAD_CROSS) { rs += 7919 + menuT; vsBegin(mode); }
            else if (pressed & PAD_START) { menuInit(); state = S_MENU; }
            break;
        }

        if (batWait && cur == batFor && (state == S_AIM || state == S_PLACE)) {   /* MORCEGOS chegam na vez do adversario */
            batWait = 0; spawnBats(); batOn = 1;
            setmsg("MORCEGOS NA MESA!");
        }
        {   /* inicio de cada jogada (vinda do fim da tacada, da bola na mao ou da bola tirada): a mira ja aponta para uma bola sua */
            static int prevSt = -1;
            if (state == S_AIM && prevSt != S_AIM && prevSt != S_CUES && prevSt != S_REWIND && !isBot() && !paused) autoAim();
            if (state == S_AIM && prevSt != S_AIM && isBot() && rvMsg[0]) { setmsg(rvMsg); rvMsg[0] = 0; }   /* RIVAL: provoca na vez dele */
            prevSt = state;
        }
        /* tempo por jogada (so no versus): passou o tempo, perde a vez */
        {
            int inTurn = (state == S_AIM || state == S_PLACE || state == S_TAKE || state == S_CUES) && !isBot();   /* torneio: o relogio so corre nas jogadas do jogador */
            if (!(turnSecs() && (mode == 1 || tourney || lgOn))) { turnReset = 1; turnT = -1; }
            else if (!inTurn || toss) turnReset = 1;
            else {
                if (turnReset || cur != turnCur) { turnT = turnSecs() * 60; turnCur = cur; turnReset = 0; }
                if (!paused && --turnT <= 0) {
                    char tb[64];
                    if (state == S_PLACE || (state == S_CUES && cueRet == S_PLACE)) {   /* bola na mao: deixa a branca num lugar valido */
                        int tries;
                        for (tries = 0; tries < 500 && !validPlace(b[0].x, b[0].y); tries++) {
                            b[0].x = TX0 + BALL_R + (rnd() % (int)(TX1 - TX0 - 2*BALL_R));
                            b[0].y = TY0 + BALL_R + (rnd() % (int)(TY1 - TY0 - 2*BALL_R));
                        }
                    }
                    sprintf(tb, "TEMPO ESGOTADO! %s PERDE A VEZ", pname(cur));
                    charging = 0; pwr = 0; spinSel = 0; spinV = 0; jumpArm = 0; chalkAnim = 0; abilArm = 0; graveOpen = 0; hackOn = 0;
                    cur = 1 - cur; state = S_AIM; botTimer = 0; botPlanned = 0;
                    turnCur = cur; turnT = turnSecs() * 60;
                    setmsg(tb);
                }
            }
        }

        {                                                 /* fim de partida: jingle de vitoria ou derrota */
            static int lastSt = -1;
            if (state == S_OVER && lastSt != S_OVER) SFX((mode == 1 || winner == 0) ? SFX_WIN : SFX_LOSE, 90);
            lastSt = state;
        }

        /* animacoes por frame: barra de forca, bolas na cacapa, taco */
        {
            float target = (state == S_STRIKE) ? strikePwr : pwr;
            if (state == S_MENU || state == S_OVER) target = 0;
            if (barLevel < target) barLevel = target;
            else { barLevel -= 0.04f; if (barLevel < target) barLevel = target; }
            for (i = 0; i < 16; i++) if (fallT[i] > 0) fallT[i]--;
            if (follow > 0) follow--;
            if (abilFx > 0) abilFx--;
            if (trocaT > 0) trocaT--;
            pfxUpdate();
        }

        gsKit_clear(g, GS_SETREG_RGBAQ(0x10, 0x10, 0x18, 0x80, 0x00));
        gsKit_prim_sprite(g, 0, 0, (float)g->Width, (float)g->Height, 1, COL(16, 16, 24));
        draw();
        saveIconDraw();
#if DEBUG_FPS
        dbgDraw(); dbgFrameEnd();
#endif
        gsKit_queue_exec(g);
        gsKit_sync_flip(g);
    }
    return 0;
}
