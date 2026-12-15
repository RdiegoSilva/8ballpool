/* 8 BALL REIS para PS2 - PS2SDK + gsKit + libpad
 * Modos: 1 jogador (vs BOT, 4 niveis) e 2 jogadores (dois controles).
 * Criador: Diego Reis | Versao 2.3.0
 * Controles na mira:  Esq/Dir = girar | L1/R1 = ajuste fino
 *                     X = a barra de forca (esquerda) sobe e desce sozinha,
 *                         X de novo = tacada | O = cancelar a tacada
 *                     L2/R2 = efeito lateral | CIMA/BAIXO = rola/puxa
 *                     TRIANGULO = pulo da bola branca | SELECT = trocar de taco
 * Bola na mao:        direcional move a bola branca, X confirma
 */
#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <libpad.h>
#ifndef USE_MEMCARD
#define USE_MEMCARD 1   /* 1 = salva moedas e itens da LOJA no memory card 1 (usa funcoes POSIX em mc0:, sem biblioteca extra); 0 = nao salva */
#endif
#if USE_MEMCARD
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#endif
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "music.h"

#define BALL_R     8.5f                       /* raio das bolas (original 8): bolas um pouco maiores */
#define TX0   64.0f                      /* mesa maior (era 70..598 x 100..364): agora 64..604 x 86..364 */
#define TX1   604.0f
#define TY0   86.0f
#define TY1   364.0f
#define TCX   ((TX0 + TX1) * 0.5f)
#define TCY   ((TY0 + TY1) * 0.5f)
#define HEADX (TX0 + (TX1 - TX0) * 0.25f)
#define FOOTX (TX0 + (TX1 - TX0) * 0.75f)
#define MAXV  1200.0f                     /* velocidade maxima da branca (era 640): bolas bem mais rapidas */
#define FRIC_K 0.55f                      /* atrito proporcional a velocidade (era 0.6) */
#define FRIC_C 20.0f                      /* atrito constante (era 24) */
#define OLD_MAXV 640.0f                   /* fisica antiga: so o bot usa, para manter a mesma distancia de tacada */
#define OLD_FRIC_K 0.6f
#define OLD_FRIC_C 24.0f

enum { S_MENU, S_AIM, S_ROLL, S_PLACE, S_OVER, S_STRIKE, S_CUES, S_CREDITS, S_SETUP, S_NAME, S_TAKE, S_PLAYER, S_OPTS, S_BRACKET, S_REWIND, S_SHOP, S_REPLAY, S_VS };
enum { GM_8BALL, GM_BR, GM_MINI, GM_SUDDEN, GM_RACE, GM_DUEL, GM_PARIMPAR, NGM };            /* modos de sinuca (MINI e MORTE SUBITA usam as regras da bola 8) */
/* PAR OU IMPAR: bolas 2 a 15 (sem a 1). Pares (2,4,...,14) x Impares (3,5,...,15); a 8 e uma bola par comum (nao e a bola final).
   IS8(k): "k e a bola 8 especial (a final)?" - sempre 0 neste modo */
#define IS8(k) ((k) == 8 && gmode != GM_PARIMPAR)
#define APEX   (gmode == GM_PARIMPAR ? 2 : 1)           /* bola da ponta do triangulo (a quebra mira nela) */
static const char *GMN[NGM] = { "BOLA 8", "SINUCA BRASILEIRA", "BOLA 8 MINI", "MORTE SUBITA", "CORRIDA DE 3", "BOLA 8 DUELO", "PAR OU IMPAR" };

typedef struct { float x, y, vx, vy; int in; float z, vz; } Ball;   /* z/vz: altura no pulo */

static GSGLOBAL *g;
static GSFONTM  *fm;
static float OX, OY;

static char padbuf0[256] __attribute__((aligned(64)));
static char padbuf1[256] __attribute__((aligned(64)));

static Ball b[16];
static int state = S_MENU, mode = 0, menuSel = 1;
static int cur, grp[2], breakShot, charging;
static float ang, pwr;
static int pocketed[16], firstHit, gAtStart, startOwnLeft;
static int winner, botTimer, botPlanned;
static int gmode = GM_8BALL, tableSel = 27;       /* modo de jogo e mesa escolhidos */
static int colSel[2] = { 1, 2 };                 /* cores das bolas no modo brasileiro */
static char pnames[2][12] = { "JOGADOR 1", "JOGADOR 2" };
static int takeLow;                              /* PAR OU IMPAR: apos uma falta, quem tira so pode tirar a propria bola de menor numero (sem sirene, vale para os dois lados) */
static int takeBlind;                            /* SIRENE: quem tira a bola esta cego e so pode tirar a de menor numero */
static int takeList[16], takeN, takeSel;         /* bolas que podem ser tiradas apos uma falta (brasileira) */
static int timeSel, turnT, turnCur = -1, turnReset = 1;   /* tempo por jogada (versus): 0 = sem tempo */
static const int TIME_SEC[5] = { 0, 15, 20, 25, 30 };
#define NTIMES 5
static char overNote[48];                         /* motivo do fim de jogo */
static int winsBot[2], winsVs[2], training;   /* training: MODO TREINO (sozinho na mesa, sem adversario nem regras) */   /* placar de vitorias (vs bot / versus play) */
static float botAng, botPow;
static char msg[64];
static int msgTimer;

/* torneio mata-mata: 16 jogadores (oitavas, quartas, semifinal, final) ou 8 (sem as oitavas); perdeu, esta fora */
static int tTable = -1;                           /* torneio: mesa da partida atual (muda a cada partida) */
static int tAbil;                                 /* regra do torneio: 1 = com habilidades (voce escolhe o taco), 0 = so taco CLASSICO */
static int tourney, tRound, tOpp, tPM, tRes, tChamp;   /* tRes: 0 antes da partida, 1 avancou, 2 eliminado, 3 campeao */
static int tSlot[5][16], tChar[16];                    /* tSlot[rodada][posicao] = competidor (0 = voce, -1 = ainda nao definido) */
static char tName[16][24];
#define TAB_FINAL 5                              /* mesa especial da final do torneio (indice em TABLES: 5 = PRETA OURO, com efeitos extras na final) */
static int tBig = 1, tN = 16, tRounds = 4, tNewPrize;     /* tBig: 1 = comeca nas OITAVAS (16 jogadores), 0 = nas QUARTAS (8). tN/tRounds: jogadores e fases da chave atual. tNewPrize: ganhou a moldura e o titulo agora */
static int tDuo, tSeat;                                 /* tDuo: amigo no torneio (competidor 1). tSeat: competidor sentado no lugar 0 da partida atual */
static int tCue[2];                                     /* taco de cada jogador humano no torneio */
#define THUM(c) ((c) == 0 || (tDuo && (c) == 1))        /* competidor controlado por gente? */
/* habilidades dos tacos de personagem (O na mira usa a habilidade; recarrega em AB_COOL tacadas) */
enum { AB_NONE, AB_TIRO, AB_CONGELAR, AB_SUGAR, AB_CHAMINE, AB_HACK, AB_FOGO, AB_CORTE, AB_MARE, AB_MARRETA, AB_TEMPO, AB_GRINCH, AB_BAGUNCA, AB_MAREALTA, AB_RASTREIO, AB_IMA, AB_MALDICAO, AB_VIDAS, AB_COVEIRO, AB_ENTERRO, AB_COVA, AB_RESSUS, AB_POLICIAL, AB_PRENDER, AB_SIRENE, AB_CORNETA, AB_CHIQUI, AB_BIONICA, AB_CONSTRUTOR, AB_PAREDE, AB_ENTULHO, AB_ILUSIONISTA, AB_TROCA, AB_CARTOLA, AB_CORINGA, NAB };
static const char *AB_NAME[NAB] = { "", "TIRO", "CONGELAR", "SUGAR", "CHAMINE", "HACK", "FOGO", "CORTE", "MARE", "CHAPOLIN", "TEMPO", "GRINCH", "BAGUNCA", "MARE ALTA", "RASTREIO", "IMA", "MALDICAO", "NOVA VIDA", "COVEIRO", "ENTERRO", "COVA", "RESSUSCITAR", "POLICIAL", "ALGEMAS", "SIRENE", "CORNETA", "CHIQUITOLINA", "MARRETA BIONICA", "CONSTRUTOR", "PAREDE", "ENTULHO", "ILUSIONISTA", "TROCA", "CARTOLA", "CORINGA" };
#define AB_COOL 3
static int abilSel, abilOn = 1, tableAuto;           /* abilSel: BOT/versus 0 = com habilidades, 1 = sem */
static int clsSel, tClassic = 1, onlyClassic;        /* SO TACO PADRAO: clsSel (BOT/versus), tClassic (torneio); onlyClassic = valor da partida em andamento (todos jogam com o taco CLASSICO e SELECT fica bloqueado) */
#define FORGIVE_ON(f) ((f) == 1 || (f) == 4)          /* 1 = PRESENTE (Noel), 4 = NOVA VIDA do Gato (perdoa falta e suicidio e joga de novo) */
static int abilArm, abilKind, abilT, abilFx, abilForgive, hackOn, abilCD[2], grinchOn, abilExtra, rastT = -1, curse[2];   /* curse[p]: MALDICAO do mago sobre o jogador p */   /* grinchOn: a habilidade desta tacada veio do sorteio do Grinch */
#define ENTERRO_SO_ULTIMA 0                           /* 1 = ENTERRO so funciona na sua ultima bola (antes da 8); 0 = qualquer bola */
#define GRAVE_R 12.0f                                 /* raio da COVA (buraco extra no meio da mesa; era 20) */
#define ENTERRO_ALCANCE 340.0f                        /* NERF: distancia maxima ate a cacapa (antes sem limite) */
#define ENTERRO_PUXAO 0.35f                           /* NERF: desvia a bola alvo so 35% em direcao a cacapa na batida (antes 90%) */
#define ENTERRO_COS 0.55f                             /* NERF: so ajuda cacapas mais ou menos a frente da bola (ate ~57 graus); sem cacapa na frente, nao funciona */
#define ENTERRO_GIRO 1.6f                             /* NERF: velocidade da curva depois da batida, em rad/s (antes 7: a bola nunca errava) */
#define ENTERRO_TEMPO 260                             /* NERF: por quantos passos de fisica a bola continua sendo guiada (antes 1500) */
#define ENTERRO_RECARGA 3                             /* o ENTERRO recarrega em 3 tacadas */
static int graveSel, graveOpen, graveOn, graveIn[16], buryBall, buryP, buryT, potLog[32], potN;   /* COVEIRO: poder escolhido, bolas na cova, bola enterrada, cemiterio (bolas encacapadas) */
static float graveOX[16], graveOY[16];                /* COVA: onde cada bola estava antes da tacada */
static const int GV_KIND[3] = { AB_ENTERRO, AB_COVA, AB_RESSUS };
static const char *GV_NAME[3] = { "ENTERRO", "COVA", "RESSUSCITAR" };
/* POLICIAL (lendario): 2 poderes que o jogador escolhe (ALGEMAS, SIRENE). lockBall = bola presa (nao se mexe de jeito nenhum) */
static int raceCnt[2];                                  /* CORRIDA DE 3: bolas encacapadas por jogador */
static char raceBuf[2][16];
static const char *raceTxt(int pl) { sprintf(raceBuf[pl], "%d DE 3", raceCnt[pl]); return raceBuf[pl]; }
static int copSel, copOpen, copTgt, lockBall, lockOwner, sirenT[2], ghostBall;   /* ghostBall: bola ressuscitada (sem fisica ate o fim da jogada) */
static float lockX, lockY;
static const int CP_KIND[2] = { AB_PRENDER, AB_SIRENE };
static const char *CP_NAME[2] = { "ALGEMAS", "SIRENE" };
/* CHAPOLIN (ultra lendario): 3 poderes que o jogador escolhe.
   CORNETA PARALISADORA: uma bola do adversario nao se mexe por 1 rodada (ate o fim da proxima jogada dele)
   PASTILHAS DE CHIQUITOLINA: ate o fim da proxima jogada do adversario, as bolas dele ficam menores, mais lentas e a forca dele cai
   MARRETA BIONICA: nesta tacada as bolas saem mais rapidas e demoram para parar */
#define CHIQ_R    0.70f                               /* tamanho das bolas do adversario sob a CHIQUITOLINA */
#define CHIQ_POW  0.75f                               /* forca da tacada do adversario sob a CHIQUITOLINA */
#define CHIQ_DRAG 1.6f                                /* atrito extra das bolas do adversario (por segundo) */
#define BION_VEL  1.35f                               /* MARRETA BIONICA: velocidade da branca */
#define BION_FRIC 0.40f                               /* MARRETA BIONICA: atrito (menor = demora mais para parar) */
static int chSel, chOpen, cornBall, cornOwner, chiqOn, chiqOwner = -1;
static float cornX, cornY;
/* CONSTRUTOR (lendario): 2 poderes que o jogador escolhe.
   PAREDE: 3 blocos fecham o caminho da bola alvo do adversario ate a cacapa mais proxima (QUADRADO troca a bola)
   ENTULHO: 3 blocos soltos em pontos aleatorios da mesa
   Os blocos so batem nas bolas do ADVERSARIO (as suas atravessam; a branca so atravessa na sua vez) e duram ate o fim da proxima jogada dele. */
#define BLK_MAX 3
#define BLK_H   9.5f                                  /* meio lado do bloco */
static int conSel, conOpen, blkN, blkOwner = -1;
/* ILUSIONISTA (lendario): 3 poderes que o jogador escolhe (O na mira troca).
   TROCA: a branca troca de lugar com uma bola SUA e voce mira de la, na mesma tacada (X teleporta)
   CARTOLA: uma bola do adversario some da mesa e volta na jogada dele, num ponto aleatorio longe das cacapas
   CORINGA: a falta (ou suicidio) desta tacada e perdoada */
static int ilSel, ilOpen, ilTgt, hatBall, hatOwner = -1, trocaT;
static float trocaAX, trocaAY, trocaBX, trocaBY;
static const int IL_KIND[3] = { AB_TROCA, AB_CARTOLA, AB_CORINGA };
static const char *IL_NAME[3] = { "TROCA", "CARTOLA", "CORINGA" };
/* SINUCA RUN (roguelike): corrida de partidas MINI contra BOTs cada vez mais fortes. 3 vidas; depois de cada vitoria voce escolhe 1 de 3 cartas
   que ficam ate o fim da corrida. O taco vem das cartas (o SELECT fica bloqueado). Entrada: QUADRADO no menu inicial */
enum { RC_VIDA, RC_GORDA, RC_RECARGA, RC_GIZ, RC_MOEDAS, RC_T_IL, RC_T_CON, RC_T_POL, RC_T_COV, RC_T_CHA, RC_T_GAT, RC_T_MAG, NRC };
static const char *RC_NAME[NRC] = { "VIDA EXTRA", "CACAPAS GORDAS", "RECARGA RAPIDA", "GIZ ETERNO", "MOEDAS EM DOBRO",
                                    "TACO ILUSIONISTA", "TACO CONSTRUTOR", "TACO POLICIAL", "TACO COVEIRO", "TACO CHAPOLIN", "TACO GATO", "TACO MAGO" };
static const char *RC_D1[NRC] = { "GANHA 1 VIDA", "AS CACAPAS FICAM 20%", "SEUS PODERES RECARREGAM", "O GIZ NUNCA ACABA", "AS MOEDAS DA CORRIDA",
                                  "TROCA, CARTOLA E CORINGA", "PAREDE E ENTULHO", "ALGEMAS E SIRENE", "ENTERRO, COVA E", "CORNETA, CHIQUITOLINA", "NOVA VIDA: NAO PERDE A VEZ", "MALDICAO: A PROXIMA TACADA" };
static const char *RC_D2[NRC] = { "(MAXIMO 5)", "MAIORES NAS SUAS TACADAS", "1 TACADA MAIS RAPIDO", "NAS SUAS TACADAS", "VALEM O DOBRO NO FIM",
                                  "(SUBSTITUI O TACO)", "(SUBSTITUI O TACO)", "(SUBSTITUI O TACO)", "RESSUSCITAR (SUBSTITUI)", "E MARRETA BIONICA", "E A FALTA E PERDOADA", "DELE PODE FALHAR" };
static const int RC_CUE[NRC] = { 0, 0, 0, 0, 0, 34, 33, 31, 30, 17, 29, 28 };
static int runOn, runLives, runWin, runCards, runCue, runPick, runSel, runDead, runPrize, runBest, runOffer[3];
static int runSaveGm, runSaveLvl, runSaveTab, runSaveOpp, runSaved;
#define runHas(c) (runOn && (runCards & (1 << (c))))
/* CHEFES do SINUCA RUN: a cada 3 vitorias o proximo adversario e um chefe com regra propria, anunciada antes da partida */
#define NBOSS 4
static const char *BOSS_NAME[NBOSS] = { "O MURO", "O FANTASMA", "O MAGO GELADO", "O LADRAO" };
static const char *BOSS_RULE[NBOSS] = { "3 BLOCOS DURAM A PARTIDA TODA E SO BATEM EM VOCE", "UMA BOLA DELE SOME NA SUA JOGADA E VOLTA NA DELE",
                                        "ATRITO BAIXISSIMO: AS BOLAS CORREM MUITO", "ROUBA UMA CARTA SUA (VOLTA SE VOCE VENCER)" };
static int runBoss = -1, runStolen = -1, runStolenCue, runBossWon;
/* MAPA DA CORRIDA: 9 andares x 3 colunas; cada no liga ao da mesma coluna e das vizinhas no andar de cima. Chefes nos andares 3, 6 e 9 (o 9 fecha a corrida) */
#define MAP_F 9
#define MAP_C 3
enum { NT_MATCH, NT_ELITE, NT_BOSS, NT_SHOP, NT_REST, NT_EVT };
enum { RS_NONE, RS_MAP, RS_SHOP, RS_REST, RS_EVT, RS_WIN };
static const char *NT_NAME[6] __attribute__((unused)) = { "PARTIDA", "ELITE", "CHEFE", "LOJA", "DESCANSO", "EVENTO" };
static unsigned char runMapT[MAP_F][MAP_C];
static int runPath[MAP_F], runScr, runFloor = -1, runCol, runNodeT, runMapSel, runGold, runPicksLeft, runBossBase;
static int runShopCard[3], runShopSold[3], runRem, runRemSel, runEvt, runEvtDone;
static char runMsg[64];
static const char *EVT_T[4] = { "BAU ESTRANHO", "JOGADOR MISTERIOSO", "ALTAR SOMBRIO", "TREINADOR" };
static const char *EVT_D[4] = { "UM BAU ANTIGO NO CANTO DO BAR", "ELE PROPOE UMA APOSTA RAPIDA", "UM ALTAR PEDE UM SACRIFICIO", "ELE ENSINA UM TRUQUE POR UM PRECO" };
static const char *EVT_A[4] = { "ABRIR O BAU", "APOSTAR 30 MOEDAS", "OFERECER 1 VIDA", "PAGAR 40 MOEDAS" };
static const char *EVT_A2[4] = { "60%: +45 MOEDAS", "50%: GANHA 60", "GANHA 1 CARTA", "GANHA 1 PASSIVA" };
static const char *EVT_B[4] = { "IGNORAR", "RECUSAR", "SAIR", "SAIR" };
/* RIVAL QUE APRENDE: o BOT anota os habitos do jogador (poder favorito, cacapa favorita, quebra forte, forca bruta), provoca e se defende.
   A memoria dele vale enquanto o console estiver ligado (nao e salva no memory card) */
static int rvShots, rvPots, rvBrute, rvHardBreaks, rvPock[6], rvPow[NAB], rvNoted[2], rvLearnAb, rvBlindPk = -1, rvBreakL, rvFastL;
static char rvMsg[64];
#define RV_ON() (mode == 0 && !training && botLevel >= 1 && cur == 0)
static float blkX[BLK_MAX], blkY[BLK_MAX];
static const int CN_KIND[2] = { AB_PAREDE, AB_ENTULHO };
static const char *CN_NAME[2] = { "PAREDE", "ENTULHO" };
static const int CH_KIND[3] = { AB_CORNETA, AB_CHIQUI, AB_BIONICA };
static const char *CH_NAME[3] = { "CORNETA", "CHIQUITOLINA", "MARRETA BIONICA" };
#define LOCKED(i) ((i) > 0 && ((i) == lockBall || (i) == cornBall))   /* bola presa (algemas) ou paralisada (corneta): nada a move */
#define TAB_CEM 25                                    /* indice da mesa CEMITERIO em TABLES */
static float tabPock(void) { return 1.0f; }   /* todas as mesas (inclusive o cemiterio): cacapas e bordas no tamanho padrao da Pool Azul */
static int grinchPend;                                /* poder que o Grinch tem agora (0 = ainda nao sorteado); aparece na tela antes de usar */
static float fricMul = 1.0f, pockMul = 1.0f, hackPow, fxX, fxY;   /* pockMul: CHAMINE aumenta as cacapas */
static float hCandAng[10], hCandPow[10], hCandSc[10];   /* HACK: melhores tacadas encontradas (a mais facil primeiro) */
static int hCandN, hCandI;
static const char *tRoundName(int r) { int left = tRounds - r; return left >= 4 ? "OITAVAS DE FINAL" : (left == 3 ? "QUARTAS DE FINAL" : (left == 2 ? "SEMIFINAL" : "FINAL")); }

/* animacoes: tacada, barra de forca e bolas caindo na cacapa */
#define STRIKEN 6             /* frames da tacada (taco indo ate a bola) */
#define FOLLOWN 10            /* frames do taco depois da tacada */
#define FALLN   34            /* frames da bola caindo na cacapa (entra, bate no fundo, volta e afunda) */
static float barLevel, strikePwr, strikeD0, hitX, hitY;
static int   strikeK, follow;
static int   fallT[16], fallP[16];
static float fallVX[16], fallVY[16];   /* velocidade da bola no instante em que caiu (a queda continua o movimento) */
/* MESTRE DO TEMPO: foto da mesa antes da tacada; se a tacada perder a partida, oferece voltar no tempo */
static Ball  tmB[16];
static int   tmSnap, tmArmed, tmNow, tmSel, tmEight, tmGrp[2];
static char  tmNote[48];
static float fallX[16], fallY[16];
static float spinSel, spinCur, spinK, barDir = 1.0f;   /* efeito e vai-e-vem da barra */
static int   cueSel[2], cueMenuSel, cueRet, hitCue;    /* taco de cada jogador / menu */
static float chalk[2] = { 1.0f, 1.0f }, cueChalk;      /* giz no taco (1 = cheio) e giz mostrado na ponta */
static int   chalkAnim;                                /* animacao de passar giz (frames) */
static int   fineHold, dpadHold;                                 /* tempo segurando L1/R1 (ajuste fino acelera devagar) */

/* pulo e efeito vertical (v1.6) */
#define JUMP_G     900.0f                          /* gravidade da bola no ar */
#define CHAP_HOP   160.0f                          /* CHAPULIN: impulso do pulo da bola alvo (pico ~14, no ar ~0,35 s) */
#define JUMP_CLEAR 11.0f                           /* acima desta altura a branca passa por cima das outras bolas */
static float spinV, spinVCur, spinVK;              /* efeito vertical: + rola (segue), - puxa (volta) */
static int   jumpArm;                              /* 1 = a proxima tacada faz a branca pular */
static int   charRand[4], tableRandom;            /* ALEATORIO: sorteia o personagem / a mesa ao iniciar a partida */
static int   charSel[4] = { 0, 1, 2, 3 }, overT;         /* personagens (caricaturas) e relogio da tela de fim */

#define POC 12.0f                                  /* quina: o buraco encosta no canto do feltro mas NAO invade a mesa (so cobre as pontas das tabelas) */
#define POM 14.2f                                   /* meio: o buraco fica na tabela, encostando no feltro sem invadir */
static const float PX[6] = { TX0 - POC, TCX, TX1 + POC, TX0 - POC, TCX, TX1 + POC };
static const float PY[6] = { TY0 - POC, TY0 - POM, TY0 - POC, TY1 + POC, TY1 + POM, TY1 + POC };
static const float PR[6] = { 13.5f, 11.0f, 13.5f, 13.5f, 11.0f, 13.5f };   /* raio DESENHADO do buraco (nao passa da borda do feltro) */
/* raio de captura (fisica): o buraco agora fica mais perto do feltro, entao o raio e menor mas a boca continua generosa */
static const float PRC[6] = { 31.0f, 17.0f, 31.0f, 31.0f, 17.0f, 31.0f };
#define POCK_PULL 220.0f                          /* "funil": puxao suave da bola que entra na boca da cacapa */

#define NBC 35
#define BC_INIT { \
    {255,255,255}, {240,200,20}, {30,60,200}, {210,30,30}, {120,40,150}, \
    {240,120,20},  {20,140,60},  {130,20,30}, {15,15,15}, \
    {255,110,185}, {0,200,225},  {125,72,30}, {150,155,165}, {165,230,40}, {215,175,70}, \
    {30,200,180}, {110,15,45}, {250,130,110}, {15,90,45}, {110,175,255}, {170,90,255}, {255,30,140}, {225,200,150}, \
    {200,205,215}, {255,100,80}, {130,140,40}, {190,160,240}, {210,170,30}, {140,240,190}, \
    {210,30,170}, {15,35,120}, {70,72,80}, {255,190,140}, {85,45,25}, {170,215,255} }
static const u8 BC0[NBC][3] = BC_INIT;     /* paleta padrao */
static u8       BC [NBC][3] = BC_INIT;     /* paleta em uso (bolas 1 a 8 mudam com o tema de cores) */

/* temas de cor das bolas 1 a 8 (as listradas 9 a 15 repetem as mesmas cores) - so no modo Bola 8 */
#define NTHEMES 16
static const char *THEME_NAME[NTHEMES] = { "CLASSICAS", "NEON", "PASTEL", "GELO", "FOGO", "FLORESTA", "OURO", "ARCO-IRIS",
                                       "CANDY", "OCEANO", "METAL", "TROPICAL", "POR DO SOL", "LAVANDA", "RETRO", "ACIDO" };
static const u8 THEME[NTHEMES][8][3] = {
    { {240,200,20}, {30,60,200},  {210,30,30},  {120,40,150}, {240,120,20}, {20,140,60},  {130,20,30}, {15,15,15} },
    { {255,240,0},  {0,160,255},  {255,40,90},  {190,60,255}, {255,130,0},  {0,255,120},  {255,0,200}, {25,25,40} },
    { {255,236,150},{150,190,255},{255,160,170},{200,170,235},{255,200,150},{160,225,175},{215,140,160},{80,80,92} },
    { {210,240,255},{80,150,255}, {120,205,255},{150,130,255},{175,235,235},{60,190,200}, {40,90,170}, {20,32,64} },
    { {255,235,70}, {255,150,20}, {235,45,20},  {255,90,130}, {255,180,50}, {200,70,10},  {140,20,10}, {28,10,10} },
    { {205,205,90}, {40,115,75},  {165,65,45},  {125,95,45},  {85,165,65},  {30,95,55},   {95,55,32},  {15,28,16} },
    { {255,220,100},{230,190,75}, {205,155,55}, {255,238,160},{185,135,45}, {235,205,115},{155,110,32},{32,24,12} },
    { {230,40,40},  {250,140,30}, {245,215,40}, {60,190,70},  {40,200,210}, {50,90,230},  {150,70,220},{15,15,20} },
    { {255,120,190},{120,220,255},{255,210,90}, {170,255,140},{200,140,255},{255,150,110},{240,60,130}, {40,20,50} },
    { {255,220,120},{20,110,200}, {240,90,80},  {90,70,170},  {255,150,60}, {20,160,140}, {120,40,60},  {8,24,40} },
    { {235,235,240},{150,170,200},{200,90,90},  {150,130,180},{210,170,110},{110,170,150},{110,80,80},  {30,30,36} },
    { {255,225,50}, {0,170,210},  {255,80,70},  {160,70,200}, {255,140,30}, {40,190,90},  {190,50,90},  {20,40,30} },
    { {255,225,120},{90,70,160},  {255,110,70}, {190,70,150}, {255,160,60}, {240,90,110}, {150,40,70},  {35,15,35} },
    { {250,230,160},{110,120,230},{240,120,160},{170,120,230},{250,170,120},{120,200,170},{150,80,140}, {35,28,50} },
    { {230,190,60}, {50,100,170}, {190,60,50},  {120,80,130}, {210,120,50}, {70,130,80},  {110,40,40},  {25,22,20} },
    { {230,255,0},  {0,230,255},  {255,0,120},  {150,0,255},  {255,120,0},  {0,255,70},   {255,0,60},   {10,10,10} },
};
static int ballTheme;
/* LOJA: estilo das bolas, moedas, itens comprados (mascara de bits) e equipados, particulas de efeito */
enum { SC_GIZ, SC_BOLA, SC_RASTRO, SC_CACAPA, SC_TITULO, SC_MOLDURA, SH_CATS };
static int ballStyle, skinStyleEff;                  /* 0 classica, 1 caveira, 2 planetas, 3 frutas, 4 brilho no escuro */
static int shCoins, shOwn[SH_CATS], shEq[SH_CATS], shLastEarn;
enum { P_PELE, P_CABELO, P_CORCAB, P_CHAPEU, P_CORCHAP, P_ROUPA, P_CORROUPA, P_CALCA, P_CORCALCA, P_SAPATO, P_ACESS, P_N };
static int meu[P_N] = { 1, 1, 0, 1, 0, 0, 1, 1, 5, 0, 0 };
#define NCOR 10
static const int MMAX[P_N] = { 5, 5, NCOR, 8, NCOR, 4, NCOR, 2, NCOR, 3, 6 };
/* itens raros do personagem (LOJA) e estatisticas */
#define NRARE 5
static const struct { int slot, val, price; const char *name; } RARE[NRARE] = {
    { P_CHAPEU, 6, 500, "CAPACETE" }, { P_CHAPEU, 7, 600, "AUREOLA" }, { P_ACESS, 5, 700, "CAPA" },
    { P_CHAPEU, 4, 800, "COROA" }, { P_ROUPA, 3, 1000, "ROUPA DOURADA" } };
static int cheatInf, superCue;                       /* senhas (valem ate desligar) */
static int rareOwn, pScr, rareSel, seqNow;            /* pScr: 1 = estatisticas, 2 = loja do personagem */
enum { ST_JOGOS, ST_VIT, ST_DER, ST_SEQ, ST_TORN, ST_N };
static int stats[ST_N];
static int itemLivre(int slot, int val)
{
    int k;
    for (k = 0; k < NRARE; k++) if (RARE[k].slot == slot && RARE[k].val == val) return (rareOwn >> k) & 1;
    return 1;
}

typedef struct { float x, y, vx, vy; int life, max, kind, c; } Pfx;
#define NPF 120
static Pfx pf[NPF];
static void pfxBurst(int kind, float x, float y);
static void shopFrameDraw(int st, float x1, float y1, float x2, float y2);

/* cor da bola branca e da linha guia: cada jogador escolhe a sua (contra o bot vale a do jogador 1) */
#define NWB 12
static const char *WB_NAME[NWB] = { "BRANCA", "MARFIM", "VERMELHA", "AZUL", "VERDE", "AMARELA", "ROSA", "CIANO", "LARANJA", "ROXA", "DOURADA", "PRATA" };
static const u8 WB_COL[NWB][3] = { {250,250,250}, {255,242,208}, {240,70,70}, {80,130,255}, {80,215,110}, {255,228,70},
                                   {255,130,195}, {90,230,240}, {255,155,60}, {180,110,245}, {238,198,86}, {190,196,208} };
#define NGD 10
static const char *GD_NAME[NGD] = { "BRANCA", "VERMELHA", "VERDE", "AZUL", "AMARELA", "ROSA", "CIANO", "LARANJA", "ROXA", "ARCO-IRIS" };
static const u8 GD_COL[NGD][3] = { {255,255,255}, {255,80,80}, {90,255,120}, {90,150,255}, {255,230,70},
                                   {255,120,200}, {80,235,245}, {255,160,60}, {190,120,255}, {255,255,255} };
static int wbSel[2], gdSel[2];
static int optWho(void) { return mode == 0 ? 0 : cur; }       /* de quem e a cor usada agora */

/* cores escolhaveis no modo brasileiro (indice em BC) */
#define NBRC 32
static const int   BRC[NBRC]      = { 2, 3, 1, 6, 4, 5, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
                                      23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34 };
static const char *BRC_NAME[NBRC] = { "AZUL", "VERMELHA", "AMARELA", "VERDE", "ROXA", "LARANJA",
                                      "ROSA", "CIANO", "MARROM", "CINZA", "LIMA", "DOURADA",
                                      "TURQUESA", "BORDO", "SALMAO", "VERDE ESC.", "AZUL CLARO",
                                      "VIOLETA", "ROSA CHOQUE", "BEGE",
                                      "PRATA", "CORAL", "OLIVA", "LAVANDA", "MOSTARDA", "MENTA",
                                      "MAGENTA", "MARINHO", "GRAFITE", "PESSEGO", "CHOCOLATE", "AZUL BEBE" };

/* estilo de cada bola: cor (indice em BC), listra e numero (mudam no modo brasileiro) */
static int skinCol[16], skinStripe[16], skinNum[16], skinKey = 0;
static void skinDefaults(void)
{
    int i;
    for (i = 0; i < 16; i++) { skinCol[i] = i > 8 ? i - 8 : i; skinStripe[i] = i > 8; skinNum[i] = i > 0; }
}

/* tacos: estatisticas de 0 a 100 + cores para o desenho */
typedef struct {
    const char *name;
    int force, effect, aim, ctl;          /* forca, efeito, linha de mira, controle da barra */
    u8 tip[3], wood[3], butt[3], inlay[3], wrap[3];
    int fx;                               /* animacao: 0 nenhuma, 1 brilho, 2 arco-iris, 3 faiscas */
} CueDef;
#define NCUES 35
#define CUE_SECRETO 32
#define CUE_SNIPER 5
static CueDef CUES[NCUES] = {
    { "CLASSICO",   55,  30,  60,  60, { 58,104,172}, {228,192,130}, { 94, 48, 22}, {208,168, 72}, { 30, 24, 24} },
    { "POTENCIA",  100,  20,  45,  35, {190, 60, 50}, {222,170,110}, {150, 26, 26}, {210,210,215}, { 25, 20, 20} },
    { "EFEITO",     50, 100,  50,  55, { 70,150,230}, {226,196,140}, { 28, 64,160}, {130,210,255}, { 20, 26, 50} },
    { "MIRA LONGA", 50,  30, 100,  65, { 60,170,100}, {238,218,166}, { 20,112, 62}, {236,230,120}, { 20, 40, 28} },
    { "PRECISAO",   45,  40,  70, 100, {200,200,210}, {176,178,186}, { 44, 44, 50}, {205,205,215}, { 20, 20, 24} },
    /* SNIPER: laser vermelho que mostra a tacada inteira (ate 3 rebotes e o caminho completo da bola alvo);
       em troca tem pouca forca e quase nenhum efeito */
    { "SNIPER",     40,  10, 100, 100, {235, 60, 55}, { 96,104, 92}, { 38, 44, 36}, {255, 70, 60}, { 18, 22, 18} },
    { "DRAGAO",     90, 50, 60, 60, {255,140, 40}, { 96, 36, 24}, {150, 20, 12}, {255,190, 50}, { 24, 10, 10}, 1 },
    { "GELO",       45,  60,  65,  70, {190,235,255}, {206,232,248}, { 70,130,200}, {235,248,255}, { 30, 60,100}, 3 },
    { "OURO",       60,  40,  55,  55, {255,220,110}, {230,196,120}, {170,128, 40}, {255,235,150}, { 60, 40, 12}, 1 },
    { "NEON",       55,  55,  55,  55, {255, 60,200}, { 40, 40, 56}, { 18, 18, 28}, {  0,255,200}, {255, 60,200}, 2 },
    { "SAMURAI",    85, 45, 65, 65, {235,235,235}, { 60, 36, 30}, { 20, 16, 18}, {200, 30, 40}, {200, 30, 40}, 0 },
    { "OCEANO",     65, 80, 60, 60, {120,230,255}, { 70,150,190}, { 16, 70,130}, { 90,220,230}, { 10, 40, 80}, 3 },
    /* PISTOLEIRO (cowboy): couro e latao, brilho de bala correndo pelo taco e estrela de xerife */
    { "PISTOLEIRO", 70,  35,  60,  55, {205,165, 72}, {122, 74, 36}, { 52, 30, 16}, {255,215, 80}, {150, 98, 48}, 4 },
    /* BRASILEIRO: verde, amarelo e azul da bandeira; faixas e brilho alternando as cores */
    { "BRASILEIRO", 60,  50,  60,  60, {  0,156, 59}, {255,223,  0}, {  0,122, 52}, {  0, 60,170}, {  0, 60,170}, 5 },
    /* tacos de personagem novos */
    { "VAMPIRO",    90, 80, 80, 80, {220, 40, 60}, { 64, 14, 28}, { 20,  8, 18}, {210, 20, 44}, {110, 10, 26}, 6 },
    { "NOEL",       80, 85, 80, 85, {245,245,250}, {200, 32, 42}, { 16,104, 50}, {255,214, 80}, {245,245,250}, 7 },
    { "HACK",       60, 60, 90, 90, {  0,255,200}, { 24, 30, 40}, { 12, 16, 24}, {  0,255,140}, {  0,200,255}, 8 },
    { "MARRETA BIONICA", 100, 85, 95, 100, {255,214, 40}, {214, 36, 40}, {255,214, 40}, {255,214, 40}, {158, 22, 28}, 10 },
    /* MESTRE DO TEMPO: relogio azul e dourado; a habilidade volta no tempo se a tacada perder a partida */
    { "MESTRE DO TEMPO", 80, 80, 85, 85, {120,200,255}, { 28, 40, 84}, { 14, 18, 44}, {255,214, 90}, {120,200,255}, 1 },
    /* tacos de paises (fx 9: faixas com as cores da bandeira) */
    { "MEXICANO",   58,  52,  58,  57, {206, 17, 38}, {  0,104, 71}, {206, 17, 38}, {245,245,245}, {  0,104, 71}, 9 },
    { "ARGENTINO",  56,  56,  58,  58, {246,180, 14}, {117,170,219}, {245,245,245}, {246,180, 14}, {245,245,245}, 9 },
    { "AMERICANO",  70,  38,  50,  50, {255,255,255}, { 10, 49, 97}, {179, 25, 66}, {255,255,255}, {179, 25, 66}, 9 },
    { "ITALIANO",   55,  60,  55,  55, {206, 43, 55}, {  0,146, 70}, {206, 43, 55}, {250,250,250}, {  0,146, 70}, 9 },
    { "JAPONES",    48,  45,  67,  72, {188,  0, 45}, {245,245,245}, {188,  0, 45}, {188,  0, 45}, { 40, 40, 44}, 9 },
    /* GRINCH: pelo verde, ponta brilhante e um coracao vermelho que cresce 3 tamanhos; habilidade sorteada entre 5 poderes */
    { "GRINCH",     90, 95, 85, 90, {150,235, 90}, { 70,150, 50}, {190, 30, 40}, {255,230, 70}, {245,245,245}, 11 },
    /* TRIDENTE (Poseidon): azul profundo com ondas turquesa correndo pelo taco e detalhe dourado */
    { "TRIDENTE",   70, 85, 70, 75, {110,230,255}, { 20, 92,170}, { 10, 48,110}, {255,214, 90}, { 60,200,210}, 12 },
    /* tacos dos personagens que ainda nao tinham habilidade: ALIEN, ROBO, MAGO e GATO */
    { "OVNI",       52,  55,  60,  58, {120,255,150}, { 52, 96, 70}, { 24, 44, 36}, {170,255,120}, {120,255,150}, 13 },
    { "ROBO",       62,  35,  65,  65, {255,200, 60}, {150,158,170}, { 70, 76, 90}, {255,200, 60}, { 40, 44, 54}, 14 },
    { "VARINHA",    75, 95, 80, 80, {255,240,150}, { 80, 40,130}, { 40, 20, 76}, {255,214, 90}, {160, 90,230}, 15 },
    { "GATO",       70, 80, 70, 75, {255,150,190}, {255,184,210}, {120, 70,100}, {255,240,250}, {255,120,170}, 16 },
    /* COVEIRO (lendario): o taco e uma pa (lamina de aco, cabo de madeira e punho em T) com ectoplasma verde */
    { "PA",         100, 90, 60, 100, {150,255,170}, {128, 88, 50}, { 96, 64, 36}, {176,184,192}, { 60, 70, 64}, 17 },
    /* CASSETETE (Policial, lendario): azul-marinho com detalhe dourado e a sirene vermelha/azul piscando na ponta */
    { "CASSETETE",  95, 80, 90, 95, { 70,140,255}, { 26, 40, 92}, { 16, 22, 52}, {255,205, 50}, {220, 40, 52}, 18 },
    /* SECRETO (senha 1308): ouro e roxo com energia arco-iris */
    { "SECRETO",   100,100,100,100, {255,255,255}, {255,200, 40}, { 60, 10,100}, {255,240,150}, {120,  0,200}, 9 },
    /* MARTELO (Construtor, lendario): cabo de madeira, cabeca de aco e faixas de obra amarelas e pretas */
    { "MARTELO",    95, 75, 85, 90, {255,200, 40}, {170,122, 70}, { 44, 44, 50}, {255,200, 40}, { 28, 28, 32}, 1 },
    /* VARA MAGICA (Ilusionista, lendario): ebano com pontas brancas e dourado, brilho roxo de truque de magica */
    { "VARA MAGICA", 90, 95, 85, 90, {250,245,255}, { 34, 26, 62}, { 20, 14, 40}, {236,200, 90}, {170, 60,200}, 15 },
};

/* habilidade de cada taco (0 = nenhuma). Taco de personagem: GELO-Pinguim, PISTOLEIRO-Cowboy, VAMPIRO-Vampiro,
   NOEL-Papai Noel, HACK-Hacker, DRAGAO-Viking, SAMURAI-Ninja, OCEANO-Pirata, MARRETA BIONICA-Chapolin */
static const int CUE_AB[NCUES] = { [6] = AB_FOGO, [7] = AB_CONGELAR, [10] = AB_CORTE, [11] = AB_MARE,
                                   [12] = AB_TIRO, [14] = AB_SUGAR, [15] = AB_CHAMINE, [16] = AB_HACK, [17] = AB_MARRETA, [18] = AB_TEMPO, [24] = AB_GRINCH, [25] = AB_MAREALTA,
                                   [26] = AB_RASTREIO, [27] = AB_IMA, [28] = AB_MALDICAO, [29] = AB_VIDAS, [30] = AB_COVEIRO, [31] = AB_POLICIAL, [33] = AB_CONSTRUTOR, [34] = AB_ILUSIONISTA };   /* OVNI-Alien, ROBO-Robo, VARINHA-Mago, GATO-Gato */

#define GAME_VERSION "3.1.3"
#define GAME_AUTHOR  "DIEGO REIS"

/* dificuldade do BOT: facil / medio / dificil */
#define NLEVELS 6
static int botLevel = 1, menuT;
static int sndOn = 1, musOn = 1, volLvl = 8, fxOn = 1, tipsOn = 1;   /* opcoes do menu de pausa */
static int sfxMute;                                                    /* > 0 durante simulacoes (HACK): sem som */
#define SFX(id, v) do { if (sndOn && !sfxMute) sfxPlay((id), (v)); } while (0)   /* efeito sonoro (opcao SOM) */
static const char  *LVL_NAME[NLEVELS]  = { "FACIL", "MEDIO", "DIFICIL", "PROFISSIONAL", "MESTRE", "LENDARIO" };
static const float  BOT_ERR[NLEVELS]   = { 0.075f, 0.02f, 0.004f, 0.0006f, 0.0006f, 0.0f };  /* erro de mira (rad) */
static const float  BOT_POWV[NLEVELS]  = { 0.20f, 0.06f, 0.0f, 0.0f, 0.0f, 0.0f };        /* erro de forca */
static const int    BOT_MISS[NLEVELS]  = { 30, 0, 0, 0, 0, 0 };                      /* % de jogadas ruins */
static const int    BOT_DELAY[NLEVELS] = { 75, 40, 22, 12, 12, 6 };                   /* tempo para pensar */

static unsigned int rs = 2463534242u;
static unsigned int rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }

#define COL(r,gg,bb) GS_SETREG_RGBAQ((r),(gg),(bb),0x80,0x00)

/* ---------- CAMERA 3D (perspectiva) ----------
   CAM_3D 1 = a mesa e tudo o que esta nela (bolas, taco, linha de mira, efeitos) sao vistos de uma camera inclinada, com
   perspectiva: o lado de longe fica menor e o de perto maior. A fisica e os controles continuam no plano da mesa (nada muda
   na jogabilidade): so o desenho passa por pj(). O HUD e os menus ficam planos. 0 = visao de cima de antes (mais leve).
   Ajustes: CAM_ELEV (inclinacao: 90 = de cima, menor = mais deitada), CAM_Z0 (menor = perspectiva mais forte), CAM_SY (y da borda de perto). */
#ifndef CAM_3D
#define CAM_3D 1
#endif
#define CAM_SIN 0.9659f                  /* sen(75 graus): elevacao da camera */
#define CAM_COS 0.2588f                  /* cos(75 graus) */
#define CAM_Z0  350.0f                   /* distancia da camera a borda de perto da mesa (em px do mundo) */
#define CAM_YN  394.0f                   /* y do mundo da borda de perto da moldura (TY1 + 30) */
#define CAM_SY  374.0f                   /* y da tela onde essa borda fica */
static int camOn = 0;                    /* 1 so enquanto desenha a cena da mesa */
static int camMode = 1;                  /* opcao CAMERA (Opcoes e Pausa): 0 = normal (de cima), 1 = 3D com perspectiva, 2 = 1a pessoa */
static const char *CAM_NAME[4] = { "NORMAL", "3D", "1A PESSOA", "TV" };

/* ---------- CAMERA 1a PESSOA ----------
   A camera fica atras e acima da bola branca, inclinada para baixo, olhando na direcao da mira (ang). E uma perspectiva de verdade:
   um ponto (x, y, z) do mundo vira profundidade d e posicao na tela. A mesa e tudo que esta no feltro passam por pj() (z = 0);
   as bolas (esferas, centro a altura do raio) e o taco (inclinado, cabo subindo) usam a altura z. Os poligonos sao recortados no
   plano proximo e nas bordas da tela (antes os pontos eram "esticados" para dentro de uma caixa e a mesa entortava / piscava).
   A camera desliza suave entre as poses: MIRA (perto e baixa) e ROLANDO (sobe e recua para ver a mesa toda). */
#define FP_F      330.0f    /* distancia focal (zoom): maior = campo de visao mais fechado */
#define FP_CX     320.0f    /* centro da projecao na tela */
#define FP_CY     236.0f
#define FP_NEAR   18.0f     /* plano proximo (profundidade minima que ainda desenha) */
#define FP_SM     40.0f     /* margem fora da tela onde os poligonos sao recortados (o GS nao aceita coordenadas enormes) */
#define FP_BACK0  125.0f    /* pose da MIRA: distancia atras da branca (no plano da mesa) */
#define FP_H0     84.0f     /*   altura da camera */
#define FP_PIT0   0.30f     /*   inclinacao para baixo, em radianos (0.30 = 17 graus) */
#define FP_BACK1  250.0f    /* pose ROLANDO: camera sobe e recua */
#define FP_H1     200.0f
#define FP_PIT1   0.60f
#define FP_CUE_UP 0.12f     /* quanto o cabo do taco sobe por unidade de comprimento (so na 1a pessoa) */
static int camFP = 0;                    /* 1 = pj() usa a camera em 1a pessoa */
static float fpC = 1.0f, fpS = 0.0f;     /* direcao horizontal da camera (cos, sen) */
static float fpPX, fpPY;                 /* posicao da camera no plano da mesa */
static float fpH = FP_H0;                /* altura da camera */
static float fpCp = 0.95534f, fpSp = 0.29552f;   /* cos e sen da inclinacao */
static float fpBallZ = 0.0f;             /* altura extra da bola que esta sendo desenhada (pulo) */
static float cueDx, cueDy, cueD0, cueBx, cueBy;  /* taco que esta sendo desenhado (drawCue) */
static int fpCueOn = 0;                  /* 1 = pontos do taco sobem (inclinado) em vez de ficar no feltro */
static float pjVs = CAM_SIN;             /* achatamento vertical de discos/pontos no ultimo pj() */

static float fpZ(float x, float y)       /* altura do ponto: 0 no feltro; o taco gira em volta do centro da bola (ponta na altura do centro, cabo subindo) */
{
    float u;
    if (!fpCueOn) return 0.0f;
    u = (cueBx - x) * cueDx + (cueBy - y) * cueDy - BALL_R;
    return BALL_R + (u > 0.0f ? u * FP_CUE_UP : 0.0f);
}
static float fpProj(float x, float y, float z, float *sx, float *sy, float *dep)   /* devolve a escala (pixels por unidade) */
{
    float rx = x - fpPX, ry = y - fpPY, f = rx * fpC + ry * fpS, lat = -rx * fpS + ry * fpC, hz = fpH - z;
    float d = f * fpCp + hz * fpSp, k;
    if (d < FP_NEAR * 0.5f) d = FP_NEAR * 0.5f;
    k = FP_F / d;
    *sx = FP_CX + lat * k;
    *sy = FP_CY + (hz * fpCp - f * fpSp) * k;
    *dep = d;
    return k;
}
static float fpDepth(float x, float y)   /* profundidade do ponto (<= FP_NEAR: atras do plano proximo, nao desenha) */
{
    float rx = x - fpPX, ry = y - fpPY;
    return (rx * fpC + ry * fpS) * fpCp + (fpH - fpZ(x, y)) * fpSp;
}
static void pj(float x, float y, float *sx, float *sy, float *sc)
{
    float v = CAM_YN - y, den = CAM_Z0 + v * CAM_COS, k;
    if (camFP) {
        float z = fpZ(x, y), hz = fpH - z, rx = x - fpPX, ry = y - fpPY, f = rx * fpC + ry * fpS, lat = -rx * fpS + ry * fpC, hd, d;
        k = fpProj(x, y, z, sx, sy, &d);
        hd = sqrtf(f * f + lat * lat);
        pjVs = hz / sqrtf(hz * hz + hd * hd); if (pjVs < 0.08f) pjVs = 0.08f;   /* disco deitado no feltro: quanto mais longe, mais achatado */
        *sc = k;
        return;
    }
    pjVs = CAM_SIN;
    if (den < 80.0f) den = 80.0f;
    k = CAM_Z0 / den;
    *sc = k;
    *sx = TCX + (x - TCX) * k;
    *sy = CAM_SY - v * CAM_SIN * k;
}

/* ---- 1a pessoa: recortes (poligono convexo: plano proximo e bordas da tela; linha: bordas da tela) ---- */
typedef struct { float x, y; u64 c; } FPV;
static u64 fpLerpC(u64 a, u64 b, float t)
{
    u64 r = a & ~0xFFFFFFFFull; int i;
    for (i = 0; i < 4; i++) { int sh = i * 8, ca = (int)((a >> sh) & 255), cb = (int)((b >> sh) & 255); r |= (u64)(ca + (int)((cb - ca) * t)) << sh; }
    return r;
}
static int fpClip(const FPV *in, int n, FPV *out)         /* contra o plano proximo (saida com ate n+1 vertices) */
{
    int i, m = 0;
    for (i = 0; i < n; i++) {
        const FPV *a = &in[i], *b = &in[(i + 1) % n];
        float da = fpDepth(a->x, a->y) - FP_NEAR, db = fpDepth(b->x, b->y) - FP_NEAR;
        if (da >= 0.0f) out[m++] = *a;
        if ((da >= 0.0f) != (db >= 0.0f)) {
            float t = da / (da - db);
            out[m].x = a->x + (b->x - a->x) * t; out[m].y = a->y + (b->y - a->y) * t; out[m].c = fpLerpC(a->c, b->c, t); m++;
        }
    }
    return m;
}
static int fpScr(const FPV *in, int n, FPV *out, int ay, float lim, float sg)   /* ja em coordenadas de tela: mantem o lado onde sg*(v - lim) >= 0 (v = x, ou y se ay) */
{
    int i, m = 0;
    for (i = 0; i < n; i++) {
        const FPV *a = &in[i], *b = &in[(i + 1) % n];
        float va = sg * ((ay ? a->y : a->x) - lim), vb = sg * ((ay ? b->y : b->x) - lim);
        if (va >= 0.0f) out[m++] = *a;
        if ((va >= 0.0f) != (vb >= 0.0f)) {
            float t = va / (va - vb);
            out[m].x = a->x + (b->x - a->x) * t; out[m].y = a->y + (b->y - a->y) * t; out[m].c = fpLerpC(a->c, b->c, t); m++;
        }
    }
    return m;
}
static int fpLineScr(float *x1, float *y1, float *x2, float *y2)   /* Liang-Barsky no retangulo da tela (com margem); 0 = fora */
{
    float t0 = 0.0f, t1 = 1.0f, dx = *x2 - *x1, dy = *y2 - *y1, p[4], q[4];
    int i;
    p[0] = -dx; q[0] = *x1 + FP_SM;
    p[1] =  dx; q[1] = 640.0f + FP_SM - *x1;
    p[2] = -dy; q[2] = *y1 + FP_SM;
    p[3] =  dy; q[3] = 448.0f + FP_SM - *y1;
    for (i = 0; i < 4; i++) {
        if (p[i] == 0.0f) { if (q[i] < 0.0f) return 0; }
        else {
            float t = q[i] / p[i];
            if (p[i] < 0.0f) { if (t > t1) return 0; if (t > t0) t0 = t; }
            else             { if (t < t0) return 0; if (t < t1) t1 = t; }
        }
    }
    { float nx1 = *x1 + dx * t0, ny1 = *y1 + dy * t0, nx2 = *x1 + dx * t1, ny2 = *y1 + dy * t1; *x1 = nx1; *y1 = ny1; *x2 = nx2; *y2 = ny2; }
    return 1;
}
static void fpPoly(const FPV *v, int n, int gour)         /* recorta, projeta, recorta na tela e desenha em leque */
{
    FPV a[16], c2[16]; float s; int m, i;
    m = fpClip(v, n, a);
    if (m < 3) return;
    for (i = 0; i < m; i++) { float sx, sy; pj(a[i].x, a[i].y, &sx, &sy, &s); a[i].x = sx; a[i].y = sy; }
    m = fpScr(a,  m, c2, 0, -FP_SM,           1.0f); if (m < 3) return;
    m = fpScr(c2, m, a,  0, 640.0f + FP_SM,  -1.0f); if (m < 3) return;
    m = fpScr(a,  m, c2, 1, -FP_SM,           1.0f); if (m < 3) return;
    m = fpScr(c2, m, a,  1, 448.0f + FP_SM,  -1.0f); if (m < 3) return;
    for (i = 1; i + 1 < m; i++) {
        if (gour) { gsKit_prim_triangle_gouraud(g, a[0].x+OX, a[0].y+OY, a[i].x+OX, a[i].y+OY, a[i+1].x+OX, a[i+1].y+OY, 1, a[0].c, a[i].c, a[i+1].c); }
        else { gsKit_prim_triangle(g, a[0].x+OX, a[0].y+OY, a[i].x+OX, a[i].y+OY, a[i+1].x+OX, a[i+1].y+OY, 1, a[0].c); }
    }
}

