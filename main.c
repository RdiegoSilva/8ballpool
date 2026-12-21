/* 8 Ball Reis (PS2) - arquivo principal.
 * O jogo e compilado como UMA unidade (main.c): as partes abaixo sao incluidas na ordem, como se fossem um arquivo so.
 * A ordem importa (funcoes static precisam ser definidas antes do uso). Veja a secao "Estrutura do codigo" no README.md. */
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
/* ---------- desenho ---------- */
static void rect(float x1, float y1, float x2, float y2, u64 c)
{
#if CAM_3D
    if (camOn) {
        float ax, ay, bx, by, cx2, cy2, dx, dy, s;
        if (camFP) {
            if (x2 - x1 < 2.5f && y2 - y1 < 2.5f && fpDepth((x1 + x2) * 0.5f, (y1 + y2) * 0.5f) < FP_NEAR) return;
            if (!(x2 - x1 < 2.5f && y2 - y1 < 2.5f)) {
                FPV v[4] = { {x1, y1, c}, {x2, y1, c}, {x2, y2, c}, {x1, y2, c} };
                fpPoly(v, 4, 0); return;
            }
        }
        if (x2 - x1 < 2.5f && y2 - y1 < 2.5f) {            /* pontinho: um sprite no centro projetado */
            pj((x1 + x2) * 0.5f, (y1 + y2) * 0.5f, &ax, &ay, &s);
            if (camFP && (ax < -FP_SM || ax > 640.0f + FP_SM || ay < -FP_SM || ay > 448.0f + FP_SM)) return;
            gsKit_prim_sprite(g, ax + OX - (x2 - x1) * 0.5f * s, ay + OY - (y2 - y1) * 0.5f * s * pjVs,
                                 ax + OX + (x2 - x1) * 0.5f * s, ay + OY + (y2 - y1) * 0.5f * s * pjVs, 1, c);
            return;
        }
        pj(x1, y1, &ax, &ay, &s); pj(x2, y1, &bx, &by, &s); pj(x2, y2, &cx2, &cy2, &s); pj(x1, y2, &dx, &dy, &s);
        gsKit_prim_triangle(g, ax+OX, ay+OY, bx+OX, by+OY, cx2+OX, cy2+OY, 1, c);
        gsKit_prim_triangle(g, ax+OX, ay+OY, cx2+OX, cy2+OY, dx+OX, dy+OY, 1, c);
        return;
    }
#endif
    gsKit_prim_sprite(g, x1+OX, y1+OY, x2+OX, y2+OY, 1, c);
}

/* ---------- UPGRADE HD: antisserrilhado (AA1 do GS), sombras suaves e qualidade automatica ----------
   GFX_AA 1 liga o antisserrilhado por hardware do GS: linhas e contornos de discos, elipses e bolas ficam lisos (sem degraus).
   Vale so para cores OPACAS (alfa 0x80); as translucidas ficam como antes. 0 = visual anterior (mais leve).
   GFX_SOFT 1 = sombras e brilhos com degrade radial (sem faixas). GFX_MIP 1 = atlas fino das bolas (giram sem tremer).
   aaLvl e automatico: 2 = linhas + contornos | 1 = so linhas | 0 = nada. Se o quadro demora (abaixo de 60 FPS) o jogo baixa
   um nivel sozinho (aaAdapt() no laco principal), entao o jogo continua fluido. */
#ifndef GFX_AA
#define GFX_AA 1
#endif
#ifndef GFX_SOFT
#define GFX_SOFT 1
#endif
#ifndef GFX_MIP
#define GFX_MIP 1
#endif
static int aaLvl = GFX_AA ? 2 : 0;
/* DESEMPENHO AUTOMATICO: perfLvl 0 = visual completo | 1 = bolas com malha leve, sombras simples | 2 = sem contornos suaves nem brilhos extras |
   3 = tambem sem enfeites animados da mesa. O aaAdapt() (laco principal) sobe o nivel sozinho quando o quadro demora e tenta voltar quando fica liso. */
#ifndef PERF_MIN
#define PERF_MIN 1      /* nivel minimo: 1 = bolas com malha leve desde o inicio (visual quase igual, bem mais rapido). Ponha 0 para a malha completa */
#endif
static int perfLvl = PERF_MIN;
#define ALPHA_OF(c) ((int)(((c) >> 24) & 0xFF))

static void gsLine(float x1, float y1, float x2, float y2, u64 c)      /* x/y ja com OX/OY */
{
#if GFX_AA
    if (aaLvl >= 1 && ALPHA_OF(c) == 0x80) {
        g->PrimAAEnable = GS_SETTING_ON;
        gsKit_prim_line(g, x1, y1, x2, y2, 1, c);
        g->PrimAAEnable = GS_SETTING_OFF;
        return;
    }
#endif
    gsKit_prim_line(g, x1, y1, x2, y2, 1, c);
}

static void line(float x1, float y1, float x2, float y2, u64 c)
{
#if CAM_3D
    if (camOn) {
        float ax, ay, bx, by, s;
        if (camFP) {
            float da = fpDepth(x1, y1) - FP_NEAR, db = fpDepth(x2, y2) - FP_NEAR;
            if (da < 0.0f && db < 0.0f) return;
            if (da < 0.0f) { float t = da / (da - db); x1 += (x2 - x1) * t; y1 += (y2 - y1) * t; }
            else if (db < 0.0f) { float t = db / (db - da); x2 += (x1 - x2) * t; y2 += (y1 - y2) * t; }
        }
        pj(x1, y1, &ax, &ay, &s); pj(x2, y2, &bx, &by, &s);
        if (camFP && !fpLineScr(&ax, &ay, &bx, &by)) return;
        gsLine(ax+OX, ay+OY, bx+OX, by+OY, c);
        return;
    }
#endif
    gsLine(x1+OX, y1+OY, x2+OX, y2+OY, c);
}

/* QUALIDADE GRAFICA: 1 = bolas e circulos mais redondos e nitidos (gasta mais do PS2); 0 = visual leve de antes.
   Se o FPS (medidor no canto da tela) cair abaixo de 60 com 1, ponha 0. */
#ifndef GFX_HQ
#define GFX_HQ 1
#endif

/* chaves para testar no PS2: ponha 0 para voltar ao comportamento antigo (ajuda a achar a causa de um travamento) */
#ifndef USE_NEW_FONT
#define USE_NEW_FONT 1      /* 0 = usa a fonte antiga do gsKit */
#endif
#ifndef FAST_DISC
#define FAST_DISC 1         /* 0 = discos com todos os segmentos de antes (sem o corte para 60 FPS) */
#endif

/* tabela de cos/sin dos circulos (calculada uma vez por numero de lados): o EE nao tem seno/cosseno em hardware,
   e o jogo desenha milhares de segmentos por quadro. t[2*i] = cos, t[2*i+1] = sin, i de 0 a n */
#define CIRC_MAX 64
static float circTab[CIRC_MAX + 1][2 * (CIRC_MAX + 1)];
static unsigned char circOk[CIRC_MAX + 1];
static const float *circ(int n)
{
    if (n < 1 || n > CIRC_MAX) return NULL;
    if (!circOk[n]) {
        int i;
        for (i = 0; i <= n; i++) {
            float a = i * 6.2831853f / n;
            circTab[n][2 * i] = cosf(a); circTab[n][2 * i + 1] = sinf(a);
        }
        circOk[n] = 1;
    }
    return circTab[n];
}

static void discN(float cx, float cy, float r, u64 c, int n)
{
    #if GFX_HQ
    int i, cap = (int)(4.2f * sqrtf(fabsf(r)) + 4.0f);   /* HQ: erro de borda menor que 0.2 px */
#else
    int i, cap = (int)(3.0f * sqrtf(fabsf(r)) + 3.0f);
#endif   /* 60 FPS: segmentos so ate onde o olho ve (erro < 0.4 px); discos de 1 px usavam 14 triangulos */
    const float *t;
    float rx = r, ry = r;                               /* raio na horizontal e na vertical (a camera 3D achata o disco do plano da mesa) */
#if CAM_3D
    if (camOn) {
        float s;
        if (camFP && fpDepth(cx, cy) < FP_NEAR) return;
        pj(cx, cy, &cx, &cy, &s); rx = r * s; ry = r * s * pjVs;
        if (camFP && (cx + rx < -FP_SM || cx - rx > 640.0f + FP_SM || cy + ry < -FP_SM || cy - ry > 448.0f + FP_SM)) return;
    }
#endif
#if FAST_DISC
    if (fabsf(r) < 1.3f) {                              /* disco de 1-2 px (botoes, neve, estrelas): um quadradinho basta */
        gsKit_prim_sprite(g, cx+OX-rx, cy+OY-ry, cx+OX+rx, cy+OY+ry, 1, c);
        return;
    }
    if (cap < 4) cap = 4;
    if (n > cap) n = cap;
#endif
    t = circ(n);
    for (i = 0; i < n; i++) {
        float c0, s0, c1, s1;
        if (t) { c0 = t[2*i]; s0 = t[2*i+1]; c1 = t[2*i+2]; s1 = t[2*i+3]; }
        else {
            float a0 = i * 6.2831853f / n, a1 = (i + 1) * 6.2831853f / n;
            c0 = cosf(a0); s0 = sinf(a0); c1 = cosf(a1); s1 = sinf(a1);
        }
        gsKit_prim_triangle(g, cx+OX, cy+OY,
                            cx+OX+c0*rx, cy+OY+s0*ry,
                            cx+OX+c1*rx, cy+OY+s1*ry, 1, c);
    }
#if GFX_AA
    if (aaLvl >= 2 && ALPHA_OF(c) == 0x80 && (rx > 2.4f || ry > 2.4f))      /* contorno liso: linhas AA1 na borda do disco */
        for (i = 0; i < n; i++) {
            float c0, s0, c1, s1;
            if (t) { c0 = t[2*i]; s0 = t[2*i+1]; c1 = t[2*i+2]; s1 = t[2*i+3]; }
            else { float a0 = i * 6.2831853f / n, a1 = (i + 1) * 6.2831853f / n; c0 = cosf(a0); s0 = sinf(a0); c1 = cosf(a1); s1 = sinf(a1); }
            gsLine(cx+OX+c0*rx, cy+OY+s0*ry, cx+OX+c1*rx, cy+OY+s1*ry, c);
        }
#endif
}

/* disco com degrade radial (centro alfa aC, borda alfa aE): sombras e brilhos suaves, sem faixas */
static void discSoft(float cx, float cy, float r, int cr, int cg, int cb, int aC, int aE, int n)
{
    int i; const float *t; float rx = r, ry = r;
    u64 cc = GS_SETREG_RGBAQ(cr, cg, cb, aC, 0x00), ce = GS_SETREG_RGBAQ(cr, cg, cb, aE, 0x00);
#if CAM_3D
    if (camOn) {
        float s;
        if (camFP && fpDepth(cx, cy) < FP_NEAR) return;
        pj(cx, cy, &cx, &cy, &s); rx = r * s; ry = r * s * pjVs;
        if (camFP && (cx + rx < -FP_SM || cx - rx > 640.0f + FP_SM || cy + ry < -FP_SM || cy - ry > 448.0f + FP_SM)) return;
    }
#endif
    if (n > CIRC_MAX) n = CIRC_MAX;
    if (n < 6) n = 6;
    t = circ(n);
    for (i = 0; i < n; i++)
        gsKit_prim_triangle_gouraud(g, cx+OX, cy+OY, cx+OX+t[2*i]*rx, cy+OY+t[2*i+1]*ry,
                                    cx+OX+t[2*i+2]*rx, cy+OY+t[2*i+3]*ry, 1, cc, ce, ce);
}

static void disc(float cx, float cy, float r, u64 c) { discN(cx, cy, r, c, 14); }

static void quad(float x1, float y1, float x2, float y2,
                 float x3, float y3, float x4, float y4, u64 c)
{
#if CAM_3D
    if (camOn) {
        float s;
        if (camFP) { FPV v[4] = { {x1, y1, c}, {x2, y2, c}, {x3, y3, c}, {x4, y4, c} }; fpPoly(v, 4, 0); return; }
        pj(x1, y1, &x1, &y1, &s); pj(x2, y2, &x2, &y2, &s); pj(x3, y3, &x3, &y3, &s); pj(x4, y4, &x4, &y4, &s);
    }
#endif
    gsKit_prim_triangle(g, x1+OX, y1+OY, x2+OX, y2+OY, x3+OX, y3+OY, 1, c);
    gsKit_prim_triangle(g, x1+OX, y1+OY, x3+OX, y3+OY, x4+OX, y4+OY, 1, c);
}

/* ---- upgrade grafico: degrades (gouraud) e cantos arredondados. GFX_ROUND 0 volta ao visual antigo (mais leve) ---- */
#ifndef GFX_ROUND
#define GFX_ROUND 1
#endif
static void gradQ(float x1, float y1, float x2, float y2, u64 ctl, u64 ctr, u64 cbl, u64 cbr)
{
#if CAM_3D
    if (camOn) {
        float ax, ay, bx, by, cx2, cy2, dx, dy, s;
        if (camFP) { FPV v[4] = { {x1, y1, ctl}, {x2, y1, ctr}, {x2, y2, cbr}, {x1, y2, cbl} }; fpPoly(v, 4, 1); return; }
        pj(x1, y1, &ax, &ay, &s); pj(x2, y1, &bx, &by, &s); pj(x1, y2, &cx2, &cy2, &s); pj(x2, y2, &dx, &dy, &s);
        gsKit_prim_quad_gouraud(g, ax+OX, ay+OY, bx+OX, by+OY, cx2+OX, cy2+OY, dx+OX, dy+OY, 1, ctl, ctr, cbl, cbr);
        return;
    }
#endif
    gsKit_prim_quad_gouraud(g, x1+OX, y1+OY, x2+OX, y1+OY, x1+OX, y2+OY, x2+OX, y2+OY, 1, ctl, ctr, cbl, cbr);
}
static void gradV(float x1, float y1, float x2, float y2, u64 top, u64 bot) { gradQ(x1, y1, x2, y2, top, top, bot, bot); }
static void gradH(float x1, float y1, float x2, float y2, u64 lf, u64 rt) { gradQ(x1, y1, x2, y2, lf, rt, lf, rt); }
static void triG(float x1, float y1, float x2, float y2, float x3, float y3, u64 c1, u64 c2, u64 c3)
{
#if CAM_3D
    if (camOn) {
        float s;
        if (camFP) { FPV v[3] = { {x1, y1, c1}, {x2, y2, c2}, {x3, y3, c3} }; fpPoly(v, 3, 1); return; }
        pj(x1, y1, &x1, &y1, &s); pj(x2, y2, &x2, &y2, &s); pj(x3, y3, &x3, &y3, &s);
    }
#endif
    gsKit_prim_triangle_gouraud(g, x1+OX, y1+OY, x2+OX, y2+OY, x3+OX, y3+OY, 1, c1, c2, c3);
}

static void ring(float cx, float cy, float r, u64 c)
{
    int i, n = 16;
    const float *t = circ(n);
    for (i = 0; i < n; i++)
        line(cx+t[2*i]*r, cy+t[2*i+1]*r, cx+t[2*i+2]*r, cy+t[2*i+3]*r, c);
}

/* ---------- fonte nitida: atlas antialiasing (4 bits) + contorno escuro, no lugar da fonte padrao do gsKit ---------- */
/* cada letra: celula 16x24 (avanco 12, altura das maiusculas 13). Gerada de uma fonte monoespacada em negrito.
   O contorno e calculado na inicializacao (dilatacao 3x3). Letras minusculas saem em maiusculas. */
#define FT_CW 16
#define FT_CH 24
#define FT_N  64                              /* caracteres 32..95 */
#define FT_AW 256
#define FT_AH 256
static const unsigned char FNT4[FT_N * FT_CW * FT_CH / 2] = {
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,
0x00,0x00,0x00,0x5f,0xf5,0x00,0x00,0x00,0x00,0x00,0x00,0x5f,0xf5,0x00,0x00,0x00,0x00,0x00,0x00,0x4f,0xf4,0x00,0x00,0x00,
0x00,0x00,0x00,0x3f,0xf4,0x00,0x00,0x00,0x00,0x00,0x00,0x3f,0xf3,0x00,0x00,0x00,0x00,0x00,0x00,0x2f,0xf3,0x00,0x00,0x00,
0x00,0x00,0x00,0x2f,0xf2,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,
0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x8f,0xf1,0x1f,0xf8,0x00,0x00,
0x00,0x00,0x7f,0xf0,0x0f,0xf7,0x00,0x00,0x00,0x00,0x6f,0xe0,0x0e,0xf6,0x00,0x00,0x00,0x00,0x5f,0xd0,0x0e,0xf5,0x00,0x00,
0x00,0x00,0x4f,0xd0,0x0d,0xf4,0x00,0x00,0x00,0x00,0x4f,0xc0,0x0c,0xf3,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xcb,0x00,0x4f,0x30,0x00,0x00,0x00,0x01,0xf7,0x00,0x8e,0x00,0x00,
0x00,0x00,0x04,0xf3,0x00,0xcb,0x00,0x00,0x00,0x0e,0xff,0xff,0xff,0xff,0xf6,0x00,0x00,0x06,0x7d,0xd7,0x79,0xf9,0x73,0x00,
0x00,0x00,0x0e,0x80,0x06,0xf1,0x00,0x00,0x00,0x00,0x2f,0x60,0x09,0xd0,0x00,0x00,0x00,0x00,0x5f,0x30,0x0c,0xb0,0x00,0x00,
0x00,0x6f,0xff,0xff,0xff,0xff,0xe0,0x00,0x00,0x37,0xdd,0x77,0x9f,0x97,0x60,0x00,0x00,0x00,0xe8,0x00,0x7f,0x10,0x00,0x00,
0x00,0x02,0xf5,0x00,0xad,0x00,0x00,0x00,0x00,0x06,0xf2,0x00,0xda,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x08,0x80,0x00,0x00,0x00,0x00,0x00,0x3a,0xdf,0xfd,0x92,0x00,0x00,0x00,0x04,0xff,0xfe,0xff,0xfe,0x20,0x00,
0x00,0x0b,0xfe,0x28,0x86,0xff,0x90,0x00,0x00,0x0d,0xfb,0x08,0x80,0xbc,0x90,0x00,0x00,0x0a,0xff,0x68,0x80,0x00,0x00,0x00,
0x00,0x03,0xff,0xff,0xd8,0x30,0x00,0x00,0x00,0x00,0x4c,0xff,0xff,0xfc,0x10,0x00,0x00,0x00,0x00,0x2a,0xdd,0xff,0xc0,0x00,
0x00,0x00,0x00,0x08,0x80,0x9f,0xf2,0x00,0x00,0x2b,0xd5,0x08,0x80,0x5f,0xf3,0x00,0x00,0x0e,0xfd,0x48,0x93,0xcf,0xf1,0x00,
0x00,0x05,0xff,0xff,0xff,0xff,0x70,0x00,0x00,0x00,0x3a,0xdf,0xfd,0xa4,0x00,0x00,0x00,0x00,0x00,0x08,0x80,0x00,0x00,0x00,
0x00,0x00,0x00,0x08,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x1a,0xed,0x70,0x00,0x0a,0xe2,0x00,0x00,0x9f,0x7a,0xf3,0x00,0x5f,0x60,0x00,
0x00,0xdc,0x03,0xf7,0x02,0xea,0x00,0x00,0x00,0xfb,0x02,0xf9,0x0b,0xd1,0x00,0x00,0x00,0xdc,0x03,0xf7,0x7f,0x40,0x00,0x00,
0x00,0x9f,0x8b,0xf6,0xf9,0x00,0x00,0x00,0x00,0x1a,0xed,0x6c,0xd7,0xde,0xa1,0x00,0x00,0x00,0x00,0x8f,0x6f,0xb7,0xf9,0x00,
0x00,0x00,0x04,0xf7,0x7f,0x30,0xce,0x00,0x00,0x00,0x1d,0xb0,0x8f,0x20,0xbf,0x00,0x00,0x00,0xae,0x20,0x7f,0x30,0xcd,0x00,
0x00,0x05,0xf5,0x00,0x3f,0xb8,0xf9,0x00,0x00,0x2e,0xa0,0x00,0x06,0xde,0xa1,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x04,0xbe,0xeb,0x30,0x00,0x00,0x00,0x00,0x2e,0xfa,0xbf,0xe1,0x00,0x00,
0x00,0x00,0x7f,0xa0,0x0d,0xf4,0x00,0x00,0x00,0x00,0x7f,0x90,0x2f,0xf2,0x00,0x00,0x00,0x00,0x3f,0xe8,0xef,0x70,0x00,0x00,
0x00,0x00,0x2e,0xff,0xc4,0x00,0x00,0x00,0x00,0x05,0xff,0xfe,0x10,0x4e,0x90,0x00,0x00,0x3f,0xf8,0xcf,0x90,0x8f,0x80,0x00,
0x00,0x9f,0xc0,0x2e,0xf6,0xef,0x30,0x00,0x00,0xbf,0xa0,0x05,0xff,0xfc,0x00,0x00,0x00,0x9f,0xe2,0x00,0xbf,0xfa,0x22,0x00,
0x00,0x2e,0xff,0xce,0xff,0xff,0xfe,0x00,0x00,0x02,0xad,0xfe,0xa3,0x2a,0xdb,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x5f,0xf4,0x00,0x00,0x00,
0x00,0x00,0x00,0x4f,0xf4,0x00,0x00,0x00,0x00,0x00,0x00,0x3f,0xf3,0x00,0x00,0x00,0x00,0x00,0x00,0x2f,0xf2,0x00,0x00,0x00,
0x00,0x00,0x00,0x1f,0xf1,0x00,0x00,0x00,0x00,0x00,0x00,0x0f,0xf0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0xef,0xb0,0x00,0x00,
0x00,0x00,0x00,0x09,0xff,0x20,0x00,0x00,0x00,0x00,0x00,0x2f,0xf9,0x00,0x00,0x00,0x00,0x00,0x00,0x8f,0xf2,0x00,0x00,0x00,
0x00,0x00,0x00,0xef,0xc0,0x00,0x00,0x00,0x00,0x00,0x03,0xff,0x80,0x00,0x00,0x00,0x00,0x00,0x06,0xff,0x50,0x00,0x00,0x00,
0x00,0x00,0x08,0xff,0x30,0x00,0x00,0x00,0x00,0x00,0x09,0xff,0x20,0x00,0x00,0x00,0x00,0x00,0x09,0xff,0x10,0x00,0x00,0x00,
0x00,0x00,0x09,0xff,0x20,0x00,0x00,0x00,0x00,0x00,0x08,0xff,0x30,0x00,0x00,0x00,0x00,0x00,0x06,0xff,0x50,0x00,0x00,0x00,
0x00,0x00,0x03,0xff,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x8f,0xf3,0x00,0x00,0x00,
0x00,0x00,0x00,0x2f,0xf9,0x00,0x00,0x00,0x00,0x00,0x00,0x09,0xff,0x20,0x00,0x00,0x00,0x00,0x00,0x01,0xef,0xb0,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0b,0xfe,0x10,0x00,0x00,0x00,
0x00,0x00,0x02,0xff,0x90,0x00,0x00,0x00,0x00,0x00,0x00,0x9f,0xf2,0x00,0x00,0x00,0x00,0x00,0x00,0x3f,0xf8,0x00,0x00,0x00,
0x00,0x00,0x00,0x0c,0xfe,0x00,0x00,0x00,0x00,0x00,0x00,0x08,0xff,0x30,0x00,0x00,0x00,0x00,0x00,0x05,0xff,0x60,0x00,0x00,
0x00,0x00,0x00,0x03,0xff,0x80,0x00,0x00,0x00,0x00,0x00,0x02,0xff,0x90,0x00,0x00,0x00,0x00,0x00,0x01,0xff,0x90,0x00,0x00,
0x00,0x00,0x00,0x02,0xff,0x90,0x00,0x00,0x00,0x00,0x00,0x03,0xff,0x80,0x00,0x00,0x00,0x00,0x00,0x05,0xff,0x60,0x00,0x00,
0x00,0x00,0x00,0x08,0xff,0x30,0x00,0x00,0x00,0x00,0x00,0x0c,0xfe,0x00,0x00,0x00,0x00,0x00,0x00,0x3f,0xf8,0x00,0x00,0x00,
0x00,0x00,0x00,0x9f,0xf2,0x00,0x00,0x00,0x00,0x00,0x02,0xff,0x90,0x00,0x00,0x00,0x00,0x00,0x0b,0xfe,0x10,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0f,0xf1,0x00,0x00,0x00,
0x00,0x00,0x00,0x0e,0xe0,0x00,0x00,0x00,0x00,0x00,0x5d,0x9e,0xe9,0xd5,0x00,0x00,0x00,0x00,0xae,0xff,0xfe,0xea,0x00,0x00,
0x00,0x00,0x01,0xdf,0xfd,0x10,0x00,0x00,0x00,0x00,0x1c,0xf7,0x7f,0xc1,0x00,0x00,0x00,0x00,0x05,0xb0,0x0b,0x50,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x2f,0xf1,0x00,0x00,0x00,
0x00,0x00,0x00,0x2f,0xf1,0x00,0x00,0x00,0x00,0x00,0x00,0x2f,0xf1,0x00,0x00,0x00,0x00,0x00,0x00,0x2f,0xf1,0x00,0x00,0x00,
0x00,0x0f,0xff,0xff,0xff,0xff,0xf0,0x00,0x00,0x0f,0xff,0xff,0xff,0xff,0xf0,0x00,0x00,0x03,0x33,0x4f,0xf4,0x33,0x30,0x00,
0x00,0x00,0x00,0x2f,0xf1,0x00,0x00,0x00,0x00,0x00,0x00,0x2f,0xf1,0x00,0x00,0x00,0x00,0x00,0x00,0x2f,0xf1,0x00,0x00,0x00,
0x00,0x00,0x00,0x03,0x30,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0xe1,0x00,0x00,0x00,
0x00,0x00,0x04,0xff,0x70,0x00,0x00,0x00,0x00,0x00,0x08,0xfe,0x10,0x00,0x00,0x00,0x00,0x00,0x0c,0xf7,0x00,0x00,0x00,0x00,
0x00,0x00,0x1f,0xe1,0x00,0x00,0x00,0x00,0x00,0x00,0x5f,0x70,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0c,0xff,0xff,0xc0,0x00,0x00,
0x00,0x00,0x0c,0xff,0xff,0xc0,0x00,0x00,0x00,0x00,0x05,0x66,0x66,0x50,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,
0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xc0,0x00,
0x00,0x00,0x00,0x00,0x00,0xdf,0x50,0x00,0x00,0x00,0x00,0x00,0x07,0xfc,0x00,0x00,0x00,0x00,0x00,0x00,0x1e,0xf4,0x00,0x00,
0x00,0x00,0x00,0x00,0x8f,0xb0,0x00,0x00,0x00,0x00,0x00,0x01,0xef,0x30,0x00,0x00,0x00,0x00,0x00,0x09,0xfa,0x00,0x00,0x00,
0x00,0x00,0x00,0x2f,0xf2,0x00,0x00,0x00,0x00,0x00,0x00,0xaf,0x90,0x00,0x00,0x00,0x00,0x00,0x03,0xfe,0x10,0x00,0x00,0x00,
0x00,0x00,0x0b,0xf8,0x00,0x00,0x00,0x00,0x00,0x00,0x4f,0xe1,0x00,0x00,0x00,0x00,0x00,0x00,0xcf,0x70,0x00,0x00,0x00,0x00,
0x00,0x05,0xfd,0x10,0x00,0x00,0x00,0x00,0x00,0x0d,0xf6,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x06,0xce,0xec,0x60,0x00,0x00,0x00,0x00,0x8f,0xff,0xff,0xf8,0x00,0x00,
0x00,0x02,0xff,0xc4,0x4c,0xff,0x20,0x00,0x00,0x08,0xff,0x40,0x04,0xff,0x70,0x00,0x00,0x0b,0xff,0x00,0x01,0xff,0xa0,0x00,
0x00,0x0c,0xfe,0x1f,0xf1,0xef,0xc0,0x00,0x00,0x0d,0xfe,0x1f,0xf1,0xef,0xc0,0x00,0x00,0x0c,0xfe,0x00,0x00,0xef,0xc0,0x00,
0x00,0x0b,0xff,0x00,0x01,0xff,0xa0,0x00,0x00,0x07,0xff,0x40,0x04,0xff,0x70,0x00,0x00,0x02,0xff,0xc4,0x4d,0xfe,0x20,0x00,
0x00,0x00,0x7f,0xff,0xff,0xf6,0x00,0x00,0x00,0x00,0x05,0xce,0xec,0x50,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x2e,0xff,0x00,0x00,0x00,0x00,0x00,0x27,0xef,0xff,0x00,0x00,0x00,
0x00,0x0a,0xff,0xed,0xff,0x00,0x00,0x00,0x00,0x0a,0xea,0x2b,0xff,0x00,0x00,0x00,0x00,0x01,0x00,0x0b,0xff,0x00,0x00,0x00,
0x00,0x00,0x00,0x0b,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x0b,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x0b,0xff,0x00,0x00,0x00,
0x00,0x00,0x00,0x0b,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x0b,0xff,0x00,0x00,0x00,0x00,0x00,0x11,0x1b,0xff,0x11,0x10,0x00,
0x00,0x08,0xff,0xff,0xff,0xff,0xf2,0x00,0x00,0x08,0xff,0xff,0xff,0xff,0xf2,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x28,0xde,0xec,0x71,0x00,0x00,0x00,0x02,0xdf,0xff,0xff,0xfd,0x10,0x00,
0x00,0x07,0xef,0x83,0x4b,0xff,0x70,0x00,0x00,0x00,0x00,0x00,0x03,0xff,0x90,0x00,0x00,0x00,0x00,0x00,0x08,0xff,0x60,0x00,
0x00,0x00,0x00,0x00,0x6f,0xfd,0x00,0x00,0x00,0x00,0x00,0x09,0xff,0xd2,0x00,0x00,0x00,0x00,0x01,0xbf,0xfb,0x10,0x00,0x00,
0x00,0x00,0x1c,0xff,0x80,0x00,0x00,0x00,0x00,0x00,0xbf,0xf6,0x00,0x00,0x00,0x00,0x00,0x07,0xff,0xb4,0x44,0x44,0x30,0x00,
0x00,0x0c,0xff,0xff,0xff,0xff,0xc0,0x00,0x00,0x0c,0xff,0xff,0xff,0xff,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0xce,0xed,0x81,0x00,0x00,0x00,0x02,0xef,0xff,0xff,0xfd,0x10,0x00,
0x00,0x0a,0xff,0x93,0x4b,0xff,0x80,0x00,0x00,0x04,0x56,0x00,0x03,0xff,0x90,0x00,0x00,0x00,0x00,0x00,0x2a,0xff,0x40,0x00,
0x00,0x00,0x00,0x8f,0xff,0xc4,0x00,0x00,0x00,0x00,0x00,0x8f,0xff,0xb5,0x00,0x00,0x00,0x00,0x00,0x24,0x5b,0xff,0x60,0x00,
0x00,0x00,0x00,0x00,0x00,0xef,0xd0,0x00,0x00,0x0d,0xed,0x00,0x00,0xef,0xe0,0x00,0x00,0x0b,0xff,0xa4,0x5b,0xff,0xb0,0x00,
0x00,0x02,0xef,0xff,0xff,0xfe,0x30,0x00,0x00,0x00,0x18,0xce,0xfd,0x92,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0xcf,0xf9,0x00,0x00,0x00,0x00,0x00,0x09,0xff,0xf9,0x00,0x00,
0x00,0x00,0x00,0x5f,0xdf,0xf9,0x00,0x00,0x00,0x00,0x02,0xef,0x5f,0xf9,0x00,0x00,0x00,0x00,0x0b,0xf9,0x1f,0xf9,0x00,0x00,
0x00,0x00,0x8f,0xc1,0x1f,0xf9,0x00,0x00,0x00,0x04,0xfe,0x20,0x1f,0xf9,0x00,0x00,0x00,0x1d,0xf6,0x00,0x1f,0xf9,0x00,0x00,
0x00,0x5f,0xff,0xff,0xff,0xff,0xf6,0x00,0x00,0x5f,0xff,0xff,0xff,0xff,0xf6,0x00,0x00,0x01,0x11,0x11,0x1f,0xf9,0x10,0x00,
0x00,0x00,0x00,0x00,0x1f,0xf9,0x00,0x00,0x00,0x00,0x00,0x00,0x1f,0xf9,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x02,0xff,0xff,0xff,0xff,0x30,0x00,0x00,0x03,0xff,0xff,0xff,0xff,0x30,0x00,
0x00,0x04,0xff,0x61,0x11,0x11,0x00,0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,0x00,0x00,0x06,0xff,0x7c,0xee,0x92,0x00,0x00,
0x00,0x07,0xff,0xff,0xff,0xfe,0x20,0x00,0x00,0x08,0xff,0xb5,0x5c,0xff,0x90,0x00,0x00,0x00,0x00,0x00,0x01,0xff,0xd0,0x00,
0x00,0x00,0x00,0x00,0x00,0xef,0xe0,0x00,0x00,0x0a,0xdd,0x00,0x01,0xff,0xc0,0x00,0x00,0x08,0xff,0xa4,0x4c,0xff,0x70,0x00,
0x00,0x01,0xdf,0xff,0xff,0xfb,0x00,0x00,0x00,0x00,0x18,0xce,0xec,0x60,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x03,0xae,0xec,0x70,0x00,0x00,0x00,0x00,0x5f,0xff,0xff,0xf8,0x00,0x00,
0x00,0x01,0xef,0xe6,0x4c,0xff,0x20,0x00,0x00,0x06,0xff,0x70,0x03,0xeb,0x40,0x00,0x00,0x09,0xff,0x20,0x00,0x00,0x00,0x00,
0x00,0x0b,0xff,0x3b,0xee,0xb3,0x00,0x00,0x00,0x0c,0xff,0xef,0xff,0xfe,0x30,0x00,0x00,0x0b,0xff,0xa2,0x18,0xff,0xa0,0x00,
0x00,0x09,0xff,0x20,0x00,0xef,0xd0,0x00,0x00,0x05,0xff,0x40,0x00,0xef,0xc0,0x00,0x00,0x01,0xdf,0xd4,0x3a,0xff,0x90,0x00,
0x00,0x00,0x4f,0xff,0xff,0xfd,0x10,0x00,0x00,0x00,0x03,0xae,0xfd,0x91,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0b,0xff,0xff,0xff,0xff,0xa0,0x00,0x00,0x0b,0xff,0xff,0xff,0xff,0xa0,0x00,
0x00,0x03,0x44,0x44,0x46,0xff,0x60,0x00,0x00,0x00,0x00,0x00,0x1d,0xfb,0x00,0x00,0x00,0x00,0x00,0x00,0x9f,0xe2,0x00,0x00,
0x00,0x00,0x00,0x04,0xff,0x70,0x00,0x00,0x00,0x00,0x00,0x0d,0xfd,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,
0x00,0x00,0x00,0xcf,0xe1,0x00,0x00,0x00,0x00,0x00,0x02,0xff,0xa0,0x00,0x00,0x00,0x00,0x00,0x06,0xff,0x60,0x00,0x00,0x00,
0x00,0x00,0x09,0xff,0x40,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0x20,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0xce,0xfd,0x92,0x00,0x00,0x00,0x01,0xef,0xff,0xff,0xfe,0x20,0x00,
0x00,0x07,0xff,0x80,0x09,0xff,0x70,0x00,0x00,0x08,0xff,0x30,0x04,0xff,0x80,0x00,0x00,0x03,0xff,0xa1,0x1a,0xff,0x30,0x00,
0x00,0x00,0x5c,0xff,0xff,0xc4,0x00,0x00,0x00,0x00,0x7d,0xff,0xff,0xe7,0x00,0x00,0x00,0x07,0xff,0x70,0x07,0xff,0x70,0x00,
0x00,0x0c,0xfe,0x00,0x00,0xef,0xd0,0x00,0x00,0x0e,0xfe,0x00,0x00,0xff,0xe0,0x00,0x00,0x0a,0xff,0x80,0x07,0xff,0xa0,0x00,
0x00,0x02,0xef,0xff,0xff,0xfe,0x20,0x00,0x00,0x00,0x29,0xdf,0xfd,0x92,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0xdf,0xeb,0x50,0x00,0x00,0x00,0x01,0xcf,0xff,0xff,0xf7,0x00,0x00,
0x00,0x07,0xff,0xb3,0x5e,0xff,0x20,0x00,0x00,0x0c,0xff,0x10,0x06,0xff,0x70,0x00,0x00,0x0d,0xfe,0x00,0x02,0xff,0xa0,0x00,
0x00,0x0c,0xff,0x10,0x03,0xff,0xb0,0x00,0x00,0x08,0xff,0xa2,0x3c,0xff,0xc0,0x00,0x00,0x01,0xef,0xff,0xfe,0xef,0xb0,0x00,
0x00,0x00,0x2a,0xee,0xb3,0xff,0x90,0x00,0x00,0x00,0x00,0x00,0x03,0xff,0x50,0x00,0x00,0x05,0xde,0x73,0x5d,0xfd,0x00,0x00,
0x00,0x01,0xef,0xff,0xff,0xf4,0x00,0x00,0x00,0x00,0x29,0xdf,0xea,0x30,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,
0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf6,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x5f,0xf8,0x00,0x00,0x00,0x00,0x00,0x00,0x5f,0xf8,0x00,0x00,0x00,0x00,0x00,0x00,0x5f,0xf8,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x5f,0xfa,0x00,0x00,0x00,
0x00,0x00,0x00,0x9f,0xf2,0x00,0x00,0x00,0x00,0x00,0x00,0xdf,0xa0,0x00,0x00,0x00,0x00,0x00,0x02,0xff,0x20,0x00,0x00,0x00,
0x00,0x00,0x06,0xf9,0x00,0x00,0x00,0x00,0x00,0x00,0x0a,0xf2,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x27,0xc0,0x00,
0x00,0x00,0x00,0x02,0x7c,0xff,0xf0,0x00,0x00,0x00,0x27,0xcf,0xff,0xfb,0x60,0x00,0x00,0x0b,0xff,0xff,0xb6,0x10,0x00,0x00,
0x00,0x0f,0xfc,0x72,0x00,0x00,0x00,0x00,0x00,0x0f,0xfc,0x72,0x00,0x00,0x00,0x00,0x00,0x0b,0xff,0xff,0xb6,0x10,0x00,0x00,
0x00,0x00,0x16,0xcf,0xff,0xfb,0x60,0x00,0x00,0x00,0x00,0x02,0x7c,0xff,0xf0,0x00,0x00,0x00,0x00,0x00,0x00,0x27,0xc0,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0f,0xff,0xff,0xff,0xff,0xf0,0x00,0x00,0x0f,0xff,0xff,0xff,0xff,0xf0,0x00,
0x00,0x03,0x33,0x33,0x33,0x33,0x30,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x02,0x22,0x22,0x22,0x22,0x20,0x00,
0x00,0x0f,0xff,0xff,0xff,0xff,0xf0,0x00,0x00,0x0f,0xff,0xff,0xff,0xff,0xf0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0c,0x72,0x00,0x00,0x00,0x00,0x00,
0x00,0x0f,0xff,0xc7,0x20,0x00,0x00,0x00,0x00,0x06,0xbf,0xff,0xfc,0x72,0x00,0x00,0x00,0x00,0x01,0x6c,0xff,0xff,0xb0,0x00,
0x00,0x00,0x00,0x00,0x27,0xcf,0xf0,0x00,0x00,0x00,0x00,0x00,0x27,0xcf,0xf0,0x00,0x00,0x00,0x01,0x6b,0xff,0xff,0xb0,0x00,
0x00,0x06,0xbf,0xff,0xfc,0x61,0x00,0x00,0x00,0x0f,0xff,0xc7,0x20,0x00,0x00,0x00,0x00,0x0c,0x72,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x29,0xdf,0xec,0x71,0x00,0x00,0x00,0x03,0xef,0xff,0xff,0xfe,0x20,0x00,
0x00,0x0d,0xff,0x94,0x4a,0xff,0xa0,0x00,0x00,0x2e,0xea,0x00,0x00,0xef,0xd0,0x00,0x00,0x00,0x00,0x00,0x03,0xff,0xa0,0x00,
0x00,0x00,0x00,0x00,0x4e,0xfe,0x20,0x00,0x00,0x00,0x00,0x07,0xff,0xc2,0x00,0x00,0x00,0x00,0x00,0x5f,0xfa,0x00,0x00,0x00,
0x00,0x00,0x00,0xbf,0xd0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0xe0,0x00,0x00,0x00,
0x00,0x00,0x00,0xef,0xe0,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0xe0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x8d,0xfd,0x71,0x00,0x00,
0x00,0x00,0x1c,0xd6,0x46,0xeb,0x00,0x00,0x00,0x00,0xbd,0x10,0x00,0x2e,0x70,0x00,0x00,0x05,0xf3,0x00,0x00,0x07,0xe0,0x00,
0x00,0x0b,0xb0,0x3c,0xe5,0xa7,0xf4,0x00,0x00,0x0f,0x52,0xea,0x4c,0xf5,0xd7,0x00,0x00,0x3f,0x29,0xd0,0x0a,0xf2,0xb8,0x00,
0x00,0x6e,0x0e,0x80,0x0a,0xe0,0xa9,0x00,0x00,0x7d,0x2f,0x50,0x0b,0xb0,0xb9,0x00,0x00,0x8c,0x4f,0x40,0x0e,0x90,0xc7,0x00,
0x00,0x8c,0x4f,0x40,0x2f,0x60,0xe5,0x00,0x00,0x7d,0x3f,0x50,0x8f,0x43,0xf1,0x00,0x00,0x5f,0x1d,0xb6,0xdc,0x7b,0xa0,0x00,
0x00,0x1f,0x44,0xdd,0x36,0xeb,0x10,0x00,0x00,0x0b,0xa0,0x00,0x00,0x00,0x00,0x00,0x00,0x04,0xf5,0x00,0x00,0x3b,0x00,0x00,
0x00,0x00,0x7f,0x95,0x59,0xf9,0x00,0x00,0x00,0x00,0x05,0xce,0xeb,0x40,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xdf,0xfd,0x00,0x00,0x00,0x00,0x00,0x03,0xff,0xff,0x30,0x00,0x00,
0x00,0x00,0x08,0xfd,0xdf,0x80,0x00,0x00,0x00,0x00,0x0d,0xf9,0x9f,0xd0,0x00,0x00,0x00,0x00,0x3f,0xf5,0x5f,0xf3,0x00,0x00,
0x00,0x00,0x8f,0xf1,0x1f,0xf8,0x00,0x00,0x00,0x00,0xdf,0xc0,0x0c,0xfd,0x00,0x00,0x00,0x03,0xff,0x80,0x08,0xff,0x30,0x00,
0x00,0x08,0xff,0xff,0xff,0xff,0x80,0x00,0x00,0x0d,0xff,0xff,0xff,0xff,0xd0,0x00,0x00,0x3f,0xfb,0x33,0x33,0xaf,0xf3,0x00,
0x00,0x8f,0xf5,0x00,0x00,0x5f,0xf8,0x00,0x00,0xdf,0xf1,0x00,0x00,0x1f,0xfd,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0xff,0xfe,0xb4,0x00,0x00,0x00,0x0a,0xff,0xff,0xff,0xff,0x40,0x00,
0x00,0x0a,0xff,0x52,0x39,0xff,0xb0,0x00,0x00,0x0a,0xff,0x30,0x02,0xff,0xb0,0x00,0x00,0x0a,0xff,0x30,0x07,0xff,0x70,0x00,
0x00,0x0a,0xff,0xff,0xff,0xd7,0x00,0x00,0x00,0x0a,0xff,0xff,0xff,0xea,0x20,0x00,0x00,0x0a,0xff,0x52,0x24,0xdf,0xe2,0x00,
0x00,0x0a,0xff,0x30,0x00,0x6f,0xf7,0x00,0x00,0x0a,0xff,0x30,0x00,0x6f,0xf8,0x00,0x00,0x0a,0xff,0x52,0x24,0xdf,0xf5,0x00,
0x00,0x0a,0xff,0xff,0xff,0xff,0xc0,0x00,0x00,0x0a,0xff,0xff,0xfe,0xc7,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x06,0xbe,0xfd,0x81,0x00,0x00,0x00,0x00,0xaf,0xff,0xff,0xfd,0x20,0x00,
0x00,0x06,0xff,0xe7,0x5a,0xff,0xb0,0x00,0x00,0x0c,0xff,0x50,0x00,0xbc,0x90,0x00,0x00,0x1f,0xfe,0x00,0x00,0x00,0x00,0x00,
0x00,0x3f,0xfc,0x00,0x00,0x00,0x00,0x00,0x00,0x3f,0xfb,0x00,0x00,0x00,0x00,0x00,0x00,0x2f,0xfc,0x00,0x00,0x00,0x00,0x00,
0x00,0x1f,0xfe,0x00,0x00,0x00,0x00,0x00,0x00,0x0b,0xff,0x60,0x00,0x8d,0xb3,0x00,0x00,0x05,0xff,0xe7,0x48,0xff,0xd0,0x00,
0x00,0x00,0x9f,0xff,0xff,0xfe,0x30,0x00,0x00,0x00,0x05,0xbe,0xfd,0x92,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x02,0x33,0x32,0x10,0x00,0x00,0x00,0x00,0x0a,0xff,0xff,0xfc,0x50,0x00,0x00,0x00,0x0a,0xff,0xff,0xff,0xf9,0x00,0x00,
0x00,0x0a,0xff,0x42,0x6e,0xff,0x60,0x00,0x00,0x0a,0xff,0x30,0x04,0xff,0xc0,0x00,0x00,0x0a,0xff,0x30,0x00,0xdf,0xf1,0x00,
0x00,0x0a,0xff,0x30,0x00,0xbf,0xf2,0x00,0x00,0x0a,0xff,0x30,0x00,0xaf,0xf3,0x00,0x00,0x0a,0xff,0x30,0x00,0xbf,0xf2,0x00,
0x00,0x0a,0xff,0x30,0x00,0xef,0xe0,0x00,0x00,0x0a,0xff,0x30,0x06,0xff,0xb0,0x00,0x00,0x0a,0xff,0x64,0x8f,0xff,0x40,0x00,
0x00,0x0a,0xff,0xff,0xff,0xf7,0x00,0x00,0x00,0x0a,0xff,0xff,0xea,0x40,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0xff,0xff,0xff,0xc0,0x00,0x00,0x0a,0xff,0xff,0xff,0xff,0xc0,0x00,
0x00,0x0a,0xff,0x64,0x44,0x44,0x30,0x00,0x00,0x0a,0xff,0x30,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0x30,0x00,0x00,0x00,0x00,
0x00,0x0a,0xff,0xff,0xff,0xff,0x30,0x00,0x00,0x0a,0xff,0xff,0xff,0xff,0x30,0x00,0x00,0x0a,0xff,0x64,0x44,0x44,0x10,0x00,
0x00,0x0a,0xff,0x30,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0x30,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0x64,0x44,0x44,0x41,0x00,
0x00,0x0a,0xff,0xff,0xff,0xff,0xf3,0x00,0x00,0x0a,0xff,0xff,0xff,0xff,0xf3,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x06,0xff,0xff,0xff,0xff,0xc0,0x00,0x00,0x06,0xff,0xff,0xff,0xff,0xc0,0x00,
0x00,0x06,0xff,0x94,0x44,0x44,0x30,0x00,0x00,0x06,0xff,0x80,0x00,0x00,0x00,0x00,0x00,0x06,0xff,0x80,0x00,0x00,0x00,0x00,
0x00,0x06,0xff,0xff,0xff,0xff,0x90,0x00,0x00,0x06,0xff,0xff,0xff,0xff,0x90,0x00,0x00,0x06,0xff,0x94,0x44,0x44,0x20,0x00,
0x00,0x06,0xff,0x80,0x00,0x00,0x00,0x00,0x00,0x06,0xff,0x80,0x00,0x00,0x00,0x00,0x00,0x06,0xff,0x80,0x00,0x00,0x00,0x00,
0x00,0x06,0xff,0x80,0x00,0x00,0x00,0x00,0x00,0x06,0xff,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x06,0xce,0xec,0x70,0x00,0x00,0x00,0x00,0xaf,0xff,0xff,0xfa,0x00,0x00,
0x00,0x06,0xff,0xe7,0x5c,0xff,0x50,0x00,0x00,0x0c,0xff,0x30,0x02,0xeb,0x60,0x00,0x00,0x1f,0xfd,0x00,0x00,0x00,0x00,0x00,
0x00,0x3f,0xfb,0x00,0x00,0x00,0x00,0x00,0x00,0x3f,0xfb,0x04,0xff,0xff,0xf0,0x00,0x00,0x2f,0xfc,0x04,0xff,0xff,0xf0,0x00,
0x00,0x0f,0xfe,0x01,0x22,0xaf,0xf0,0x00,0x00,0x0b,0xff,0x50,0x00,0x9f,0xf0,0x00,0x00,0x04,0xff,0xe7,0x58,0xef,0xf0,0x00,
0x00,0x00,0x8f,0xff,0xff,0xff,0x70,0x00,0x00,0x00,0x05,0xbe,0xfd,0x82,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0x40,0x03,0xff,0xa0,0x00,0x00,0x0a,0xff,0x40,0x03,0xff,0xa0,0x00,
0x00,0x0a,0xff,0x40,0x03,0xff,0xa0,0x00,0x00,0x0a,0xff,0x40,0x03,0xff,0xa0,0x00,0x00,0x0a,0xff,0x40,0x03,0xff,0xa0,0x00,
0x00,0x0a,0xff,0xff,0xff,0xff,0xa0,0x00,0x00,0x0a,0xff,0xff,0xff,0xff,0xa0,0x00,0x00,0x0a,0xff,0x86,0x68,0xff,0xa0,0x00,
0x00,0x0a,0xff,0x40,0x03,0xff,0xa0,0x00,0x00,0x0a,0xff,0x40,0x03,0xff,0xa0,0x00,0x00,0x0a,0xff,0x40,0x03,0xff,0xa0,0x00,
0x00,0x0a,0xff,0x40,0x03,0xff,0xa0,0x00,0x00,0x0a,0xff,0x40,0x03,0xff,0xa0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x07,0xff,0xff,0xff,0xff,0x70,0x00,0x00,0x07,0xff,0xff,0xff,0xff,0x70,0x00,
0x00,0x02,0x44,0x8f,0xf9,0x44,0x20,0x00,0x00,0x00,0x00,0x6f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf7,0x00,0x00,0x00,
0x00,0x00,0x00,0x6f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf7,0x00,0x00,0x00,
0x00,0x00,0x00,0x6f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xf7,0x00,0x00,0x00,0x00,0x02,0x44,0x8f,0xf9,0x44,0x20,0x00,
0x00,0x07,0xff,0xff,0xff,0xff,0x70,0x00,0x00,0x07,0xff,0xff,0xff,0xff,0x70,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xdf,0xff,0xfe,0x00,0x00,0x00,0x00,0x00,0xdf,0xff,0xfe,0x00,0x00,
0x00,0x00,0x00,0x34,0x4e,0xfe,0x00,0x00,0x00,0x00,0x00,0x00,0x0e,0xfe,0x00,0x00,0x00,0x00,0x00,0x00,0x0e,0xfe,0x00,0x00,
0x00,0x00,0x00,0x00,0x0e,0xfe,0x00,0x00,0x00,0x00,0x00,0x00,0x0e,0xfe,0x00,0x00,0x00,0x00,0x00,0x00,0x0e,0xfe,0x00,0x00,
0x00,0x09,0xcd,0x00,0x0e,0xfe,0x00,0x00,0x00,0x0c,0xff,0x30,0x1f,0xfd,0x00,0x00,0x00,0x06,0xff,0xc5,0xaf,0xf9,0x00,0x00,
0x00,0x00,0xcf,0xff,0xff,0xe2,0x00,0x00,0x00,0x00,0x18,0xdf,0xe9,0x20,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0x30,0x01,0xdf,0xf6,0x00,0x00,0x0a,0xff,0x30,0x0a,0xff,0x90,0x00,
0x00,0x0a,0xff,0x30,0x6f,0xfc,0x00,0x00,0x00,0x0a,0xff,0x32,0xef,0xe1,0x00,0x00,0x00,0x0a,0xff,0x4c,0xff,0x30,0x00,0x00,
0x00,0x0a,0xff,0xcf,0xf8,0x00,0x00,0x00,0x00,0x0a,0xff,0xff,0xfd,0x10,0x00,0x00,0x00,0x0a,0xff,0xfd,0xff,0x80,0x00,0x00,
0x00,0x0a,0xff,0xa1,0xef,0xf3,0x00,0x00,0x00,0x0a,0xff,0x30,0x7f,0xfc,0x00,0x00,0x00,0x0a,0xff,0x30,0x0d,0xff,0x60,0x00,
0x00,0x0a,0xff,0x30,0x04,0xff,0xe2,0x00,0x00,0x0a,0xff,0x30,0x00,0xaf,0xfa,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0xe0,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0xe0,0x00,0x00,0x00,0x00,
0x00,0x00,0xef,0xe0,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0xe0,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0xe0,0x00,0x00,0x00,0x00,
0x00,0x00,0xef,0xe0,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0xe0,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0xe0,0x00,0x00,0x00,0x00,
0x00,0x00,0xef,0xe0,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0xe0,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0xe4,0x44,0x44,0x30,0x00,
0x00,0x00,0xef,0xff,0xff,0xff,0xe0,0x00,0x00,0x00,0xef,0xff,0xff,0xff,0xe0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0f,0xff,0x70,0x06,0xff,0xf0,0x00,0x00,0x0f,0xff,0xb0,0x09,0xff,0xf0,0x00,
0x00,0x0f,0xfe,0xf0,0x0d,0xef,0xf0,0x00,0x00,0x0f,0xfb,0xf4,0x2f,0xbf,0xf0,0x00,0x00,0x0f,0xf8,0xf8,0x6f,0x9f,0xf0,0x00,
0x00,0x0f,0xf5,0xfb,0xaf,0x5f,0xf0,0x00,0x00,0x0f,0xf2,0xee,0xce,0x2f,0xf0,0x00,0x00,0x0f,0xf2,0xaf,0xfb,0x2f,0xf0,0x00,
0x00,0x0f,0xf2,0x7f,0xf7,0x2f,0xf0,0x00,0x00,0x0f,0xf2,0x3f,0xf3,0x2f,0xf0,0x00,0x00,0x0f,0xf2,0x00,0x00,0x2f,0xf0,0x00,
0x00,0x0f,0xf2,0x00,0x00,0x2f,0xf0,0x00,0x00,0x0f,0xf2,0x00,0x00,0x2f,0xf0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0xc0,0x00,0xcf,0xa0,0x00,0x00,0x0a,0xff,0xf3,0x00,0xcf,0xa0,0x00,
0x00,0x0a,0xff,0xf9,0x00,0xcf,0xa0,0x00,0x00,0x0a,0xfe,0xfe,0x00,0xcf,0xa0,0x00,0x00,0x0a,0xfb,0xef,0x50,0xcf,0xa0,0x00,
0x00,0x0a,0xfc,0x9f,0xb0,0xcf,0xa0,0x00,0x00,0x0a,0xfc,0x3f,0xf2,0xcf,0xa0,0x00,0x00,0x0a,0xfc,0x0c,0xf8,0xcf,0xa0,0x00,
0x00,0x0a,0xfc,0x06,0xfd,0xbf,0xa0,0x00,0x00,0x0a,0xfc,0x01,0xff,0xdf,0xa0,0x00,0x00,0x0a,0xfc,0x00,0xaf,0xff,0xa0,0x00,
0x00,0x0a,0xfc,0x00,0x4f,0xff,0xa0,0x00,0x00,0x0a,0xfc,0x00,0x0d,0xff,0xa0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x07,0xce,0xec,0x70,0x00,0x00,0x00,0x00,0xbf,0xff,0xff,0xfb,0x00,0x00,
0x00,0x07,0xff,0xd5,0x5d,0xff,0x70,0x00,0x00,0x0d,0xff,0x20,0x02,0xff,0xd0,0x00,0x00,0x2f,0xfc,0x00,0x00,0xcf,0xf2,0x00,
0x00,0x4f,0xfa,0x00,0x00,0xaf,0xf4,0x00,0x00,0x4f,0xfa,0x00,0x00,0xaf,0xf4,0x00,0x00,0x4f,0xfb,0x00,0x00,0xbf,0xf4,0x00,
0x00,0x2f,0xfd,0x00,0x00,0xdf,0xf2,0x00,0x00,0x0d,0xff,0x30,0x03,0xff,0xd0,0x00,0x00,0x07,0xff,0xd5,0x5d,0xff,0x70,0x00,
0x00,0x00,0xbf,0xff,0xff,0xfb,0x00,0x00,0x00,0x00,0x07,0xce,0xec,0x70,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0xff,0xfd,0xa3,0x00,0x00,0x00,0x0a,0xff,0xff,0xff,0xff,0x50,0x00,
0x00,0x0a,0xff,0x64,0x5a,0xff,0xe0,0x00,0x00,0x0a,0xff,0x30,0x00,0xdf,0xf2,0x00,0x00,0x0a,0xff,0x30,0x00,0xdf,0xf1,0x00,
0x00,0x0a,0xff,0x63,0x4a,0xff,0xc0,0x00,0x00,0x0a,0xff,0xff,0xff,0xfe,0x30,0x00,0x00,0x0a,0xff,0xff,0xfd,0x92,0x00,0x00,
0x00,0x0a,0xff,0x30,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0x30,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0x30,0x00,0x00,0x00,0x00,
0x00,0x0a,0xff,0x30,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0x30,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x07,0xce,0xec,0x70,0x00,0x00,0x00,0x00,0xbf,0xff,0xff,0xfb,0x00,0x00,
0x00,0x07,0xff,0xd5,0x5d,0xff,0x70,0x00,0x00,0x0d,0xff,0x20,0x03,0xff,0xd0,0x00,0x00,0x2f,0xfc,0x00,0x00,0xcf,0xf2,0x00,
0x00,0x4f,0xfa,0x00,0x00,0xaf,0xf4,0x00,0x00,0x4f,0xfa,0x00,0x00,0xaf,0xf4,0x00,0x00,0x4f,0xfa,0x00,0x00,0xaf,0xf4,0x00,
0x00,0x2f,0xfc,0x00,0x00,0xcf,0xf2,0x00,0x00,0x0e,0xff,0x20,0x02,0xff,0xe0,0x00,0x00,0x08,0xff,0xc3,0x3c,0xff,0x80,0x00,
0x00,0x01,0xcf,0xff,0xff,0xfc,0x10,0x00,0x00,0x00,0x19,0xef,0xfe,0x91,0x00,0x00,0x00,0x00,0x00,0x2f,0xfd,0x00,0x00,0x00,
0x00,0x00,0x00,0x0b,0xff,0xa3,0x21,0x00,0x00,0x00,0x00,0x02,0xef,0xff,0xf6,0x00,0x00,0x00,0x00,0x00,0x2a,0xef,0xd5,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0a,0xff,0xff,0xfe,0xa4,0x00,0x00,0x00,0x0a,0xff,0xff,0xff,0xff,0x70,0x00,
0x00,0x0a,0xff,0x64,0x49,0xff,0xf1,0x00,0x00,0x0a,0xff,0x30,0x00,0xbf,0xf4,0x00,0x00,0x0a,0xff,0x30,0x00,0xaf,0xf3,0x00,
0x00,0x0a,0xff,0x30,0x15,0xff,0xe1,0x00,0x00,0x0a,0xff,0xff,0xff,0xff,0x50,0x00,0x00,0x0a,0xff,0xff,0xff,0xd3,0x00,0x00,
0x00,0x0a,0xff,0x64,0xdf,0xf3,0x00,0x00,0x00,0x0a,0xff,0x30,0x5f,0xfc,0x00,0x00,0x00,0x0a,0xff,0x30,0x0b,0xff,0x60,0x00,
0x00,0x0a,0xff,0x30,0x03,0xff,0xe1,0x00,0x00,0x0a,0xff,0x30,0x00,0x8f,0xfa,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x28,0xce,0xec,0x81,0x00,0x00,0x00,0x03,0xef,0xff,0xff,0xfd,0x10,0x00,
0x00,0x0c,0xff,0x61,0x2a,0xff,0x90,0x00,0x00,0x0e,0xfd,0x00,0x00,0xed,0xa0,0x00,0x00,0x0c,0xff,0x81,0x00,0x00,0x00,0x00,
0x00,0x04,0xff,0xff,0xc8,0x30,0x00,0x00,0x00,0x00,0x4b,0xff,0xff,0xfb,0x20,0x00,0x00,0x00,0x00,0x15,0x9e,0xff,0xd0,0x00,
0x00,0x00,0x00,0x00,0x01,0xcf,0xf4,0x00,0x00,0x5c,0xe6,0x00,0x00,0x7f,0xf5,0x00,0x00,0x3f,0xfe,0x73,0x36,0xef,0xf2,0x00,
0x00,0x07,0xff,0xff,0xff,0xff,0x70,0x00,0x00,0x00,0x39,0xde,0xfd,0xa3,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xff,0xff,0xff,0xff,0xf6,0x00,0x00,0x6f,0xff,0xff,0xff,0xff,0xf6,0x00,
0x00,0x14,0x44,0x9f,0xf9,0x44,0x41,0x00,0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,
0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,
0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,
0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0b,0xff,0x20,0x02,0xff,0xb0,0x00,0x00,0x0b,0xff,0x20,0x02,0xff,0xb0,0x00,
0x00,0x0b,0xff,0x20,0x02,0xff,0xb0,0x00,0x00,0x0b,0xff,0x20,0x02,0xff,0xb0,0x00,0x00,0x0b,0xff,0x20,0x02,0xff,0xb0,0x00,
0x00,0x0b,0xff,0x20,0x02,0xff,0xb0,0x00,0x00,0x0b,0xff,0x20,0x02,0xff,0xb0,0x00,0x00,0x0b,0xff,0x20,0x02,0xff,0xb0,0x00,
0x00,0x0b,0xff,0x30,0x03,0xff,0xa0,0x00,0x00,0x09,0xff,0x50,0x06,0xff,0x80,0x00,0x00,0x05,0xff,0xd5,0x6e,0xff,0x40,0x00,
0x00,0x00,0xcf,0xff,0xff,0xfa,0x00,0x00,0x00,0x00,0x18,0xdf,0xec,0x70,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xcf,0xf3,0x00,0x00,0x2f,0xfc,0x00,0x00,0x7f,0xf7,0x00,0x00,0x7f,0xf7,0x00,
0x00,0x2f,0xfc,0x00,0x00,0xbf,0xf2,0x00,0x00,0x0b,0xff,0x20,0x01,0xff,0xc0,0x00,0x00,0x06,0xff,0x60,0x06,0xff,0x60,0x00,
0x00,0x01,0xff,0xb0,0x0a,0xff,0x10,0x00,0x00,0x00,0xbf,0xf1,0x0e,0xfb,0x00,0x00,0x00,0x00,0x5f,0xf5,0x4f,0xf6,0x00,0x00,
0x00,0x00,0x1e,0xf9,0x9f,0xf1,0x00,0x00,0x00,0x00,0x0a,0xfd,0xdf,0xa0,0x00,0x00,0x00,0x00,0x05,0xff,0xff,0x50,0x00,0x00,
0x00,0x00,0x00,0xef,0xfe,0x10,0x00,0x00,0x00,0x00,0x00,0x9f,0xfa,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0x90,0x00,0x00,0x09,0xfe,0x00,0x00,0xbf,0xb0,0x00,0x00,0x0b,0xfb,0x00,
0x00,0x9f,0xd0,0x00,0x00,0x0d,0xf9,0x00,0x00,0x7f,0xf0,0x00,0x00,0x0e,0xf7,0x00,0x00,0x4f,0xf2,0x1f,0xf2,0x1f,0xf4,0x00,
0x00,0x2f,0xf4,0x6f,0xf6,0x3f,0xf2,0x00,0x00,0x0e,0xf5,0xbf,0xfb,0x5f,0xe0,0x00,0x00,0x0c,0xf7,0xfe,0xef,0x7f,0xc0,0x00,
0x00,0x0a,0xfc,0xfa,0xaf,0xbf,0xa0,0x00,0x00,0x07,0xff,0xf6,0x6f,0xff,0x70,0x00,0x00,0x05,0xff,0xf2,0x2f,0xff,0x50,0x00,
0x00,0x03,0xff,0xd0,0x0d,0xff,0x30,0x00,0x00,0x00,0xff,0x90,0x09,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x4f,0xfb,0x00,0x00,0xbf,0xf4,0x00,0x00,0x09,0xff,0x60,0x05,0xff,0x90,0x00,
0x00,0x01,0xdf,0xe1,0x1e,0xfd,0x10,0x00,0x00,0x00,0x4f,0xf9,0x9f,0xf3,0x00,0x00,0x00,0x00,0x09,0xff,0xff,0x80,0x00,0x00,
0x00,0x00,0x01,0xdf,0xfc,0x00,0x00,0x00,0x00,0x00,0x00,0xbf,0xfa,0x00,0x00,0x00,0x00,0x00,0x06,0xff,0xff,0x50,0x00,0x00,
0x00,0x00,0x2e,0xfd,0xcf,0xe1,0x00,0x00,0x00,0x00,0xbf,0xf4,0x3f,0xfa,0x00,0x00,0x00,0x06,0xff,0x90,0x09,0xff,0x50,0x00,
0x00,0x1e,0xfe,0x10,0x01,0xef,0xe1,0x00,0x00,0xaf,0xf5,0x00,0x00,0x5f,0xfa,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xaf,0xf4,0x00,0x00,0x5f,0xfa,0x00,0x00,0x2f,0xfc,0x00,0x00,0xcf,0xf2,0x00,
0x00,0x08,0xff,0x50,0x05,0xff,0x80,0x00,0x00,0x01,0xef,0xc0,0x0c,0xfe,0x10,0x00,0x00,0x00,0x6f,0xf5,0x5f,0xf6,0x00,0x00,
0x00,0x00,0x0d,0xfc,0xdf,0xd0,0x00,0x00,0x00,0x00,0x04,0xff,0xff,0x40,0x00,0x00,0x00,0x00,0x00,0xbf,0xfb,0x00,0x00,0x00,
0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,
0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x7f,0xf7,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x06,0xff,0xff,0xff,0xff,0xb0,0x00,0x00,0x06,0xff,0xff,0xff,0xff,0xb0,0x00,
0x00,0x02,0x44,0x44,0x4d,0xff,0x50,0x00,0x00,0x00,0x00,0x00,0x8f,0xf9,0x00,0x00,0x00,0x00,0x00,0x04,0xff,0xc0,0x00,0x00,
0x00,0x00,0x00,0x2e,0xfe,0x20,0x00,0x00,0x00,0x00,0x00,0xcf,0xf5,0x00,0x00,0x00,0x00,0x00,0x08,0xff,0x90,0x00,0x00,0x00,
0x00,0x00,0x5f,0xfc,0x00,0x00,0x00,0x00,0x00,0x02,0xef,0xe2,0x00,0x00,0x00,0x00,0x00,0x0c,0xff,0x94,0x44,0x44,0x40,0x00,
0x00,0x2f,0xff,0xff,0xff,0xff,0xf2,0x00,0x00,0x2f,0xff,0xff,0xff,0xff,0xf2,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x05,0xff,0xff,0xf8,0x00,0x00,
0x00,0x00,0x05,0xff,0xdd,0xd7,0x00,0x00,0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,
0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,
0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,
0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,
0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,
0x00,0x00,0x05,0xff,0x40,0x00,0x00,0x00,0x00,0x00,0x05,0xff,0xdd,0xd7,0x00,0x00,0x00,0x00,0x05,0xff,0xff,0xf8,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0d,0xf6,0x00,0x00,0x00,0x00,0x00,
0x00,0x05,0xfd,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xcf,0x70,0x00,0x00,0x00,0x00,0x00,0x00,0x4f,0xe1,0x00,0x00,0x00,0x00,
0x00,0x00,0x0b,0xf8,0x00,0x00,0x00,0x00,0x00,0x00,0x03,0xfe,0x10,0x00,0x00,0x00,0x00,0x00,0x00,0xaf,0x90,0x00,0x00,0x00,
0x00,0x00,0x00,0x2f,0xf2,0x00,0x00,0x00,0x00,0x00,0x00,0x09,0xfa,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0xef,0x30,0x00,0x00,
0x00,0x00,0x00,0x00,0x8f,0xb0,0x00,0x00,0x00,0x00,0x00,0x00,0x1e,0xf4,0x00,0x00,0x00,0x00,0x00,0x00,0x07,0xfc,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0xdf,0x50,0x00,0x00,0x00,0x00,0x00,0x00,0x6f,0xd0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x8f,0xff,0xff,0x50,0x00,0x00,
0x00,0x00,0x7d,0xdd,0xff,0x50,0x00,0x00,0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,
0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,
0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,
0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,
0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,
0x00,0x00,0x00,0x04,0xff,0x50,0x00,0x00,0x00,0x00,0x7d,0xdd,0xff,0x50,0x00,0x00,0x00,0x00,0x8f,0xff,0xff,0x50,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xef,0xf9,0x00,0x00,0x00,0x00,0x00,0x06,0xfd,0xff,0x10,0x00,0x00,
0x00,0x00,0x0c,0xf6,0xbf,0x70,0x00,0x00,0x00,0x00,0x3f,0xe0,0x4f,0xd0,0x00,0x00,0x00,0x00,0xaf,0x80,0x0d,0xf5,0x00,0x00,
0x00,0x01,0xff,0x20,0x07,0xfb,0x00,0x00,0x00,0x08,0xfa,0x00,0x01,0xff,0x30,0x00,0x00,0x0e,0xf4,0x00,0x00,0x9f,0x90,0x00,
0x00,0x5f,0xd0,0x00,0x00,0x3f,0xe1,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x01,0xee,0xee,0xee,0xee,0xee,0xee,0x10,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};
static u32 fontAtlas[FT_AW * FT_AH] __attribute__((aligned(64)));
static GSTEXTURE fontTex;
static int useFont = 0;

/* ---- fonte GRANDE (2x): para titulos e textos de escala >= 0.8. A fonte de 16x24 esticada 2x ficava borrada/serrilhada; aqui cada letra
   e ampliada ao carregar (interpolacao + curva de contraste = bordas lisas) e desenhada quase 1:1. Se faltar VRAM, nada muda (useBig = 0) ---- */
#define FB_CW (FT_CW * 2)
#define FB_CH (FT_CH * 2)
#define FB_AW 512
#define FB_AH 384
#define FB_SCALE 0.8f                              /* a partir desta escala usa a fonte grande */
static u32 fontAtlasBig[FB_AW * FB_AH] __attribute__((aligned(64)));
static GSTEXTURE fontTexBig;
static int useBig = 0;

/* altura de leitura: textos bem pequenos ficavam ilegiveis; a letra fica mais alta (0.26 -> 0.31, 0.30 -> 0.34), mas a LARGURA
   de cada letra continua 24.5*s, igual a fonte antiga, entao nenhum texto/caixa dos menus muda de tamanho. De 0.5 para cima nao muda */
static float legH(float s) { return s < 0.5f ? 0.1f + 0.8f * s : s; }

static float fbCurve(float t)                         /* contraste: transforma o degrau serrilhado em borda lisa */
{
    t = (t - 0.28f) / 0.34f;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

static void initFontBig(const unsigned char (*al)[FT_CH][FT_CW])
{
    static float sm[FB_CH][FB_CW];
    int gi, X, Y, dx, dy;
    for (gi = 0; gi < FT_N; gi++) {
        int gx = (gi % 16) * FB_CW, gy = (gi / 16) * FB_CH;
        for (Y = 0; Y < FB_CH; Y++)
            for (X = 0; X < FB_CW; X++) {
                float sx = (X + 0.5f) * 0.5f - 0.5f, sy = (Y + 0.5f) * 0.5f - 0.5f, v[2][2], fx, fy;
                int x0 = (int)floorf(sx), y0 = (int)floorf(sy), i, j;
                fx = sx - x0; fy = sy - y0;
                for (j = 0; j < 2; j++)
                    for (i = 0; i < 2; i++) {
                        int xx = x0 + i, yy = y0 + j;
                        v[j][i] = (xx < 0 || xx >= FT_CW || yy < 0 || yy >= FT_CH) ? 0.0f : al[gi][yy][xx] / 15.0f;
                    }
                sm[Y][X] = fbCurve((v[0][0] * (1.0f - fx) + v[0][1] * fx) * (1.0f - fy) + (v[1][0] * (1.0f - fx) + v[1][1] * fx) * fy);
            }
        for (Y = 0; Y < FB_CH; Y++)
            for (X = 0; X < FB_CW; X++) {
                float o = sm[Y][X];
                for (dy = -2; dy <= 2; dy++)
                    for (dx = -2; dx <= 2; dx++) {
                        int xx = X + dx, yy = Y + dy;
                        if (dx * dx + dy * dy > 5 || xx < 0 || xx >= FB_CW || yy < 0 || yy >= FB_CH) continue;
                        if (sm[yy][xx] > o) o = sm[yy][xx];
                    }
                fontAtlasBig[(gy + Y) * FB_AW + gx + X]       = 0x00ffffffu | ((u32)(sm[Y][X] * 128.0f + 0.5f) << 24);
                fontAtlasBig[(gy + 192 + Y) * FB_AW + gx + X] = 0x00ffffffu | ((u32)(o * 128.0f + 0.5f) << 24);   /* contorno */
            }
    }
    memset(&fontTexBig, 0, sizeof(fontTexBig));
    fontTexBig.Width = FB_AW; fontTexBig.Height = FB_AH;
    fontTexBig.PSM = GS_PSM_CT32;
    fontTexBig.Mem = (void *)fontAtlasBig;
    fontTexBig.Filter = GS_FILTER_LINEAR;
    fontTexBig.Vram = gsKit_vram_alloc(g, gsKit_texture_size(FB_AW, FB_AH, GS_PSM_CT32), GSKIT_ALLOC_USERBUFFER);
    if (fontTexBig.Vram == GSKIT_ALLOC_ERROR) return;   /* sem VRAM: segue com a fonte normal em todos os tamanhos */
    gsKit_texture_upload(g, &fontTexBig);
    useBig = 1;
}

static void initFontTex(void)
{
    static unsigned char al[FT_N][FT_CH][FT_CW];
    int gi, x, y, dx, dy;
#if !USE_NEW_FONT
    return;
#endif
    for (gi = 0; gi < FT_N; gi++)
        for (y = 0; y < FT_CH; y++)
            for (x = 0; x < FT_CW; x++) {
                int idx = gi * FT_CW * FT_CH + y * FT_CW + x;
                unsigned char by = FNT4[idx >> 1];
                al[gi][y][x] = (idx & 1) ? (by & 15) : (by >> 4);
            }
    for (gi = 0; gi < FT_N; gi++) {
        int gx = (gi % 16) * FT_CW, gy = (gi / 16) * FT_CH;
        for (y = 0; y < FT_CH; y++)
            for (x = 0; x < FT_CW; x++) {
                int v = al[gi][y][x], o = v;
                for (dy = -1; dy <= 1; dy++)
                    for (dx = -1; dx <= 1; dx++) {
                        int yy = y + dy, xx = x + dx;
                        if (yy < 0 || yy >= FT_CH || xx < 0 || xx >= FT_CW) continue;
                        if (al[gi][yy][xx] > o) o = al[gi][yy][xx];
                    }
                fontAtlas[(gy + y) * FT_AW + gx + x]      = 0x00ffffffu | ((u32)((v * 128 + 7) / 15) << 24);
                fontAtlas[(gy + 96 + y) * FT_AW + gx + x] = 0x00ffffffu | ((u32)((o * 128 + 7) / 15) << 24);
            }
    }
    memset(&fontTex, 0, sizeof(fontTex));
    fontTex.Width = FT_AW; fontTex.Height = FT_AH;
    fontTex.PSM = GS_PSM_CT32;
    fontTex.Mem = (void *)fontAtlas;
    fontTex.Filter = GS_FILTER_LINEAR;
    fontTex.Vram = gsKit_vram_alloc(g, gsKit_texture_size(FT_AW, FT_AH, GS_PSM_CT32), GSKIT_ALLOC_USERBUFFER);
    if (fontTex.Vram == GSKIT_ALLOC_ERROR) return;      /* sem VRAM: continua com a fonte padrao */
    gsKit_texture_upload(g, &fontTex);
    useFont = 1;
    initFontBig(al);
}

/* desenha o texto: avanco de 24.5*s por letra (como a fonte antiga), y = topo das maiusculas */
static void textRaw(float x, float y, float s, u64 c, const char *t)
{
    float A, kx, ky, qx, qy, ox, oy;
    int al, outl, pass, big, cw, chh, oo;
    GSTEXTURE *ft;
    u64 olc;
    if (!useFont) { gsKit_fontm_print_scaled(g, fm, x + OX, y + OY, 2, s, c, (char *)t); return; }
    big = useBig && s >= FB_SCALE;                          /* titulos e textos grandes: fonte ampliada (bordas lisas) */
    ft = big ? &fontTexBig : &fontTex; cw = big ? FB_CW : FT_CW; chh = big ? FB_CH : FT_CH; oo = big ? 192 : 96;
    A = 24.5f * s; kx = A / 12.0f; ky = 24.5f * legH(s) / 12.0f;
    qx = FT_CW * kx; qy = FT_CH * ky; ox = 2.0f * kx; oy = 4.0f * ky;
    al = (int)((c >> 24) & 0xff);
    outl = al >= 0x50 && (int)(c & 0xff) + (int)((c >> 8) & 0xff) + (int)((c >> 16) & 0xff) >= 120;   /* sem contorno em texto apagado/escuro */
    olc = GS_SETREG_RGBAQ(0, 0, 0, (al * 15) / 16, 0x00);   /* contorno quase opaco: o texto se destaca em qualquer fundo */
    for (pass = outl ? 0 : 1; pass < 2; pass++) {          /* 1o todos os contornos, 2o as letras (contorno de uma letra nao come a vizinha) */
        const char *q = t;
        float cx = x;
        for (; *q; q++, cx += A) {
            int ch = (unsigned char)*q, gi, u, v;
            float px, py;
            if (ch >= 'a' && ch <= 'z') ch -= 32;
            if (ch <= ' ' || ch > 95) continue;
            gi = ch - 32; u = (gi % 16) * cw; v = (gi / 16) * chh;
            px = cx - ox + OX; py = y - oy + OY;
            if (big) { px = floorf(px + 0.5f); py = floorf(py + 0.5f); }    /* pixel inteiro: sem borrar no meio do pixel */
            if (pass == 0) {
                gsKit_prim_sprite_texture(g, ft, px, py, (float)u, (float)(v + oo), px + qx, py + qy, (float)(u + cw), (float)(v + oo + chh), 2, olc);
            } else {
                gsKit_prim_sprite_texture(g, ft, px, py, (float)u, (float)v, px + qx, py + qy, (float)(u + cw), (float)(v + chh), 2, c);
            }
        }
    }
}

static void text(float x, float y, float s, u64 c, const char *t)
{ textRaw(x, y, s, c, t); }

/* ---------- MEDIDOR DE DESEMPENHO (DEBUG_FPS): mostra FPS e quanto tempo o musicUpdate() e o resto do quadro gastam ----------
   Serve para descobrir se a lentidao vem da musica/USB ou do desenho. Ponha DEBUG_FPS 0 para esconder. */
#ifndef DEBUG_FPS
#define DEBUG_FPS 0   /* 1 = mostra FPS e tempo da musica no canto da tela (desligado: nao aparece mais no rodape) */
#endif
#if DEBUG_FPS
#define DBG_CPU_HZ 294912000.0f                       /* clock do EE: o contador COP0 Count anda a esse ritmo */
static unsigned int dbgNow(void) { unsigned int v; __asm__ volatile ("mfc0 %0, $9" : "=r"(v)); return v; }
static unsigned int dbgLast, dbgMusAcc, dbgMusMax, dbgFrames;
static char dbgTxt[64] = "FPS --";
static void dbgMusic(unsigned int dt)                 /* tempo gasto no musicUpdate() neste quadro */
{
    dbgMusAcc += dt; if (dt > dbgMusMax) dbgMusMax = dt;
}
static void dbgFrameEnd(void)                         /* 1x por quadro: a cada 60 quadros atualiza o texto */
{
    if (++dbgFrames >= 60) {
        unsigned int now = dbgNow(), el = now - dbgLast;
        float sec = el / DBG_CPU_HZ;
        int fps = sec > 0.0f ? (int)(60.0f / sec + 0.5f) : 0;
        int mavg = (int)(dbgMusAcc / DBG_CPU_HZ * 1000.0f / 60.0f * 10.0f);
        int mmax = (int)(dbgMusMax / DBG_CPU_HZ * 1000.0f * 10.0f);
        sprintf(dbgTxt, "FPS %d  MUSICA %d.%d MS  PICO %d.%d MS", fps, mavg / 10, mavg % 10, mmax / 10, mmax % 10);
        dbgLast = now; dbgFrames = 0; dbgMusAcc = 0; dbgMusMax = 0;
    }
}
static void dbgDraw(void)
{
    text(8, 432, 0.3f, GS_SETREG_RGBAQ(255, 235, 60, 0x80, 0x00), dbgTxt);
}
#endif

/* numeros das bolas: tracos suaves (distancia ate segmentos) em vez de pixels 3x5. Coordenadas do glifo: x -0.5..0.5, y -0.8..0.8 (y para baixo) */
typedef struct { signed char n; float p[14][2]; } DPoly;
static const DPoly DGL[10][2] = {
 /*0*/ {{9,{{-0.16f,-0.66f},{0.16f,-0.66f},{0.36f,-0.46f},{0.36f,0.46f},{0.16f,0.66f},{-0.16f,0.66f},{-0.36f,0.46f},{-0.36f,-0.46f},{-0.16f,-0.66f}}},{0}},
 /*1*/ {{3,{{-0.24f,-0.40f},{0.06f,-0.66f},{0.06f,0.66f}}},{2,{{-0.26f,0.66f},{0.34f,0.66f}}}},
 /*2*/ {{7,{{-0.36f,-0.40f},{-0.16f,-0.66f},{0.16f,-0.66f},{0.36f,-0.42f},{0.36f,-0.20f},{-0.36f,0.66f},{0.38f,0.66f}}},{0}},
 /*3*/ {{7,{{-0.36f,-0.52f},{-0.18f,-0.66f},{0.16f,-0.66f},{0.36f,-0.46f},{0.36f,-0.16f},{0.16f,0.0f},{-0.08f,0.0f}}},{6,{{0.16f,0.0f},{0.36f,0.16f},{0.36f,0.46f},{0.16f,0.66f},{-0.18f,0.66f},{-0.36f,0.52f}}}},
 /*4*/ {{4,{{0.16f,0.66f},{0.16f,-0.66f},{-0.38f,0.22f},{0.40f,0.22f}}},{0}},
 /*5*/ {{9,{{0.34f,-0.66f},{-0.28f,-0.66f},{-0.34f,-0.08f},{0.10f,-0.18f},{0.30f,-0.04f},{0.36f,0.20f},{0.36f,0.46f},{0.16f,0.66f},{-0.18f,0.66f}}},{2,{{-0.18f,0.66f},{-0.36f,0.52f}}}},
 /*6*/ {{12,{{0.28f,-0.56f},{0.10f,-0.66f},{-0.12f,-0.66f},{-0.36f,-0.42f},{-0.36f,0.46f},{-0.16f,0.66f},{0.16f,0.66f},{0.36f,0.46f},{0.36f,0.14f},{0.16f,-0.06f},{-0.16f,-0.06f},{-0.36f,0.14f}}},{0}},
 /*7*/ {{3,{{-0.36f,-0.66f},{0.38f,-0.66f},{-0.08f,0.66f}}},{0}},
 /*8*/ {{9,{{-0.16f,-0.66f},{0.16f,-0.66f},{0.32f,-0.50f},{0.32f,-0.20f},{0.16f,-0.04f},{-0.16f,-0.04f},{-0.32f,-0.20f},{-0.32f,-0.50f},{-0.16f,-0.66f}}},{9,{{-0.16f,-0.04f},{0.16f,-0.04f},{0.36f,0.14f},{0.36f,0.46f},{0.16f,0.66f},{-0.16f,0.66f},{-0.36f,0.46f},{-0.36f,0.14f},{-0.16f,-0.04f}}}},
 /*9*/ {{12,{{-0.28f,0.56f},{-0.10f,0.66f},{0.12f,0.66f},{0.36f,0.42f},{0.36f,-0.46f},{0.16f,-0.66f},{-0.16f,-0.66f},{-0.36f,-0.46f},{-0.36f,-0.14f},{-0.16f,0.06f},{0.16f,0.06f},{0.36f,-0.14f}}},{0}}
};

static float dgSeg(float px, float py, float ax, float ay, float bx, float by)
{
    float vx = bx - ax, vy = by - ay, wx = px - ax, wy = py - ay, t = vx * vx + vy * vy, d;
    t = t > 0.0f ? (wx * vx + wy * vy) / t : 0.0f;
    if (t < 0.0f) t = 0.0f; else if (t > 1.0f) t = 1.0f;
    wx -= vx * t; wy -= vy * t; d = wx * wx + wy * wy;
    return d;
}

/* cobertura (0..1) do digito d no ponto (u,v) do glifo; th = meia espessura do traco */
static float dgCover(int d, float u, float v, float th)
{
    float best = 1e9f, e;
    int s, k;
    for (s = 0; s < 2; s++) {
        const DPoly *q = &DGL[d][s];
        for (k = 0; k + 1 < q->n; k++) {
            float dd = dgSeg(u, v, q->p[k][0], q->p[k][1], q->p[k + 1][0], q->p[k + 1][1]);
            if (dd < best) best = dd;
        }
    }
    best = sqrtf(best);
    e = (th - best) / 0.05f + 0.5f;                  /* borda suave de ~0.05 */
    return e < 0.0f ? 0.0f : (e > 1.0f ? 1.0f : e);
}

static float digitInk(int n, float gu, float gv)
{
    if (n < 10) return dgCover(n, gu, gv, 0.19f);
    {
        const float sc = 0.76f, gap = 0.41f;           /* dois digitos: cada um a 72%, lado a lado */
        float u1 = (gu + gap) / sc, u2 = (gu - gap) / sc, v = gv / sc, a, b;
        a = (u1 > -0.65f && u1 < 0.65f) ? dgCover(n / 10, u1, v, 0.21f) : 0.0f;
        b = (u2 > -0.65f && u2 < 0.65f) ? dgCover(n % 10, u2, v, 0.21f) : 0.0f;
        return a > b ? a : b;
    }
}

/* digito em tracos: cada segmento vira um retangulo grosso com pontas quadradas (sem buraco nas quinas). u0,v0 = centro; k = tamanho de 1 unidade do glifo */
static void drawDigit(int d, float u0, float v0, float k, float th)
{
    int sdx, j;
    float h = th * k;
    if (h < 0.55f) h = 0.55f;                         /* traco minimo de ~1 pixel: nao some em bola pequena */
    for (sdx = 0; sdx < 2; sdx++) {
        const DPoly *q = &DGL[d][sdx];
        for (j = 0; j + 1 < q->n; j++) {
            float ax = u0 + q->p[j][0] * k,     ay = v0 + q->p[j][1] * k;
            float bx = u0 + q->p[j + 1][0] * k, by = v0 + q->p[j + 1][1] * k;
            float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy), nx, ny;
            if (l < 0.001f) continue;
            dx /= l; dy /= l; nx = -dy * h; ny = dx * h;
            ax -= dx * h; ay -= dy * h; bx += dx * h; by += dy * h;      /* pontas quadradas */
            quad(ax + nx, ay + ny, bx + nx, by + ny, bx - nx, by - ny, ax - nx, ay - ny, COL(15,15,15));
        }
    }
}

static void drawNumber(int n, float cx, float cy, float r)
{
    float u = r * (skinStripe[n] ? (r < 8.0f ? 0.60f : 0.50f) : (r < 8.0f ? 0.88f : 0.66f));   /* numero maior; nas listradas a marca cabe na faixa colorida, para a listra continuar visivel */
    disc(cx, cy, u, COL(250,250,245));
    if (n < 10) drawDigit(n, cx, cy, u, 0.15f);
    else {
        drawDigit(n / 10, cx - 0.40f * u, cy, u * 0.72f, 0.17f);
        drawDigit(n % 10, cx + 0.40f * u, cy, u * 0.72f, 0.17f);
    }
}

/* BOLAS EM 3D: luz suave (degrade mais largo), luz refletida do feltro embaixo, brilho de verniz em camadas e sombra de contato.
   BALL_3D 0 volta ao visual anterior (mais leve) */
#ifndef BALL_3D
#define BALL_3D 1
#endif
static u8 gFelt[3] = { 30, 120, 60 };               /* cor do feltro da mesa em uso (desenhada em drawTable): tinge a luz refletida nas bolas */

static void drawShadow(int i)
{
    float z = b[i].z > 0.0f ? b[i].z : 0.0f;      /* no pulo a sombra fica no chao, menor e mais fraca */
    if (!b[i].in) return;
#if GFX_SOFT
    if (perfLvl >= 2) {                                /* sombra simples: 1 disco so */
        discN(b[i].x + 3.0f + z * 0.5f, b[i].y + 3.6f + z * 0.7f, BALL_R * (1.20f - z * 0.012f), GS_SETREG_RGBAQ(0, 14, 6, z > 0.0f ? 0x20 : 0x3c, 0x00), 10);
        return;
    }
    if (perfLvl == 1) {                                /* 2 camadas, menos lados */
        discSoft(b[i].x + 3.6f + z * 0.5f, b[i].y + 4.4f + z * 0.7f, BALL_R * (1.42f - z * 0.012f), 0, 14, 6, z > 0.0f ? 0x20 : 0x3a, 0x00, 12);
        if (z <= 0.0f) discSoft(b[i].x + 1.2f, b[i].y + 1.9f, BALL_R * 0.72f, 0, 8, 3, 0x66, 0x00, 8);
        return;
    }
    discSoft(b[i].x + 4.4f + z * 0.5f, b[i].y + 5.2f + z * 0.7f, BALL_R * (1.55f - z * 0.012f), 0, 14, 6, z > 0.0f ? 0x12 : 0x22, 0x00, 20);   /* penumbra larga */
    discSoft(b[i].x + 3.0f + z * 0.5f, b[i].y + 3.6f + z * 0.7f, BALL_R * (1.28f - z * 0.012f), 0, 14, 6, z > 0.0f ? 0x24 : 0x44, 0x00, 20);
    if (z <= 0.0f) discSoft(b[i].x + 1.2f, b[i].y + 1.9f, BALL_R * 0.72f, 0, 8, 3, 0x66, 0x00, 14);   /* sombra de contato: nucleo escuro */
    return;
#endif
    discN(b[i].x + 4.8f + z * 0.5f, b[i].y + 5.6f + z * 0.7f, BALL_R * (1.34f - z * 0.012f), GS_SETREG_RGBAQ(0, 18, 8, z > 0.0f ? 0x06 : 0x0c, 0x00), 12);   /* penumbra */
    discN(b[i].x + 3.6f + z * 0.5f, b[i].y + 4.2f + z * 0.7f, BALL_R * (1.10f - z * 0.012f),
          GS_SETREG_RGBAQ(0, 18, 8, z > 0.0f ? 0x0c : 0x14, 0x00), 12);
    discN(b[i].x + 2.4f + z * 0.5f, b[i].y + 3.0f + z * 0.7f, BALL_R * (0.96f - z * 0.010f),
          GS_SETREG_RGBAQ(0, 14, 6, z > 0.0f ? 0x16 : 0x24, 0x00), 12);
#if BALL_3D
    if (z <= 0.0f)                                    /* sombra de contato: nucleo escuro e apertado logo embaixo da bola */
        discN(b[i].x + 1.3f, b[i].y + 2.0f, BALL_R * 0.62f, GS_SETREG_RGBAQ(0, 8, 3, 0x30, 0x00), 10);
#endif
}

static u64 shadeA(const u8 *c, float f, int add, int a)
{
    int r = (int)(c[0]*f) + add, gg = (int)(c[1]*f) + add, bb = (int)(c[2]*f) + add;
    if (r > 255) r = 255;
    if (gg > 255) gg = 255;
    if (bb > 255) bb = 255;
    if (r < 0) r = 0;
    if (gg < 0) gg = 0;
    if (bb < 0) bb = 0;
    return GS_SETREG_RGBAQ(r, gg, bb, a, 0x00);
}

static u64 shade(const u8 *c, float f, int add) { return shadeA(c, f, add, 0x80); }

static void drawBallVec(int i, float x, float y, float r)
{
    static const u8 WHITE[3] = {250,250,250};
    int id = skinCol[i];
    const u8 *c = i == 0 ? WB_COL[wbSel[optWho()]] : (skinStripe[i] ? WHITE : BC[id]);
    float r2 = r * 0.93f;

    discN(x, y, r, shade(c, 0.55f, 0), 12);          /* borda escura */
    discN(x, y, r2, shade(c, 1.0f, 0), 12);          /* cor base */

    if (skinStripe[i]) {                              /* listra colorida */
        static const float DY[5] = {-0.50f, -0.25f, 0.0f, 0.25f, 0.50f};
        int k;
        for (k = 0; k < 4; k++) {
            float y1 = DY[k] * r2,   y2 = DY[k+1] * r2;
            float w1 = sqrtf(r2*r2 - y1*y1), w2 = sqrtf(r2*r2 - y2*y2);
            quad(x - w1, y + y1, x + w1, y + y1, x + w2, y + y2, x - w2, y + y2,
                 shade(BC[id], 1.0f, 0));
        }
    } else if (i > 0) {
        discN(x - r*0.12f, y - r*0.12f, r*0.62f, shade(c, 1.2f, 25), 8); /* luz */
    }

    if (skinNum[i]) drawNumber(i, x, y, r);

    if (!(skinNum[i] && r < 8.0f)) discN(x - r*0.38f, y - r*0.40f, r*0.2f, COL(255,255,255), 6);       /* brilho (nas bolinhas numeradas fica de fora para nao cobrir o numero) */
}
/* ---------- bolas 3D com textura (giram ao rolar) ---------- */
#ifndef USE_TEXTURE_BALLS
#define USE_TEXTURE_BALLS 1   /* mude para 0 para voltar as bolas vetoriais */
#endif

#define SKW 128               /* largura da "pele" de cada bola */
#define SKH 64                /* altura da "pele" de cada bola */
#define ATLAS_W 512           /* 4 colunas x 4 linhas de peles */
#define ATLAS_H 256
#define SS 2                  /* supersampling da textura */
#if GFX_HQ
#define NLON 20               /* malha da esfera: 20x10 = bola mais redonda e numeros sem distorcer (GFX_HQ 0 volta para 12x6) */
#define NLAT 10
#else
#define NLON 12
#define NLAT 6
#endif

static u32 atlas[ATLAS_W * ATLAS_H] __attribute__((aligned(64)));
static GSTEXTURE ballTex;
static int useTex = 0;
#if GFX_MIP
/* atlas fino (metade do tamanho, filtrado 4x4): bolas pequenas na tela (raio < 11 px) usam este, entao o giro nao treme/serrilha */
#define SKW2 (SKW / 2)
#define SKH2 (SKH / 2)
#define ATLAS2_W (ATLAS_W / 2)
#define ATLAS2_H (ATLAS_H / 2)
static u32 atlas2[ATLAS2_W * ATLAS2_H] __attribute__((aligned(64)));
static GSTEXTURE ballTex2;
static int useTex2 = 0;
static void skinMip(int id)
{
    int ox = (id % 4) * SKW, oy = (id / 4) * SKH, px, py;
    for (py = 0; py < SKH2; py++)
        for (px = 0; px < SKW2; px++) {
            u32 p0 = atlas[(oy + py*2) * ATLAS_W + ox + px*2],     p1 = atlas[(oy + py*2) * ATLAS_W + ox + px*2 + 1];
            u32 p2 = atlas[(oy + py*2 + 1) * ATLAS_W + ox + px*2], p3 = atlas[(oy + py*2 + 1) * ATLAS_W + ox + px*2 + 1];
            u32 r = ((p0 & 255) + (p1 & 255) + (p2 & 255) + (p3 & 255)) >> 2;
            u32 gg = (((p0 >> 8) & 255) + ((p1 >> 8) & 255) + ((p2 >> 8) & 255) + ((p3 >> 8) & 255)) >> 2;
            u32 bb = (((p0 >> 16) & 255) + ((p1 >> 16) & 255) + ((p2 >> 16) & 255) + ((p3 >> 16) & 255)) >> 2;
            atlas2[((id / 4) * SKH2 + py) * ATLAS2_W + (id % 4) * SKW2 + px] = r | (gg << 8) | (bb << 16) | (128u << 24);
        }
}
static void __attribute__((unused)) mipAll(void) { int i; if (!useTex2) return; for (i = 0; i < 16; i++) skinMip(i); gsKit_texture_upload(g, &ballTex2); }
static void initBallTex2(void)   /* chamada depois das fontes: se faltar VRAM, so segue sem o atlas fino */
{
    int i;
    if (!useTex) return;
    for (i = 0; i < 16; i++) skinMip(i);
    memset(&ballTex2, 0, sizeof(ballTex2));
    ballTex2.Width = ATLAS2_W; ballTex2.Height = ATLAS2_H;
    ballTex2.PSM = GS_PSM_CT32;
    ballTex2.Mem = (void *)atlas2;
    ballTex2.Filter = GS_FILTER_LINEAR;
    ballTex2.Vram = gsKit_vram_alloc(g, gsKit_texture_size(ATLAS2_W, ATLAS2_H, GS_PSM_CT32), GSKIT_ALLOC_USERBUFFER);
    if (ballTex2.Vram == GSKIT_ALLOC_ERROR) return;
    gsKit_texture_upload(g, &ballTex2);
    useTex2 = 1;
}
#endif
static float ballM[16][9];
static float cLon[SKW * SS], sLon[SKW * SS], cLat[SKH * SS], sLat[SKH * SS];
static float mP[NLAT + 1][NLON + 1][3];
static float mUV[NLAT + 1][NLON + 1][2];
#define NLON_L 12                       /* malha leve (perfLvl >= 1): bola de 17 px nao precisa de 400 triangulos */
#define NLAT_L 6
static float mPl[NLAT_L + 1][NLON_L + 1][3];
static float mUVl[NLAT_L + 1][NLON_L + 1][2];

/* caveirinha 7x6 para o estilo CAVEIRA: 1 osso, 2 buraco */
static int skullInk(float u, float v)
{
    static const char *SK[6] = { "0111110", "1111111", "1221221", "1111111", "0112110", "0101010" };
    int ix = (int)floorf((u + 1.0f) * 3.5f), iy = (int)floorf((v + 1.0f) * 3.0f);
    if (ix < 0 || ix > 6 || iy < 0 || iy > 5) return 0;
    return SK[iy][ix] - '0';
}

/* pele da bola (equirretangular): cor, listra e 4 numeros ao redor */
static void renderSkin(int id, int ox, int oy)
{
    int px, py, sx, sy, k;
    for (py = 0; py < SKH; py++)
    for (px = 0; px < SKW; px++) {
        float ar = 0, ag = 0, ab = 0, n = (float)(SS * SS);
        for (sy = 0; sy < SS; sy++)
        for (sx = 0; sx < SS; sx++) {
            int ii = px * SS + sx, jj = py * SS + sy;
            float x = cLat[jj] * cLon[ii], y = sLat[jj], z = cLat[jj] * sLon[ii];
            float cr = 245, cg = 245, cb = 238;
            if (id > 0) {
                int col = skinCol[id];
                cr = BC[col][0]; cg = BC[col][1]; cb = BC[col][2];
                { float lm = cr * 0.30f + cg * 0.59f + cb * 0.11f;                 /* cores mais vivas */
                  cr = lm + (cr - lm) * 1.25f; cg = lm + (cg - lm) * 1.25f; cb = lm + (cb - lm) * 1.25f;
                  cr = fminf(fmaxf(cr, 0.0f), 255.0f); cg = fminf(fmaxf(cg, 0.0f), 255.0f); cb = fminf(fmaxf(cb, 0.0f), 255.0f); }
                if (skinStripe[id] && fabsf(y) > 0.50f) { cr = 252; cg = 252; cb = 246; }
                else if (skinStripe[id] && fabsf(y) > 0.46f) { cr *= 0.72f; cg *= 0.72f; cb *= 0.72f; }   /* friso escuro: separa a listra do branco */
                if (skinStyleEff == 2) {                             /* PLANETAS: faixas e anel */
                    float bd = 0.80f + 0.20f * sinf(y * 14.0f + id * 1.3f) + 0.08f * sinf(y * 33.0f + x * 6.0f);
                    if (fabsf(y) < 0.05f) bd = 1.35f;
                    cr *= bd; cg *= bd; cb *= bd;
                    cr = fminf(cr, 255.0f); cg = fminf(cg, 255.0f); cb = fminf(cb, 255.0f);
                } else if (skinStyleEff == 3 && (!skinStripe[id] || fabsf(y) <= 0.55f)) {   /* FRUTAS: sementes claras */
                    float ln = atan2f(z, x) * 0.95493f, lt = asinf(y) * 1.90986f, sx2, sy2;
                    sy2 = lt - floorf(lt) - 0.5f; sx2 = ln + floorf(lt) * 0.5f; sx2 = sx2 - floorf(sx2) - 0.5f;
                    if (sx2 * sx2 + sy2 * sy2 < 0.08f) { cr = 255; cg = 238; cb = 150; }
                }
                {
                    float d[4]  = { z, x, -z, -x };
                    float gu[4] = { x, -z, -x, z };
                    float gv = -y;
                    for (k = 0; k < 4; k++)
                        if (d[k] > 0 && gu[k]*gu[k] + gv*gv < (skinNum[id] ? (skinStripe[id] ? 0.25f : 0.3844f) : 0.016f)) {
                            cr = cg = cb = 248;
                            if (skinNum[id]) { float ik = digitInk(id, gu[k] / (skinStripe[id] ? 0.54f : 0.60f), gv / (skinStripe[id] ? 0.54f : 0.60f)); cr = cg = cb = 248.0f - 232.0f * ik; }   /* numero com traco suave */
                            break;
                        }
                }
                if (skinStyleEff == 1 && skinNum[id]) {              /* CAVEIRA: caveirinhas entre os numeros */
                    float d2[4] = { z, x, -z, -x }, gu2[4] = { x, -z, -x, z }, gv2 = -y;
                    int k2;
                    for (k2 = 0; k2 < 4; k2++) {
                        float dd = (d2[k2] + d2[(k2 + 1) & 3]) * 0.70711f, uu = (gu2[k2] + gu2[(k2 + 1) & 3]) * 0.70711f;
                        if (dd > 0.0f && uu * uu + gv2 * gv2 < 0.045f) {
                            int sk = skullInk(uu / 0.21f, gv2 / 0.21f);
                            if (sk == 1) cr = cg = cb = 245; else if (sk == 2) cr = cg = cb = 12;
                            break;
                        }
                    }
                }
                if (skinStyleEff == 5) {                             /* CHAMAS: base quente em degrade (vermelho > laranja > amarelo) */
                    float h = (-y + 1.0f) * 0.5f, w2 = (h - 0.45f) * 1.9f;
                    if (w2 < 0.0f) w2 = 0.0f;
                    if (w2 > 1.0f) w2 = 1.0f;
                    w2 *= 0.80f + 0.20f * sinf(atan2f(z, x) * 5.0f + id);
                    cr = cr + (255.0f - cr) * w2; cg = cg + ((h > 0.8f ? 210.0f : 90.0f) - cg) * w2; cb = cb * (1.0f - w2) + 10.0f * w2;
                } else if (skinStyleEff == 6) {                      /* OURO: tudo vira tons de ouro, numeros continuam escuros */
                    float lum = (cr * 0.3f + cg * 0.59f + cb * 0.11f) / 255.0f;
                    if (lum > 0.93f) { cr = 255; cg = 236; cb = 160; }
                    else { cr = 120.0f + 135.0f * lum; cg = 85.0f + 125.0f * lum; cb = 10.0f + 50.0f * lum; }
                } else if (skinStyleEff == 7) {                      /* GELO: tom azul-gelo com veios claros */
                    float vn = 0.5f + 0.5f * sinf(x * 9.0f + y * 7.0f + z * 5.0f);
                    cr = cr * 0.45f + 90.0f + 40.0f * vn; cg = cg * 0.45f + 130.0f + 30.0f * vn; cb = cb * 0.40f + 170.0f + 20.0f * vn;
                    cr = fminf(cr, 255.0f); cg = fminf(cg, 255.0f); cb = fminf(cb, 255.0f);
                }
                if (skinStyleEff == 4) {                             /* BRILHO NO ESCURO: tons neon e branco esverdeado */
                    if (cr > 235 && cg > 235 && cb > 225) { cr = 175; cg = 255; cb = 195; }
                    else if (cr + cg + cb > 150) {
                        cr = cr * 1.2f + 20; cg = cg * 1.2f + 45; cb = cb * 1.2f + 20;
                        cr = fminf(cr, 255.0f); cg = fminf(cg, 255.0f); cb = fminf(cb, 255.0f);
                    }
                }
            }
            ar += cr; ag += cg; ab += cb;
        }
        atlas[(oy + py) * ATLAS_W + ox + px] =
            (u32)(ar / n) | ((u32)(ag / n) << 8) | ((u32)(ab / n) << 16) | (128u << 24);
    }
}

static void initBallTex(void)
{
    int i, a, c;
    skinDefaults();
    for (i = 0; i < SKW * SS; i++) {
        float l = (i + 0.5f) / (SKW * SS) * 6.2831853f;
        cLon[i] = cosf(l); sLon[i] = sinf(l);
    }
    for (i = 0; i < SKH * SS; i++) {
        float p = ((i + 0.5f) / (SKH * SS) - 0.5f) * 3.1415927f;
        cLat[i] = cosf(p); sLat[i] = sinf(p);
    }
    for (i = 0; i < 16; i++) renderSkin(i, (i % 4) * SKW, (i / 4) * SKH);

    for (a = 0; a <= NLAT; a++)
        for (c = 0; c <= NLON; c++) {
            float p = -1.5707963f + 3.1415927f * a / NLAT;
            float l = 6.2831853f * c / NLON;
            float u = (float)SKW * c / NLON, v = (float)SKH * a / NLAT;
            mP[a][c][0] = cosf(p) * cosf(l);
            mP[a][c][1] = sinf(p);
            mP[a][c][2] = cosf(p) * sinf(l);
            if (u < 0.5f) u = 0.5f;
            if (u > SKW - 0.5f) u = SKW - 0.5f;
            if (v < 0.5f) v = 0.5f;
            if (v > SKH - 0.5f) v = SKH - 0.5f;
            mUV[a][c][0] = u; mUV[a][c][1] = v;
        }
    for (a = 0; a <= NLAT_L; a++)
        for (c = 0; c <= NLON_L; c++) {
            float p = -1.5707963f + 3.1415927f * a / NLAT_L;
            float l = 6.2831853f * c / NLON_L;
            float u = (float)SKW * c / NLON_L, v = (float)SKH * a / NLAT_L;
            mPl[a][c][0] = cosf(p) * cosf(l);
            mPl[a][c][1] = sinf(p);
            mPl[a][c][2] = cosf(p) * sinf(l);
            if (u < 0.5f) u = 0.5f;
            if (u > SKW - 0.5f) u = SKW - 0.5f;
            if (v < 0.5f) v = 0.5f;
            if (v > SKH - 0.5f) v = SKH - 0.5f;
            mUVl[a][c][0] = u; mUVl[a][c][1] = v;
        }

    memset(&ballTex, 0, sizeof(ballTex));
    ballTex.Width = ATLAS_W; ballTex.Height = ATLAS_H;
    ballTex.PSM = GS_PSM_CT32;
    ballTex.Mem = (void *)atlas;
    ballTex.Filter = GS_FILTER_LINEAR;
    ballTex.Vram = gsKit_vram_alloc(g, gsKit_texture_size(ATLAS_W, ATLAS_H, GS_PSM_CT32),
                                    GSKIT_ALLOC_USERBUFFER);
    if (ballTex.Vram == GSKIT_ALLOC_ERROR) return;
    gsKit_texture_upload(g, &ballTex);
    useTex = 1;
}

/* muda o visual das bolas (modo brasileiro: bolas lisas sem numero, na cor de cada jogador) */
static void setSkins(int br)
{
    int i, k, key = br ? 1 + colSel[0] * NBRC + colSel[1] : (ballTheme ? 5000 + ballTheme : 0) + ballStyle * 100000;
    if (key == skinKey) return;
    skinKey = key; skinStyleEff = br ? 0 : ballStyle;
    skinDefaults();
    for (i = 1; i <= 8; i++) memcpy(BC[i], br ? THEME[0][i - 1] : THEME[ballTheme][i - 1], 3);
    if (br)
        for (k = 0; k < 4; k++) {
            skinCol[1 + k] = BRC[colSel[0]]; skinStripe[1 + k] = 0; skinNum[1 + k] = 0;
            skinCol[9 + k] = BRC[colSel[1]]; skinStripe[9 + k] = 0; skinNum[9 + k] = 0;
        }
    if (useTex) {
        for (i = 1; i < 16; i++) renderSkin(i, (i % 4) * SKW, (i / 4) * SKH);
        gsKit_texture_upload(g, &ballTex);
#if GFX_MIP
        if (useTex2) { for (i = 1; i < 16; i++) skinMip(i); gsKit_texture_upload(g, &ballTex2); }
#endif
    }
}

/* orientacao inicial da bola (giro aleatorio ao redor do eixo Z) */
static void resetOrient(int i)
{
    float a = (i == 0) ? 0.0f : (rnd() % 628) / 100.0f;
    float c = cosf(a), s = sinf(a);
    float *M = ballM[i];
    M[0] = c;  M[1] = -s; M[2] = 0;
    M[3] = s;  M[4] = c;  M[5] = 0;
    M[6] = 0;  M[7] = 0;  M[8] = 1;
}

/* rolamento sem deslizar: eixo perpendicular a velocidade */
static void spinBall(int i, float dt)
{
    float wx = b[i].vy / BALL_R, wy = b[i].vx / BALL_R;
    float w = sqrtf(wx*wx + wy*wy), th, ax, ay, c, s, t;
    float Rm[9], N[9], *M = ballM[i];
    int r, k, j;
    if (w < 0.0001f) return;
    th = w * dt; ax = wx / w; ay = wy / w;
    c = cosf(th); s = sinf(th); t = 1.0f - c;
    Rm[0] = t*ax*ax + c; Rm[1] = t*ax*ay;     Rm[2] = s*ay;
    Rm[3] = t*ax*ay;     Rm[4] = t*ay*ay + c; Rm[5] = -s*ax;
    Rm[6] = -s*ay;       Rm[7] = s*ax;        Rm[8] = c;
    for (r = 0; r < 3; r++)
        for (k = 0; k < 3; k++) {
            float sum = 0;
            for (j = 0; j < 3; j++) sum += Rm[r*3 + j] * M[j*3 + k];
            N[r*3 + k] = sum;
        }
    for (r = 0; r < 3; r++) {            /* mantem a matriz ortonormal */
        float l = sqrtf(N[r*3]*N[r*3] + N[r*3+1]*N[r*3+1] + N[r*3+2]*N[r*3+2]);
        if (l < 0.0001f) l = 1;
        M[r*3] = N[r*3] / l; M[r*3+1] = N[r*3+1] / l; M[r*3+2] = N[r*3+2] / l;
    }
}

static void drawBallMesh(int id, float x, float y, float r)
{
    const float *M = ballM[id];
    float sxp[NLAT + 1][NLON + 1], syp[NLAT + 1][NLON + 1];
    u64 colr[NLAT + 1][NLON + 1];
    float uo = (float)((id % 4) * SKW), vo = (float)((id / 4) * SKH);
    int a, c;
    const u8 *tn = (id == 0) ? WB_COL[wbSel[optWho()]] : NULL;      /* bola branca colorida: tinge pelo vertice */
    GSTEXTURE *tx = &ballTex;
    int small = 0;
    int lo = perfLvl >= 1, nlat = lo ? NLAT_L : NLAT, nlon = lo ? NLON_L : NLON;      /* malha leve quando o jogo esta pesado */
    const float *mpP = lo ? &mPl[0][0][0] : &mP[0][0][0], *mpUV = lo ? &mUVl[0][0][0] : &mUV[0][0][0];
#if GFX_MIP
    if (useTex2 && r < 11.0f) { tx = &ballTex2; small = 1; uo *= 0.5f; vo *= 0.5f; }
#endif

    #if GFX_SOFT
    if (perfLvl < 2) discSoft(x, y, r * 1.22f, 0, 20, 10, 0x60, 0x00, lo ? 14 : 24);                  /* halo suave em volta da bola */
    else discN(x, y, r * 1.12f, GS_SETREG_RGBAQ(0, 20, 10, 0x40, 0x00), 12);
    #elif GFX_HQ
    discN(x, y, r * 1.03f, GS_SETREG_RGBAQ(10, 40, 25, 0x50, 0x00), 24);  /* borda suave */
#if BALL_3D && !GFX_SOFT
    discN(x, y, r * 1.07f, GS_SETREG_RGBAQ(0, 20, 10, 0x24, 0x00), 24);   /* halo de contorno: separa a bola do feltro */
#endif
#else
    discN(x, y, r * 1.03f, GS_SETREG_RGBAQ(10, 40, 25, 0x50, 0x00), 16);  /* borda suave */
#endif
    if (skinStyleEff == 4 && id > 0) discN(x, y, r * 1.45f, GS_SETREG_RGBAQ(110, 255, 150, 0x16, 0x00), 14);   /* LOJA: brilho no escuro */

    for (a = 0; a <= nlat; a++)
        for (c = 0; c <= nlon; c++) {
            const float *p = mpP + (a * (nlon + 1) + c) * 3;
            float vx = M[0]*p[0] + M[1]*p[1] + M[2]*p[2];
            float vy = M[3]*p[0] + M[4]*p[1] + M[5]*p[2];
            float vz = M[6]*p[0] + M[7]*p[1] + M[8]*p[2];
            float dif = vx * -0.42f + vy * 0.52f + vz * 0.74f;
            int cv;
#if BALL_3D
            {   /* luz envolvente (half-lambert): o degrade passa suave da luz para a sombra, sem corte duro; borda um pouco mais escura */
                float wr = 0.5f + 0.5f * dif, wr2 = wr * wr, vzp = vz > 0.0f ? vz : 0.0f;
                cv = (int)((0.52f + 0.80f * wr2 * (0.45f + 0.55f * wr)) * 128.0f * (0.88f + 0.12f * vzp));
            }
#else
            if (dif < 0) dif = 0;
            cv = (int)((0.38f + 0.68f * dif) * 150.0f * (0.78f + 0.22f * (vz > 0.0f ? vz : 0.0f)));   /* borda da bola mais escura = volume (sem desenhar nada a mais) */
#endif
            if (cv > 255) cv = 255;
            sxp[a][c] = x + OX + vx * r;
            syp[a][c] = y + OY - vy * r;
            colr[a][c] = tn ? GS_SETREG_RGBAQ(cv * tn[0] / 255, cv * tn[1] / 255, cv * tn[2] / 255, 0x80, 0x00)
                            : GS_SETREG_RGBAQ(cv, cv, cv, 0x80, 0x00);
        }

    for (a = 0; a < nlat; a++)
        for (c = 0; c < nlon; c++) {
            const float *q0 = mpUV + (a * (nlon + 1) + c) * 2, *q3 = mpUV + ((a + 1) * (nlon + 1) + c) * 2;
            float x0 = sxp[a][c],     y0 = syp[a][c];
            float x1 = sxp[a][c+1],   y1 = syp[a][c+1];
            float x2 = sxp[a+1][c+1], y2 = syp[a+1][c+1];
            float x3 = sxp[a+1][c],   y3 = syp[a+1][c];
            float u0 = q0[0],     v0 = q0[1];
            float u1 = q0[2],     v1 = q0[3];
            float u2 = q3[2],     v2 = q3[3];
            float u3 = q3[0],     v3 = q3[1];
            if (small) {   /* atlas fino: coordenadas na metade, presas ao centro do primeiro/ultimo texel da celula */
                u0 *= 0.5f; u1 *= 0.5f; u2 *= 0.5f; u3 *= 0.5f; v0 *= 0.5f; v1 *= 0.5f; v2 *= 0.5f; v3 *= 0.5f;
                if (u0 < 0.5f) u0 = 0.5f;
                if (u1 < 0.5f) u1 = 0.5f;
                if (u2 < 0.5f) u2 = 0.5f;
                if (u3 < 0.5f) u3 = 0.5f;
                if (u0 > SKW/2 - 0.5f) u0 = SKW/2 - 0.5f;
                if (u1 > SKW/2 - 0.5f) u1 = SKW/2 - 0.5f;
                if (u2 > SKW/2 - 0.5f) u2 = SKW/2 - 0.5f;
                if (u3 > SKW/2 - 0.5f) u3 = SKW/2 - 0.5f;
                if (v0 < 0.5f) v0 = 0.5f;
                if (v1 < 0.5f) v1 = 0.5f;
                if (v2 < 0.5f) v2 = 0.5f;
                if (v3 < 0.5f) v3 = 0.5f;
                if (v0 > SKH/2 - 0.5f) v0 = SKH/2 - 0.5f;
                if (v1 > SKH/2 - 0.5f) v1 = SKH/2 - 0.5f;
                if (v2 > SKH/2 - 0.5f) v2 = SKH/2 - 0.5f;
                if (v3 > SKH/2 - 0.5f) v3 = SKH/2 - 0.5f;
            }
            if ((x1-x0)*(y2-y0) - (y1-y0)*(x2-x0) > 0)
                gsKit_prim_triangle_goraud_texture(g, tx,
                    x0, y0, uo + u0, vo + v0,
                    x1, y1, uo + u1, vo + v1,
                    x2, y2, uo + u2, vo + v2,
                    1, colr[a][c], colr[a][c+1], colr[a+1][c+1]);
            if ((x2-x0)*(y3-y0) - (y2-y0)*(x3-x0) > 0)
                gsKit_prim_triangle_goraud_texture(g, tx,
                    x0, y0, uo + u0, vo + v0,
                    x2, y2, uo + u2, vo + v2,
                    x3, y3, uo + u3, vo + v3,
                    1, colr[a][c], colr[a+1][c+1], colr[a+1][c]);
        }

#if GFX_AA
    if (perfLvl < 2 && (aaLvl >= 1 || r >= 7.0f)) {   /* contorno liso (mais contraste com o feltro: bolas mais faceis de ver) da silhueta da bola (a malha tem borda serrilhada): anel AA1 em tom escuro do feltro */
        u64 rc = GS_SETREG_RGBAQ(gFelt[0] * 2 / 5, gFelt[1] * 2 / 5, gFelt[2] * 2 / 5, 0x80, 0x00);
        int k, rn = r > 14.0f ? 32 : (perfLvl >= 1 ? 14 : 20);
        const float *rt = circ(rn);
        for (k = 0; k < rn; k++)
            gsLine(x + OX + rt[2*k] * r, y + OY + rt[2*k+1] * r, x + OX + rt[2*k+2] * r, y + OY + rt[2*k+3] * r, rc);
    }
#endif
#if BALL_3D
    /* luz refletida do feltro na parte de baixo (a bola nunca fica preta do lado da sombra) */
    if (r >= 7.0f && perfLvl < 1) discN(x + r*0.36f, y + r*0.44f, r*0.34f, GS_SETREG_RGBAQ(gFelt[0] / 2 + 30, gFelt[1] / 2 + 60, gFelt[2] / 2 + 30, 0x1a, 0x00), 8);
    /* brilho de verniz da luz (fixo na tela): halo largo, brilho alongado na diagonal da luz e ponto de luz */
#if GFX_SOFT
    if (perfLvl < 1) {
        discSoft(x - r*0.28f, y - r*0.30f, r*0.62f, 255, 255, 255, 0x1c, 0x00, 12);
        discSoft(x - r*0.34f, y - r*0.37f, r*0.34f, 255, 255, 255, 0x40, 0x00, 10);
    } else discN(x - r*0.30f, y - r*0.33f, r*0.40f, GS_SETREG_RGBAQ(255, 255, 255, 0x2c, 0x00), 8);
#else
    discN(x - r*0.28f, y - r*0.30f, r*0.55f, GS_SETREG_RGBAQ(255, 255, 255, 0x0e, 0x00), 10);
    discN(x - r*0.34f, y - r*0.37f, r*0.32f, GS_SETREG_RGBAQ(255, 255, 255, 0x26, 0x00), 8);
#endif
    if (r >= 7.0f && perfLvl < 1) {
        discN(x - r*0.31f, y - r*0.34f, r*0.17f, GS_SETREG_RGBAQ(255, 255, 255, 0x40, 0x00), 6);
        discN(x - r*0.40f, y - r*0.44f, r*0.15f, GS_SETREG_RGBAQ(255, 255, 255, 0x50, 0x00), 6);
    }
    discN(x - r*0.42f, y - r*0.46f, r*0.09f, GS_SETREG_RGBAQ(255, 255, 255, 0x80, 0x00), 4);
    if (r >= 8.0f && perfLvl < 1) {                                                   /* reflexo da janela/luminaria: faixa clara curva, sutil */
        discN(x - r*0.30f, y - r*0.50f, r*0.20f, GS_SETREG_RGBAQ(255, 255, 255, 0x2a, 0x00), 6);
        discN(x - r*0.14f, y - r*0.58f, r*0.13f, GS_SETREG_RGBAQ(255, 255, 255, 0x22, 0x00), 6);
        discN(x + r*0.02f, y - r*0.60f, r*0.08f, GS_SETREG_RGBAQ(255, 255, 255, 0x1c, 0x00), 4);
    }
    /* UPGRADE: luz de contorno no lado oposto e reflexo da luminaria */
    if (perfLvl < 1) {
        discN(x + r*0.58f, y + r*0.46f, r*0.14f, GS_SETREG_RGBAQ(200, 225, 255, 0x30, 0x00), 6);
        discN(x + r*0.35f, y + r*0.66f, r*0.11f, GS_SETREG_RGBAQ(200, 225, 255, 0x24, 0x00), 4);
        discN(x - r*0.12f, y - r*0.55f, r*0.08f, GS_SETREG_RGBAQ(255, 255, 255, 0x50, 0x00), 4);
    }
#else
    /* brilho da luz (fixo na tela), em 3 camadas: halo suave, brilho e ponto de luz */
    discN(x - r*0.30f, y - r*0.32f, r*0.46f, GS_SETREG_RGBAQ(255, 255, 255, 0x16, 0x00), 8);
    discN(x - r*0.37f, y - r*0.39f, r*0.24f, GS_SETREG_RGBAQ(255, 255, 255, 0x40, 0x00), 6);
    discN(x - r*0.41f, y - r*0.44f, r*0.11f, GS_SETREG_RGBAQ(255, 255, 255, 0x80, 0x00), 4);
#endif
}

static void drawBallAt(int i, float x, float y, float r)
{
    int was = camOn, vec = (!useTex || r < BALL_R - 0.5f);                  /* bolas pequenas (chiquitolina) usam o desenho vetorial */
    if (was && camFP) {                                                 /* 1a pessoa: esfera apoiada no feltro (centro a altura do raio) */
        float sx, sy, dep, k = fpProj(x, y, r + fpBallZ, &sx, &sy, &dep);
        if (dep < FP_NEAR) return;
        r *= k;
        if (sx + r < -FP_SM || sx - r > 640.0f + FP_SM || sy + r < -FP_SM || sy - r > 448.0f + FP_SM) return;
        x = sx; y = sy; camOn = 0;
    } else
    if (was) { float sx, sy, sc; pj(x, y, &sx, &sy, &sc); x = sx; y = sy; r *= sc; camOn = 0; }   /* camera 3D: a bola e uma esfera, continua redonda; so a posicao e o tamanho seguem a perspectiva */
    if (vec) drawBallVec(i, x, y, r);
    else drawBallMesh(i, x, y, r);
    camOn = was;
}

/* bola caindo na cacapa (FALLN quadros), em 3 tempos:
   1) entra na boca com a velocidade que tinha e vai ate o fundo da cacapa (quanto mais rapida, mais fundo);
   2) bate no fundo e volta para o centro do buraco;
   3) passa da borda e afunda: cai acelerando (gravidade), encolhe, desce na tela e escurece ate sumir. */
static float fallSmooth(float s) { if (s <= 0.0f) return 0.0f; if (s >= 1.0f) return 1.0f; return s * s * (3.0f - 2.0f * s); }
static void drawFall(int i)
{
    float t = (float)fallT[i] / FALLN, u = 1.0f - t;                 /* u: 0 -> 1 */
    float gx = fallP[i] >= 6 ? TCX : PX[fallP[i]], gy = fallP[i] >= 6 ? TCY : PY[fallP[i]];   /* 6 = cova do coveiro */
    float vx = fallVX[i], vy = fallVY[i], sp = sqrtf(vx * vx + vy * vy), nx, ny, hit, tx, ty, x, y, d, r, k;
    int was = camOn, al;
    if (sp > 1.0f) { nx = vx / sp; ny = vy / sp; }
    else { nx = gx - fallX[i]; ny = gy - fallY[i]; k = sqrtf(nx * nx + ny * ny); if (k > 0.001f) { nx /= k; ny /= k; } else { nx = 0.0f; ny = 0.0f; } }
    hit = sp / (MAXV * 0.5f); if (hit > 1.0f) hit = 1.0f;
    tx = gx + nx * hit * BALL_R * 0.60f; ty = gy + ny * hit * BALL_R * 0.60f;      /* ponto onde bate no fundo da cacapa */
    if (u < 0.40f) {                                                  /* 1) vai ate o fundo (comeca rapido, desacelera) */
        k = u / 0.40f; k = 1.0f - (1.0f - k) * (1.0f - k);
        x = fallX[i] + (tx - fallX[i]) * k; y = fallY[i] + (ty - fallY[i]) * k;
    } else {                                                          /* 2) volta ao centro do buraco */
        k = fallSmooth((u - 0.40f) / 0.60f);
        x = tx + (gx - tx) * k; y = ty + (gy - ty) * k;
    }
    d = u * u;                                                        /* profundidade: 0 (na borda) -> 1 (no fundo) */
    r = BALL_R * (1.0f - 0.52f * d);
    y += BALL_R * 0.50f * d;                                          /* ao descer, a bola aparece mais para baixo na tela */
    if (was && camFP) {                                                 /* 1a pessoa: a bola afunda na cacapa */
        float sx, sy, dep, kk = fpProj(x, y, BALL_R * (1.0f - 1.35f * d), &sx, &sy, &dep);
        if (dep < FP_NEAR) return;
        r *= kk;
        if (sx + r < -FP_SM || sx - r > 640.0f + FP_SM || sy + r < -FP_SM || sy - r > 448.0f + FP_SM) return;
        x = sx; y = sy; camOn = 0;
    } else
    if (was) { float sx, sy, sc; pj(x, y, &sx, &sy, &sc); x = sx; y = sy; r *= sc; camOn = 0; }   /* camera 3D: esfera redonda na posicao projetada */
    if (useTex) drawBallMesh(i, x, y, r); else drawBallVec(i, x, y, r);
    al = (int)(0x80 * d * 1.25f); if (al > 0x80) al = 0x80;          /* escurece (sombra do buraco) ate sumir */
    if (al > 0) discN(x, y, r * 1.03f, GS_SETREG_RGBAQ(0, 0, 0, al, 0x00), 10);
    camOn = was;
}

/* ---------- REPLAY da ultima bola encacapada antes da vitoria ----------
   Cada quadro da tacada e gravado (anel dos ultimos REPN quadros). Se a tacada termina a partida, o jogo
   mostra de novo os instantes ate a ultima bola cair (camera lenta perto da cacapa). X ou START pula. */
#define REPN 1200                                     /* quadros guardados (20 s): a gravacao PARA quando enche, assim o INICIO da tacada nunca se perde */
#define REP_WHOLE 1                                   /* 1 = o replay mostra a tacada INTEIRA (do toque do taco ate as bolas pararem); 0 = so o trecho em volta da ultima bola que caiu */
#define REP_PRE 150                                   /* (REP_WHOLE 0) quadros mostrados antes da bola cair (2,5 s) */
#define REP_POST 70                                   /* (REP_WHOLE 0) quadros mostrados depois */
#define REP_SLOW 0.45f                                /* velocidade perto da cacapa (1.0 = normal) */
typedef struct { float x[16], y[16], z[16], fX[16], fY[16], M[16][9]; float fVX[16], fVY[16]; unsigned char in[16], fT[16], fP[16]; } RepFrame;
static RepFrame repBuf[REPN];
#if REP_WHOLE
#define REPK REPN
#else
#define REPK (REP_PRE + REP_POST + 2)
#endif
static RepFrame repKeep[REPK];                        /* tacada guardada (a ultima em que alguma bola caiu), usada no REPLAY do menu de pausa */
static int repKeepN, repKeepPot;                      /* repKeepN: quadros guardados (0 = nada para rever); repKeepPot: quadro do recorte em que a bola caiu */
static int repFrame, repPotF = -1, repPotBall, repA, repB, repT, repHold, repSfx, repRet, repSaveMsgT;
static float repPos;
static int repPots[16], repPotN, repKeepPots[16], repKeepPotN, repLead;   /* quadros em que cada bola caiu (gravacao / recorte) */
static Ball repSaveB[16];
static int repSaveFT[16], repSaveFP[16], repSavePk[16];
static float repSaveFX[16], repSaveFY[16], repSaveM[16][9], repSaveFVX[16], repSaveFVY[16];

/* contexto da partida (mesa, cores, personagens...) para rever o replay depois, pela tela de configurar */
typedef struct { int tableSel, tTable, tourney, gmode, mode, colSel[2], charSel[4], ballTheme, wbSel[2], gdSel[2]; } RepCtx;
static RepCtx repCtx, repCtxTmp;
static int repHave, repFromSetup;                     /* repHave: existe replay da partida anterior (so ate a proxima tacada) */
static void repCtxGet(RepCtx *c)
{
    c->tableSel = tableSel; c->tTable = tTable; c->tourney = tourney; c->gmode = gmode; c->mode = mode; c->ballTheme = ballTheme;
    memcpy(c->colSel, colSel, sizeof colSel); memcpy(c->charSel, charSel, sizeof charSel);
    memcpy(c->wbSel, wbSel, sizeof wbSel); memcpy(c->gdSel, gdSel, sizeof gdSel);
}
static void repCtxSet(const RepCtx *c)
{
    tableSel = c->tableSel; tTable = c->tTable; tourney = c->tourney; gmode = c->gmode; mode = c->mode; ballTheme = c->ballTheme;
    memcpy(colSel, c->colSel, sizeof colSel); memcpy(charSel, c->charSel, sizeof charSel);
    memcpy(wbSel, c->wbSel, sizeof wbSel); memcpy(gdSel, c->gdSel, sizeof gdSel);
}

static void repReset(void) { repFrame = 0; repPotF = -1; repPotN = 0; repHave = 0; }

static void repRecord(void)                           /* chamada 1x por quadro enquanto as bolas rolam */
{
    RepFrame *f;
    int i;
    if (repFrame >= REPN) return;                        /* buffer cheio: mantem o inicio da tacada, nao sobrescreve */
    f = &repBuf[repFrame];
    for (i = 0; i < 16; i++) {
        f->x[i] = b[i].x; f->y[i] = b[i].y; f->z[i] = b[i].z; f->in[i] = (unsigned char)b[i].in;
        f->fT[i] = (unsigned char)fallT[i]; f->fP[i] = (unsigned char)fallP[i]; f->fX[i] = fallX[i]; f->fY[i] = fallY[i]; f->fVX[i] = fallVX[i]; f->fVY[i] = fallVY[i];
        memcpy(f->M[i], ballM[i], sizeof f->M[i]);
        if (fallT[i] == FALLN) { repPotF = repFrame; repPotBall = i; if (repPotN < 16) repPots[repPotN++] = repFrame; }     /* bola acabou de cair: guarda o quadro */
    }
    repFrame++;
}

static void repApply(int fi)
{
    RepFrame *f = &repKeep[fi];
    int i;
    for (i = 0; i < 16; i++) {
        b[i].x = f->x[i]; b[i].y = f->y[i]; b[i].z = f->z[i]; b[i].in = f->in[i]; b[i].vx = b[i].vy = 0.0f; b[i].vz = 0.0f;
        fallT[i] = f->fT[i]; fallP[i] = f->fP[i]; fallX[i] = f->fX[i]; fallY[i] = f->fY[i]; fallVX[i] = f->fVX[i]; fallVY[i] = f->fVY[i];
        memcpy(ballM[i], f->M[i], sizeof f->M[i]);
    }
}

static void repLaunch(int ret);
static void repMaybeStart(void)                       /* chamar logo depois de resolve(): guarda a ultima bola que caiu; no fim da partida ja mostra o replay */
{
    int i, a, bb, lo, over = (state == S_OVER);
    if (repFrame < 2 || repPotF < 0) return;             /* sem quadros gravados ou nenhuma bola caiu nesta tacada (o replay anterior continua guardado) */
    lo = 0;                                              /* a gravacao nunca sobrescreve: o quadro 0 e o inicio da tacada */
#if REP_WHOLE
    a = lo;                                              /* da primeira bola em movimento ate todas pararem */
    bb = repFrame - 1;
#else
    a = repPotF - REP_PRE;  if (a < lo) a = lo;
    bb = repPotF + REP_POST; if (bb > repFrame - 1) bb = repFrame - 1;
#endif
    if (bb - a < 20 || bb - a + 1 > REPK) return;
    for (i = 0; i <= bb - a; i++) repKeep[i] = repBuf[(a + i) % REPN];
    repKeepN = bb - a + 1; repKeepPot = repPotF - a;
    { int k; repKeepPotN = 0; for (k = 0; k < repPotN; k++) if (repPots[k] >= a && repPots[k] <= bb) repKeepPots[repKeepPotN++] = repPots[k] - a; }
    if (over) { repHave = 1; repCtxGet(&repCtx); repLaunch(state); }   /* fim de partida: mostra na hora e guarda para rever na tela de configurar */
}

static void repLaunch(int ret)                        /* guarda o estado atual e comeca o replay (ret = estado para onde voltar) */
{
    memcpy(repSaveB, b, sizeof b); memcpy(repSaveFT, fallT, sizeof fallT); memcpy(repSaveFP, fallP, sizeof fallP);
    memcpy(repSavePk, pocketed, sizeof pocketed); memcpy(repSaveFX, fallX, sizeof fallX); memcpy(repSaveFY, fallY, sizeof fallY);
    memcpy(repSaveM, ballM, sizeof ballM); memcpy(repSaveFVX, fallVX, sizeof fallVX); memcpy(repSaveFVY, fallVY, sizeof fallVY);
    repRet = ret; repSaveMsgT = msgTimer;
    repA = 0; repB = repKeepN - 1;
    repPos = (float)repA; repT = 0; repHold = 0; repSfx = 0; repLead = 0;
    msgTimer = 0;
    state = S_REPLAY;
}

static void repEnd(void)                              /* volta para o estado de antes do replay (fim de jogo ou mira) */
{
    memcpy(b, repSaveB, sizeof b); memcpy(fallT, repSaveFT, sizeof fallT); memcpy(fallP, repSaveFP, sizeof fallP);
    memcpy(pocketed, repSavePk, sizeof pocketed); memcpy(fallX, repSaveFX, sizeof fallX); memcpy(fallY, repSaveFY, sizeof fallY);
    memcpy(ballM, repSaveM, sizeof ballM); memcpy(fallVX, repSaveFVX, sizeof fallVX); memcpy(fallVY, repSaveFVY, sizeof fallVY);
    if (repRet == S_OVER) overT = 0; else msgTimer = repSaveMsgT;
    if (repFromSetup) { repCtxSet(&repCtxTmp); repFromSetup = 0; }   /* volta as opcoes da tela de configurar */
    state = repRet;
}

static void repWatchPrev(void)                        /* configurar partida: rever o replay da partida anterior */
{
    if (!repHave || repKeepN < 2) return;
    repCtxGet(&repCtxTmp); repCtxSet(&repCtx); repFromSetup = 1;
    repLaunch(S_SETUP);
}

#define REP_LEAD 24                                   /* quadros parado no inicio: mostra a mesa antes da bola sair */
static void repUpdate(int pressed)                    /* 1 passo do replay (estado S_REPLAY): repete ate apertar X */
{
    int fi, k, near = 0;
    repT++;
    if (repT > 12 && (pressed & (PAD_CROSS | PAD_START))) { repEnd(); return; }      /* X pula o replay */
    fi = (int)repPos; if (fi > repB) fi = repB;
    repApply(fi);
    while (repSfx < repKeepPotN && fi >= repKeepPots[repSfx]) { SFX(SFX_POCKET, 90); repSfx++; }   /* som de cada bola que cai */
    for (k = 0; k < repKeepPotN; k++)                    /* camera lenta em volta de TODA bola que cai */
        if (fi >= repKeepPots[k] - 18 && fi <= repKeepPots[k] + FALLN + 10) { near = 1; break; }
    if (fi >= repB) { if (++repHold > 30) { repPos = (float)repA; repHold = 0; repSfx = 0; repLead = 0; } }   /* chegou no fim: recomeca */
    else if (fi <= repA && repLead < REP_LEAD) repLead++;                                                   /* segura um instante no inicio da tacada */
    else repPos += near ? REP_SLOW : 1.0f;
}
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
    static const char *const B[2] = { "RIVAL 1", "RIVAL 2" };
    if (duo) return (pl == 1 && mode == 0) ? B[member[1]] : H[pl][member[pl]];
    return pname1(pl);
}
static const char *pname1(int pl) { if (tourney) return tName[pl ? tOpp : tSeat];
    return (pl == 1 && mode == 0) ? "RIVAL" : pnames[pl]; }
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
    if (bn >= 2 && !rvNoted[0]) { rvNoted[0] = 1; sprintf(rvMsg, "O RIVAL ANOTOU: VOCE ADORA %s", AB_NAME[best]); }
    else if (bn >= 4 && !rvLearnAb) { rvLearnAb = best; sprintf(rvMsg, "O RIVAL APRENDEU: %s DEMORA MAIS PARA VOLTAR", AB_NAME[best]); }
    else if (rvPots >= 4 && rvPock[bp] * 2 >= rvPots && !rvNoted[1]) { rvNoted[1] = 1; strcpy(rvMsg, "O RIVAL NOTOU: SEMPRE NA MESMA CACAPA, NE?"); }
    else if (rvPots >= 6 && rvPock[bp] >= 4 && rvPock[bp] * 100 >= rvPots * 40 && rvBlindPk < 0) { rvBlindPk = bp; strcpy(rvMsg, "O RIVAL BLINDOU A SUA CACAPA FAVORITA!"); }
    else if (rvHardBreaks >= 2 && !rvBreakL) { rvBreakL = 1; strcpy(rvMsg, "O RIVAL APRENDEU A SEGURAR A SUA QUEBRA"); }
    else if (rvShots >= 8 && rvBrute * 100 >= rvShots * 60 && !rvFastL) { rvFastL = 1; strcpy(rvMsg, "O RIVAL TE CONHECE: SEMPRE FORCA MAXIMA! BARRA RAPIDA"); }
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
/* ================= LOJA: moedas, itens e save no memory card ================= */
#define SH_MAXI 32                                  /* maximo de itens por aba (a posse e um mascara de bits num int: ate 32, use sempre 1u << n) */
#define MOL_CAMP 19                                 /* moldura CAMPEAO e titulo CAMPEAO DO TORNEIO: liberados ao ganhar um torneio (preco -1 = nao se compra) */
#define TIT_CAMP 31
typedef struct { const char *name; int price; const char *desc; } ShopItem;
static const char *const SH_CATN[SH_CATS] = { "GIZ", "BOLAS", "RASTRO", "CACAPA", "TITULOS", "MOLDURAS" };
static const int SH_N[SH_CATS] = { 22, 8, 10, 13, 32, 20 };
static const ShopItem SH_IT[SH_CATS][SH_MAXI] = {
    { { "AZUL", 0, "O GIZ CLASSICO" }, { "VERDE", 80, "NUVEM DE PO VERDE" }, { "ROSA", 80, "NUVEM DE PO ROSA" },
      { "DOURADO", 200, "PO DOURADO COM BRILHOS" }, { "ROXO MAGICO", 150, "PO MAGICO COM FAISCAS" }, { "ARCO-IRIS", 300, "MUDA DE COR O TEMPO TODO" },
      { "VERMELHO", 80, "GIZ VERMELHO VIVO" }, { "LARANJA", 80, "GIZ LARANJA" }, { "CIANO", 100, "GIZ CIANO BRILHANTE" },
      { "VERDE ACIDO", 120, "PO VERDE FLUORESCENTE" }, { "OBSIDIANA", 150, "GIZ PRETO COM PO ESCURO" }, { "PRATA", 200, "GIZ PRATEADO COM BRILHO" },
      { "VINHO", 120, "GIZ VINHO ELEGANTE" }, { "NEVE", 150, "GIZ BRANCO COMO NEVE" },
      { "FOGO", 350, "CHAMAS: VERMELHO, LARANJA E AMARELO" }, { "GALAXIA", 400, "AZUL, ROXO E ROSA DO ESPACO" },
      { "AMARELO", 100, "GIZ AMARELO LIMAO" }, { "MARINHO", 120, "GIZ AZUL MARINHO PROFUNDO" }, { "TURQUESA", 120, "GIZ TURQUESA TROPICAL" },
      { "LILAS", 100, "GIZ LILAS SUAVE" }, { "BRONZE", 150, "GIZ BRONZE METALICO" }, { "CORAL", 100, "GIZ CORAL VIBRANTE" } },
    { { "CLASSICAS", 0, "AS BOLAS DE SEMPRE" }, { "CAVEIRA", 250, "CAVEIRINHAS NAS BOLAS" }, { "PLANETAS", 250, "FAIXAS E ANEIS DE PLANETA" },
      { "FRUTAS", 200, "SEMENTES DE FRUTA NA CASCA" }, { "BRILHO NO ESCURO", 300, "BOLAS NEON QUE BRILHAM" },
      { "CHAMAS", 300, "BOLAS COM LABAREDAS NA BASE" }, { "OURO", 400, "BOLAS DOURADAS E LUXUOSAS" }, { "GELO", 300, "BOLAS CONGELADAS AZUIS" } },
    { { "NENHUM", 0, "SEM RASTRO" }, { "FOGO", 150, "RASTRO DE FOGO ATRAS DA BOLA" }, { "GELO", 150, "RASTRO DE GELO ATRAS DA BOLA" },
      { "NEON VERDE", 150, "RASTRO NEON ATRAS DA BOLA" }, { "ARCO-IRIS", 300, "RASTRO COLORIDO ATRAS DA BOLA" },
      { "ROXO", 150, "RASTRO MAGICO ROXO" }, { "DOURADO", 250, "RASTRO DE OURO BRILHANTE" }, { "ROSA", 150, "RASTRO ROSA NEON" },
      { "SANGUE", 200, "RASTRO VERMELHO ESCURO" }, { "GALAXIA", 350, "AZUL, ROXO E ROSA DO ESPACO" } },
    { { "PADRAO", 0, "SO A BOLA CAINDO" }, { "CONFETE", 120, "EXPLOSAO DE CONFETE" }, { "FOGO", 200, "EXPLOSAO DE FOGO" }, { "RAIO", 250, "UM RAIO CAI NA CACAPA" },
      { "ESTRELAS", 200, "CHUVA DE ESTRELAS DOURADAS" }, { "CORACOES", 200, "CORACOES SOBEM DA CACAPA" }, { "GELO", 250, "CACOS DE GELO VOANDO" },
      { "MOEDAS", 300, "MOEDAS PULANDO PARA FORA" }, { "BOLHAS", 150, "BOLHAS SOBEM DA CACAPA" },
      { "FOGOS", 400, "FOGOS DE ARTIFICIO COLORIDOS" }, { "MAGIA", 350, "FAISCAS MAGICAS GIRANDO" },
      { "NEVE", 200, "FLOCOS DE NEVE CAINDO" }, { "SANGUE", 300, "RESPINGOS DE SANGUE" } },
    { { "NENHUM", 0, "SEM TITULO NO PLACAR" }, { "NOVATO", 30, "PARA QUEM ESTA COMECANDO" }, { "TUBARAO", 150, "O TERROR DA MESA" },
      { "MESTRE DAS CACAPAS", 300, "NINGUEM ENCACAPA COMO VOCE" }, { "REI DA SINUCA", 500, "O TITULO DOS CAMPEOES" }, { "LENDA", 800, "SO OS MELHORES USAM" },
      /* titulos dos PERSONAGENS (frase de cada um), do mais comum ao mais raro. Sempre no FIM da lista: o save guarda o numero do item */
      { "NOOT NOOT", 100, "PINGUIM: O GRITO DO PINGUIM" }, { "BIP BOP", 100, "ROBO: BIP BOP, TACADA CALCULADA" },
      { "VIM EM PAZ", 100, "ALIEN: VIM EM PAZ... E PARA GANHAR" }, { "YEEHAW", 100, "COWBOY: O GRITO DO FAROESTE" },
      { "VALHALLA", 200, "VIKING: ATE O SALAO DOS HEROIS" }, { "SILENCIO", 200, "NINJA: ELE ENCACAPA SEM FAZER BARULHO" },
      { "NAO CONTAVAM", 200, "CHAPOLIN: NAO CONTAVAM COM MINHA ASTUCIA" }, { "ARRR MATEY", 200, "PIRATA: ARRR! TODOS NO CONVES" },
      { "MIAU", 200, "GATO: MIAU! SETE VIDAS NA MESA" },
      { "ACESSO TOTAL", 300, "HACKER: SISTEMA INVADIDO" }, { "FURIA DO MAR", 300, "POSEIDON: A MARE SOBE" },
      { "NOITE ETERNA", 400, "VAMPIRO: A NOITE E MINHA" }, { "ABRACADABRA", 400, "MAGO: UM TOQUE E A BOLA CAI" },
      { "HO HO HO", 400, "PAPAI NOEL: HO HO HO! FELIZ NATAL" }, { "HORA CERTA", 400, "MESTRE DO TEMPO: SEMPRE NA HORA H" },
      { "ODEIO NATAL", 600, "GRINCH: VOU ROUBAR AS SUAS BOLAS" }, { "ESTA PRESO", 600, "POLICIAL: MAO NA MESA, VOCE ESTA PRESO" },
      { "SETE PALMOS", 900, "COVEIRO: SUAS BOLAS VAO PARA A COVA" },
      /* titulos novos: sempre no FIM da lista (o save guarda o numero do item) */
      { "SORTUDO", 120, "ATE A BOLA 8 TE AJUDA" }, { "PROFISSIONAL", 250, "TACADA DE QUEM VIVE DISSO" },
      { "CRAQUE DA MESA", 300, "TODO MUNDO TEM MEDO" }, { "INVICTO", 450, "NINGUEM TE VENCE" },
      { "CAMPEAO", 600, "O MELHOR DO TORNEIO" }, { "REI DO EFEITO", 700, "A BRANCA OBEDECE VOCE" },
      { "IMBATIVEL", 1000, "O TITULO MAIS RARO DA LOJA" },
      { "CAMPEAO DO TORNEIO", -1, "SO QUEM GANHA UM TORNEIO USA" } },
    { { "NENHUMA", 0, "PAINEL SEM MOLDURA" }, { "DOURADA", 150, "MOLDURA DE OURO" }, { "NEON AZUL", 200, "MOLDURA NEON PULSANDO" },
      { "FOGO", 300, "MOLDURA COM CHAMAS" }, { "GELO", 300, "MOLDURA COM GELO" }, { "ARCO-IRIS", 500, "MOLDURA QUE MUDA DE COR" },
      { "ROSA NEON", 200, "NEON ROSA PULSANDO" }, { "VERDE NEON", 200, "NEON VERDE PULSANDO" }, { "ROXA", 350, "FAISCAS MAGICAS CORRENDO" },
      { "NATAL", 350, "PISCA-PISCA VERMELHO, VERDE E BRANCO" }, { "CORACOES", 300, "CORACOES PULSANDO NOS CANTOS" },
      { "ESTRELAS", 350, "ESTRELINHAS PISCANDO" }, { "ELETRICA", 450, "RAIOS CORRENDO NA BORDA" },
      { "SANGUE", 450, "PINGOS DE SANGUE ESCORRENDO" }, { "PRATA", 500, "METAL COM BRILHO CORRENDO" },
      { "LARANJA NEON", 200, "NEON LARANJA PULSANDO" }, { "CIANO NEON", 200, "NEON CIANO PULSANDO" },
      { "DIAMANTE", 600, "BRILHOS DE DIAMANTE CORRENDO" }, { "VENENO", 450, "GOTAS VERDES ESCORRENDO" },
      { "CAMPEAO", -1, "OURO DE CAMPEAO (GANHE UM TORNEIO)" } },
};

#if USE_MEMCARD
#define SH_MAGIC 0x53484C38u
#define SH_FILE "mc0:8BALLREIS/loja.sav"
typedef struct { u32 magic; int coins; int own[SH_CATS]; int eq[SH_CATS]; u32 pad; u32 sum; } ShopSave;
static ShopSave shBuf __attribute__((aligned(64)));
static int shLoaded, shSaveFail;
static u64 CA(int r, int gg, int bb, int a);                          /* definida mais abaixo */
static float tw(float s, const char *t);
static int saveIconT, saveIconErr;                    /* icone de "salvando no memory card" (frames restantes / deu erro) */
static void saveMark(int ok)
{
    if (saveIconT <= 0) SFX(ok ? SFX_SAVE : SFX_FOUL, ok ? 55 : 45);      /* som so quando o icone aparece (varios saves seguidos nao repetem) */
    saveIconT = 150; saveIconErr = !ok;
}
static void saveIconDraw(void)                        /* canto superior direito: cartao verde = salvo, vermelho = erro */
{
    int a;
    u64 c, d;
    if (saveIconT <= 0) return;
    saveIconT--;
    a = saveIconT > 40 ? 0x80 : saveIconT * 0x80 / 40;
    c = saveIconErr ? CA(255, 90, 90, a) : CA(120, 235, 150, a);
    d = CA(8, 14, 26, a);
    rect(590.0f, 4.0f, 634.0f, 44.0f, CA(0, 0, 0, a * 3 / 4));
    rect(604.0f, 8.0f, 620.0f, 28.0f, c);
    rect(614.0f, 8.0f, 620.0f, 14.0f, d);
    rect(607.0f, 21.0f, 609.0f, 27.0f, d); rect(611.0f, 21.0f, 613.0f, 27.0f, d); rect(615.0f, 21.0f, 617.0f, 27.0f, d);
    text(612.0f - tw(0.2f, saveIconErr ? "ERRO" : "SALVO") * 0.5f, 31.0f, 0.2f, c, saveIconErr ? "ERRO" : "SALVO");
}
static u32 shSum(const ShopSave *sv)
{
    const u8 *q = (const u8 *)sv; u32 h = 2166136261u; unsigned k;
    for (k = 0; k < sizeof(ShopSave) - sizeof(u32); k++) { h ^= q[k]; h *= 16777619u; }
    return h;
}

/* le o save. merge = 1: soma as moedas ja ganhas nesta sessao (o cartao so ficou pronto depois). Devolve 1 se o arquivo existe */
static int shTryLoad(int merge)
{
    int fd, r, k;
    fd = open(SH_FILE, O_RDONLY);
    if (fd < 0) return 0;
    memset(&shBuf, 0, sizeof(shBuf));
    r = (int)read(fd, &shBuf, sizeof(shBuf));
    close(fd);
    if (r == (int)sizeof(shBuf) && shBuf.magic == SH_MAGIC && shBuf.sum == shSum(&shBuf) && shBuf.coins >= 0) {
        shCoins = (merge ? shCoins : 0) + shBuf.coins; if (shCoins > 999999) shCoins = 999999;
        for (k = 0; k < SH_CATS; k++) {
            shOwn[k] |= shBuf.own[k] | 1;
            if (!merge || shEq[k] == 0)
                shEq[k] = (shBuf.eq[k] >= 0 && shBuf.eq[k] < SH_N[k] && ((shOwn[k] >> shBuf.eq[k]) & 1)) ? shBuf.eq[k] : 0;
        }
    }
    return 1;
}
#endif

typedef struct { u32 magic; int meu[P_N]; int opt[6]; int rare; int st[ST_N]; u32 sum; } Prof;
static Prof prLast;
#if USE_MEMCARD
#define PR_FILE "mc0:8BALLREIS/perfil.sav"
static Prof prBuf __attribute__((aligned(64)));
static int prLoaded;
#endif
static u32 prSum(const Prof *v)
{
    const u8 *q = (const u8 *)v; u32 h = 2166136261u; unsigned k;
    for (k = 0; k < sizeof(Prof) - sizeof(u32); k++) { h ^= q[k]; h *= 16777619u; }
    return h;
}
static void prFill(Prof *v)
{
    memset(v, 0, sizeof(*v));
    v->magic = 0x50524631u;
    memcpy(v->meu, meu, sizeof(meu)); memcpy(v->st, stats, sizeof(stats));
    v->opt[0] = sndOn; v->opt[1] = musOn; v->opt[2] = volLvl; v->opt[3] = fxOn; v->opt[4] = tipsOn; v->opt[5] = camMode;
    v->rare = rareOwn;
    v->sum = prSum(v);
}
/* merge = 1: o cartao so ficou pronto depois; soma o progresso e mantem o visual e as opcoes atuais */
static void prLoad(int merge)
{
#if USE_MEMCARD
    int fd, r, k;
    fd = open(PR_FILE, O_RDONLY);
    if (fd < 0) return;
    r = (int)read(fd, &prBuf, sizeof(prBuf));
    close(fd);
    prLoaded = 1;
    if (r != (int)sizeof(prBuf) || prBuf.magic != 0x50524631u || prBuf.sum != prSum(&prBuf)) return;
    rareOwn |= prBuf.rare;
    for (k = 0; k < ST_N; k++) {
        if (k == ST_SEQ || !merge) { if (prBuf.st[k] > stats[k]) stats[k] = prBuf.st[k]; }
        else stats[k] += prBuf.st[k];
    }
    if (merge) return;
    for (k = 0; k < P_N; k++) if (prBuf.meu[k] >= 0 && prBuf.meu[k] < MMAX[k]) meu[k] = prBuf.meu[k];
    sndOn = !!prBuf.opt[0]; musOn = !!prBuf.opt[1]; fxOn = !!prBuf.opt[3]; tipsOn = !!prBuf.opt[4];
    if (prBuf.opt[2] >= 0 && prBuf.opt[2] <= 10) volLvl = prBuf.opt[2];
    if (prBuf.opt[5] >= 0 && prBuf.opt[5] <= 3) camMode = prBuf.opt[5];
#else
    (void)merge;
#endif
}
static void prSave(void)
{
#if USE_MEMCARD
    int fd;
    if (!prLoaded) prLoad(1);
    prFill(&prBuf);
    mkdir("mc0:8BALLREIS", 0777);
    fd = open(PR_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd >= 0) {
        int okw = (write(fd, &prBuf, sizeof(prBuf)) == (int)sizeof(prBuf));
        if (okw) prLoaded = 1;
        close(fd);
        saveMark(okw);
    } else saveMark(0);
#endif
    prFill(&prLast);
}
static void prCheck(void)                      /* chamado no menu: grava so quando algo mudou */
{
    Prof v;
    prFill(&v);
    if (memcmp(&v, &prLast, sizeof(v))) prSave();
}

static void shopSave(void)
{
    prSave();
#if USE_MEMCARD
    int fd, r, k;
    if (!shLoaded && shTryLoad(1)) shLoaded = 1;           /* o cartao pode ter ficado pronto so agora */
    memset(&shBuf, 0, sizeof(shBuf));
    shBuf.magic = SH_MAGIC; shBuf.coins = shCoins;
    for (k = 0; k < SH_CATS; k++) { shBuf.own[k] = shOwn[k]; shBuf.eq[k] = shEq[k]; }
    shBuf.sum = shSum(&shBuf);
    mkdir("mc0:8BALLREIS", 0777);                              /* se ja existe, so devolve erro (ignorado) */
    fd = open(SH_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) { shSaveFail = 1; saveMark(0); return; }
    r = (int)write(fd, &shBuf, sizeof(shBuf));
    close(fd);
    shSaveFail = (r != (int)sizeof(shBuf));
    if (!shSaveFail) shLoaded = 1;
    saveMark(!shSaveFail);
#endif
}

static void shopInit(void)
{
    int k;
    for (k = 0; k < SH_CATS; k++) { shOwn[k] = 1; shEq[k] = 0; }
    shCoins = 0;
#if USE_MEMCARD
    SifLoadModule("rom0:MCMAN", 0, NULL);
    SifLoadModule("rom0:MCSERV", 0, NULL);
    if (shTryLoad(0)) shLoaded = 1;
#endif
    prLoad(0);
    prFill(&prLast);
    ballStyle = shEq[SC_BOLA];
}

/* moedas que o jogador ganha se vencer a partida (o HUD mostra esse valor no centro, como o pote do 8 Ball Pool) */
static int prizeWin(void)
{
    if (tourney && tSeat) return 0;                     /* partida do amigo contra o BOT: sem moedas do jogador 1 */
    if (mode == 0) return tourney ? (tRound == tRounds - 1 ? 200 : 60) : 25 + 15 * botLevel;
    return 15;
}

static void seqConta(void)                      /* sequencia de bolas do jogador 1 */
{
    int i;
    for (i = 1; i < 16; i++) if (pocketed[i]) seqNow++;
    if (seqNow > stats[ST_SEQ]) stats[ST_SEQ] = seqNow;
}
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
        setmsg("RIVAL TROCOU DE TACO E USOU UM PODER");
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
        { char cb[64]; sprintf(cb, "RIVAL CANTOU A CACAPA DA 8: %s", PK_NAME[callPk]); setmsg(cb); }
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
    static int slow, fast, ups;
    if (frameK > 1.3f) { slow++; fast = 0; } else { fast++; if (slow > 0) slow--; }
    if (slow > 40 && perfLvl < 3) { perfLvl++; slow = 0; }                     /* ~0,7 s de quadros lentos: baixa o detalhe */
    else if (fast > 1800 && perfLvl > PERF_MIN && ups < 2) { perfLvl--; fast = 0; ups++; }   /* 30 s lisos: tenta subir (no maximo 2 vezes) */
#if GFX_AA
    aaLvl = perfLvl >= 2 ? 0 : (perfLvl == 1 ? 1 : 2);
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
/* ---------- desenho do jogo ---------- */
typedef struct { const char *name; u8 felt[3], wood[3], dia[3]; int style; } TableDef;   /* style: 0 normal, 1 preta/ouro, 2 neon animada */
#define NTABLES 28
static const TableDef TABLES[NTABLES] = {
    { "CLASSICA", { 24,114, 68}, {124, 74, 33}, {236,226,190} },
    { "FENIX",    { 14,128, 52}, { 34, 34, 38}, {240,240,244} },
    { "OCEANO",   { 28, 92,170}, {118, 78, 40}, {236,226,190} },
    { "VINHO",    {130, 28, 44}, { 70, 38, 22}, {230,210,170} },
    { "ROYAL",    { 98, 52,150}, { 30, 30, 38}, {230,226,240} },
    { "PRETA OURO", { 26, 26, 34}, { 18, 16, 14}, {212,175, 80}, 1 },
    { "NEON",     {  8, 18, 46}, { 14, 14, 28}, {120,220,255}, 2 },
    { "FOGO",     { 74, 12, 10}, { 34, 14, 10}, {255,170, 60}, 3 },
    { "GELO",     {118,186,224}, {206,228,244}, {255,255,255}, 4 },
    { "GALAXIA",  { 20, 10, 56}, { 20, 16, 38}, {200,170,255}, 5 },
    { "MATRIX",   {  6, 38, 18}, {  6, 22, 10}, { 60,255,100}, 6 },
    { "VEGAS",    {150, 16, 32}, { 58, 20, 16}, {255,215, 90}, 7 },
    { "ARCO-IRIS",{ 44, 44, 70}, {236,236,242}, {255,255,255}, 8 },
    { "ROSA",     {198, 72,132}, { 92, 32, 62}, {255,226,236} },
    { "TURQUESA", { 12,138,150}, { 22, 52, 62}, {230,250,250} },
    { "FAROESTE", {176,130, 74}, { 74, 42, 22}, {244,210,140}, 9 },
    { "NOITE LUA",{ 10, 16, 44}, { 12, 14, 30}, {190,205,255}, 10 },
    { "HALLOWEEN",{ 74, 30, 98}, { 22, 12, 10}, {255,140, 24}, 11 },
    { "VAMPIRO",  {112, 12, 32}, { 22, 10, 16}, {232,232,242}, 12 },
    { "NATAL",    { 16,100, 54}, {158, 26, 34}, {255,255,255}, 13 },
    { "HACK",     {  6, 18, 30}, { 10, 14, 20}, {  0,255,210}, 14 },
    { "CHAPOLIN", {176, 30, 38}, {236,186, 30}, {255,230, 90}, 15 },
    { "TEMPO",    { 18, 30, 78}, { 20, 24, 56}, {255,214, 90}, 16 },
    { "GRINCH",   { 74,158, 48}, { 40, 26, 30}, {255, 70, 60}, 17 },
    { "ABISMO",   {  8, 62,122}, { 10, 30, 56}, {130,235,255}, 18 },
    { "CEMITERIO",{ 30, 52, 44}, { 34, 28, 38}, {180,200,180}, 19 },
    { "DELEGACIA",{ 38, 66,122}, { 20, 26, 48}, {255,215, 80}, 20 },
    { "POOL AZUL",{ 36,136,204}, {142, 26, 38}, {238,232,214}, 21 },   /* feltro azul, madeira vermelha, diamantes claros, cacapas pretas */
};
static u64 tcCush, tcCushHi, tcCushLo, tcDia, tcRail, tcMouth;     /* cores derivadas da mesa escolhida (tcMouth: boca escura das cacapas) */

/* MESAS EM 3D: 1 = mesa com volume (moldura com bisel e luz de cima-esquerda, corpo/laterais da mesa, tabelas com topo,
   encosto e sombra no feltro, cacapas fundas com aro e diamantes facetados); 0 = mesa chapada de antes (mais leve).
   Vale para todas as mesas, no jogo e nas previas dos menus. Se o FPS cair de 60 no PS2, ponha 0. */
#ifndef TABLE_3D
#define TABLE_3D 1
#endif
static u64 CA(int r, int gg, int bb, int a);                          /* definida mais abaixo */
static u64 tcDiaHi, tcDiaMid, tcDiaLo;                               /* facetas do diamante (claro / medio / escuro) */

static u64 withA(u64 c, int a)                                       /* mesma cor, outra transparencia */
{ return (c & 0x00000000FFFFFFFFULL & ~0xFF000000ULL) | ((u64)(a & 0xFF) << 24); }

static void cushH(float xa, float xb, float yo, float yi, float ra, float rb)   /* ra/rb: inclinacao da ponta (canto = 11, meio = 3 quase reto) */
{
    float la = xa - ra, lb = xb + rb;
    if (ra > 8.0f) quad(xa - 40, yo, xa - ra, yo, xa, yi, xa - 40, yi, tcMouth);   /* canto: boca aberta (escura) entre a ponta inclinada da tabela e o buraco */
    if (rb > 8.0f) quad(xb + rb, yo, xb + 40, yo, xb + 40, yi, xb, yi, tcMouth);
#if TABLE_3D
    {   /* tabela com volume: encosta na madeira (escura), sobe ate o nariz (claro), com brilho no topo e sombra no feltro */
        float dir = (yi > yo) ? 1.0f : -1.0f, h = fabsf(yi - yo), t = 2.6f / h;
        float nxa = xa - ra * t, nxb = xb + rb * t, ny = yi - dir * 2.6f;
        u64 cO = tcCushLo, cI = tcCush, hiT = withA(tcCushHi, 0x58), hi0 = withA(tcCushHi, 0x00);
        triG(xa - ra, yo, xb + rb, yo, xb, yi, cO, cO, cI);
        triG(xa - ra, yo, xb, yi, xa, yi, cO, cI, cI);
        triG(nxa, ny, nxb, ny, xb, yi, hi0, hi0, hiT);                    /* brilho do topo da borracha */
        triG(nxa, ny, xb, yi, xa, yi, hi0, hiT, hiT);
        if (dir > 0) gradV(xa + 1, yi, xb - 1, yi + 5.0f, CA(0, 0, 0, 0x34), CA(0, 0, 0, 0x00));   /* sombra no feltro */
        else         gradV(xa + 1, yi - 5.0f, xb - 1, yi, CA(0, 0, 0, 0x00), CA(0, 0, 0, 0x34));
    }
#else
    quad(xa - ra, yo, xb + rb, yo, xb, yi, xa, yi, tcCush);
#endif
    line(xa, yi, xb, yi, tcCushHi);
    line(la, yo, lb, yo, tcCushLo);
    line(xa - ra, yo, xa, yi, tcCushHi);                                 /* pontas inclinadas (meio e cantos) */
    line(xb + rb, yo, xb, yi, tcCushHi);
}

static void cushV(float ya, float yb, float xo, float xi)
{
    quad(xo, ya - 40, xo, ya - 11, xi, ya, xi, ya - 40, tcMouth);         /* canto: boca aberta (escura) entre a ponta inclinada da tabela e o buraco */
    quad(xo, yb + 11, xo, yb + 40, xi, yb + 40, xi, yb, tcMouth);
#if TABLE_3D
    {   /* igual a cushH, na vertical (esquerda e direita) */
        float dir = (xi > xo) ? 1.0f : -1.0f, h = fabsf(xi - xo), t = 2.6f / h;
        float nx = xi - dir * 2.6f, nya = ya - 11.0f * t, nyb = yb + 11.0f * t;
        u64 cO = tcCushLo, cI = tcCush, hiT = withA(tcCushHi, 0x58), hi0 = withA(tcCushHi, 0x00);
        triG(xo, ya - 11, xo, yb + 11, xi, yb, cO, cO, cI);
        triG(xo, ya - 11, xi, yb, xi, ya, cO, cI, cI);
        triG(nx, nya, nx, nyb, xi, yb, hi0, hi0, hiT);                    /* brilho do topo da borracha */
        triG(nx, nya, xi, yb, xi, ya, hi0, hiT, hiT);
        if (dir > 0) gradH(xi, ya + 1, xi + 5.0f, yb - 1, CA(0, 0, 0, 0x34), CA(0, 0, 0, 0x00));   /* sombra no feltro */
        else         gradH(xi - 5.0f, ya + 1, xi, yb - 1, CA(0, 0, 0, 0x00), CA(0, 0, 0, 0x34));
    }
#else
    quad(xo, ya - 11, xo, yb + 11, xi, yb, xi, ya, tcCush);
#endif
    line(xi, ya, xi, yb, tcCushHi);
    line(xo, ya - 11, xo, yb + 11, tcCushLo);
    line(xo, ya - 11, xi, ya, tcCushHi);                                  /* pontas inclinadas dos cantos */
    line(xo, yb + 11, xi, yb, tcCushHi);
}

static void arcBand(float cx, float cy, float r0, float r1, float a0, float a1, u64 c)   /* faixa de arco (chapa metalica do canto) */
{
    int n = 16, i;
    for (i = 0; i < n; i++) {
        float t0 = a0 + (a1 - a0) * i / n, t1 = a0 + (a1 - a0) * (i + 1) / n;
        quad(cx + cosf(t0) * r0, cy + sinf(t0) * r0, cx + cosf(t1) * r0, cy + sinf(t1) * r0,
             cx + cosf(t1) * r1, cy + sinf(t1) * r1, cx + cosf(t0) * r1, cy + sinf(t0) * r1, c);
    }
}

static void diamond(float cx, float cy)
{
#if TABLE_3D
    /* diamante facetado (luz de cima-esquerda): 4 facetas, claro no canto de cima-esquerda e escuro embaixo-direita */
    float a = 3.2f;
    triG(cx, cy - a, cx - a, cy, cx, cy, tcDiaHi, tcDiaMid, tcDia);
    triG(cx, cy - a, cx + a, cy, cx, cy, tcDiaMid, tcDia, tcDiaLo);
    triG(cx + a, cy, cx, cy + a, cx, cy, tcDia, tcDiaLo, tcDiaLo);
    triG(cx, cy + a, cx - a, cy, cx, cy, tcDiaLo, tcDia, tcDiaMid);
#else
    quad(cx, cy - 3, cx + 3, cy, cx, cy + 3, cx - 3, cy, tcDia);
#endif
}


/* ---------- mesas especiais: PRETA OURO (detalhes dourados) e NEON (animada) ---------- */
static u64 CA(int r, int gg, int bb, int a);        /* definida mais abaixo */
static void glowFade(float x1, float y1, float x2, float y2, int a0, int a1, int r, int gg, int bb);   /* idem */
static void tri(float x1, float y1, float x2, float y2, float x3, float y3, u64 c);   /* idem */
static void ringN(float cx, float cy, float r, float w, int n, u64 c);   /* idem */

static void hue3(float h, int *r, int *gg, int *bb)
{
    float x, f;
    int i;
    h -= floorf(h); x = h * 6.0f; i = (int)x; f = x - i;
    switch (i % 6) {
    case 0:  *r = 255; *gg = (int)(255 * f); *bb = 0; break;
    case 1:  *r = (int)(255 * (1.0f - f)); *gg = 255; *bb = 0; break;
    case 2:  *r = 0; *gg = 255; *bb = (int)(255 * f); break;
    case 3:  *r = 0; *gg = (int)(255 * (1.0f - f)); *bb = 255; break;
    case 4:  *r = (int)(255 * f); *gg = 0; *bb = 255; break;
    default: *r = 255; *gg = 0; *bb = (int)(255 * (1.0f - f)); break;
    }
}

static u64 hueCol(float h, int a)
{
    int r, gg, bb;
    hue3(h, &r, &gg, &bb);
    return GS_SETREG_RGBAQ(r, gg, bb, a, 0x00);
}

static void outlineRect(float x1, float y1, float x2, float y2, u64 c)
{
    line(x1, y1, x2, y1, c); line(x1, y2, x2, y2, c);
    line(x1, y1, x1, y2, c); line(x2, y1, x2, y2, c);
}

/* ponto k de N ao longo do retangulo da mesa, a 'g' pixels da borda; (nx,ny) aponta para fora */
static void perim(int k, int N, float g, float *px, float *py, float *nx, float *ny)
{
    float W = TX1 - TX0 + 2 * g, H = TY1 - TY0 + 2 * g, L = 2 * (W + H), q = k * L / N;
    if (q < W)              { *px = TX0 - g + q;              *py = TY0 - g;                 *nx = 0;  *ny = -1; }
    else if (q < W + H)     { *px = TX1 + g;                  *py = TY0 - g + (q - W);       *nx = 1;  *ny = 0; }
    else if (q < 2 * W + H) { *px = TX1 + g - (q - W - H);    *py = TY1 + g;                 *nx = 0;  *ny = 1; }
    else                    { *px = TX0 - g;                  *py = TY1 + g - (q - 2 * W - H); *nx = -1; *ny = 0; }
}

/* mesas animadas novas: 3 FOGO, 4 GELO, 5 GALAXIA, 6 MATRIX, 7 VEGAS, 8 ARCO-IRIS */
static void tableDecoFx(int stage, int style, int mt)
{
    int k, c, j;
    float t = mt * 0.02f, Hh = TY1 - TY0;

    if (style == 3) {                                          /* FOGO */
        if (stage == 0) {
            for (k = 0; k < 72; k++) {                         /* chamas na moldura */
                float px, py, nx, ny, tx, ty, h, sw;
                perim(k, 72, 13.0f, &px, &py, &nx, &ny);
                tx = -ny; ty = nx;
                h = 5.0f + 6.0f * (0.5f + 0.5f * sinf(mt * 0.25f + k * 1.7f));
                sw = 2.0f * sinf(mt * 0.15f + k);
                tri(px - tx * 3.2f, py - ty * 3.2f, px + tx * 3.2f, py + ty * 3.2f,
                    px + nx * h + tx * sw, py + ny * h + ty * sw, CA(255, 80, 20, 0x58));
                tri(px - tx * 1.6f, py - ty * 1.6f, px + tx * 1.6f, py + ty * 1.6f,
                    px + nx * h * 0.55f + tx * sw * 0.5f, py + ny * h * 0.55f + ty * sw * 0.5f, CA(255, 215, 70, 0x68));
            }
        } else if (stage == 1) {
            rect(TX0, TY1 - 52, TX1, TY1, CA(255, 70, 10, 0x0c));
            rect(TX0, TY1 - 24, TX1, TY1, CA(255, 70, 10, 0x0c));
            for (k = 0; k < 26; k++) {                         /* brasas subindo */
                float sp = 0.5f + (k % 5) * 0.18f;
                float ey = TY1 - fmodf(mt * sp + k * 47.0f, Hh), life = (TY1 - ey) / Hh;
                float ex = TX0 + 8 + fmodf(k * 83.7f, 510.0f) + 5.0f * sinf(mt * 0.05f + k);
                rect(ex - 1.2f, ey - 1.2f, ex + 1.2f, ey + 1.2f, CA(255, 210 - (int)(150 * life), 30, 8 + (int)(0x60 * (1.0f - life))));
            }
        } else {
            for (k = 0; k < 6; k++) {
                float pulse = 0.5f + 0.5f * sinf(mt * 0.2f + k * 1.3f);
                discN(PX[k], PY[k], PR[k] + 7.0f, CA(255, 90, 20, 0x10), 10);
                ring(PX[k], PY[k], PR[k] + 4.5f, CA(255, 150 + (int)(60 * pulse), 40, 0x78));
            }
            line(HEADX, TY0, HEADX, TY1, CA(255, 140, 50, 0x30));
        }
    } else if (style == 4) {                                   /* GELO */
        if (stage == 0) {
            outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, CA(220, 240, 255, 0x60));
            for (k = 0; k < 44; k++) {                         /* brilhos de gelo na moldura */
                float px, py, nx, ny, tw2 = sinf(mt * 0.08f + k * 2.3f);
                if (tw2 < 0.2f) continue;
                perim(k, 44, 21.0f, &px, &py, &nx, &ny);
                line(px - 2.5f, py, px + 2.5f, py, CA(255, 255, 255, 0x20 + (int)(0x60 * tw2)));
                line(px, py - 2.5f, px, py + 2.5f, CA(255, 255, 255, 0x20 + (int)(0x60 * tw2)));
            }
            for (k = 0; k < 4; k++) {                          /* flocos nos cantos */
                float cx = (k & 1) ? TX1 + 22 : TX0 - 22, cy = (k & 2) ? TY1 + 22 : TY0 - 22;
                for (j = 0; j < 3; j++) {
                    float a = j * 1.0472f;
                    line(cx - cosf(a) * 6, cy - sinf(a) * 6, cx + cosf(a) * 6, cy + sinf(a) * 6, CA(255, 255, 255, 0x78));
                }
            }
        } else if (stage == 1) {
            float bx = fmodf(mt * 1.1f, 760.0f) - 140.0f, x1 = bx < TX0 ? TX0 : bx, x2 = bx + 34.0f > TX1 ? TX1 : bx + 34.0f;
            outlineRect(TX0 + 3, TY0 + 3, TX1 - 3, TY1 - 3, CA(255, 255, 255, 0x28));
            if (x2 > x1) rect(x1, TY0, x2, TY1, CA(255, 255, 255, 0x0e));
            for (k = 0; k < 30; k++) {                         /* neve caindo */
                float fy = TY0 + fmodf(mt * 0.5f * (0.6f + (k % 4) * 0.25f) + k * 41.0f, Hh);
                float fx = TX0 + 6 + fmodf(k * 113.7f, 516.0f) + 6.0f * sinf(mt * 0.03f + k);
                disc(fx, fy, 1.3f, CA(255, 255, 255, 0x58));
            }
        } else {
            for (k = 0; k < 6; k++) {
                ring(PX[k], PY[k], PR[k] + 4.5f, CA(190, 235, 255, 0x80));
                ring(PX[k], PY[k], PR[k] + 6.5f, CA(190, 235, 255, 0x38));
            }
        }
    } else if (style == 5) {                                   /* GALAXIA */
        if (stage == 0) {
            outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, CA(150, 100, 255, 0x40 + (int)(0x20 * sinf(t))));
            for (k = 0; k < 34; k++) {
                float px, py, nx, ny, tw2 = 0.5f + 0.5f * sinf(mt * 0.07f + k * 1.9f);
                perim(k, 34, 20.0f, &px, &py, &nx, &ny);
                rect(px - 1.0f, py - 1.0f, px + 1.0f, py + 1.0f, CA(210, 180, 255, 0x20 + (int)(0x50 * tw2)));
            }
        } else if (stage == 1) {
            int cyc = mt / 300;
            float ph = fmodf((float)mt, 300.0f) / 300.0f;
            discN(TCX + 120.0f * sinf(t * 0.7f), TCY + 40.0f * cosf(t * 0.5f), 90.0f, CA(110, 50, 200, 0x0a), 20);
            discN(TCX - 140.0f * sinf(t * 0.5f + 1.0f), TCY - 30.0f * cosf(t * 0.6f), 70.0f, CA(30, 110, 220, 0x0a), 20);
            discN(TCX + 60.0f * cosf(t * 0.4f), TCY + 50.0f * sinf(t * 0.9f), 60.0f, CA(220, 60, 160, 0x08), 20);
            for (k = 0; k < 38; k++) {                         /* estrelas */
                float sx = TX0 + 10 + fmodf(k * 151.7f, 508.0f), sy = TY0 + 8 + fmodf(k * 67.3f, 248.0f);
                float tw2 = 0.5f + 0.5f * sinf(mt * 0.06f + k * 1.7f);
                int a = 0x10 + (int)(0x50 * tw2);
                disc(sx, sy, k % 7 == 0 ? 1.7f : 1.1f, (k % 3 == 0) ? CA(255, 235, 170, a) : ((k % 3 == 1) ? CA(190, 210, 255, a) : CA(255, 255, 255, a)));
            }
            if (ph < 0.25f) {                                  /* estrela cadente */
                float u = ph / 0.25f, sx = TX0 + 40 + (cyc % 2) * 140 + u * 320.0f, sy = TY0 + 20 + (cyc % 3) * 60 + u * 110.0f;
                line(sx - 36, sy - 14, sx, sy, CA(255, 255, 255, 0x50));
                line(sx - 18, sy - 7, sx, sy, CA(255, 255, 255, 0x7c));
                disc(sx, sy, 1.7f, CA(255, 255, 255, 0x7c));
            }
        } else {
            for (k = 0; k < 6; k++) {                          /* cacapas viram buracos negros */
                float a = mt * 0.1f + k;
                discN(PX[k], PY[k], PR[k] + 6.0f, CA(90, 40, 170, 0x18), 12);
                ring(PX[k], PY[k], PR[k] + 4.5f, CA(180, 130, 255, 0x80));
                disc(PX[k] + cosf(a) * (PR[k] + 8.0f), PY[k] + sinf(a) * (PR[k] + 8.0f), 1.8f, CA(255, 255, 255, 0x78));
            }
        }
    } else if (style == 6) {                                   /* MATRIX */
        if (stage == 0) {
            int pulse = (int)(0x1c * (1.0f + sinf(mt * 0.1f)));
            outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, CA(60, 255, 100, 0x48 + pulse));
            outlineRect(TX0 - 21.5f, TY0 - 21.5f, TX1 + 21.5f, TY1 + 21.5f, CA(20, 160, 60, 0x40));
        } else if (stage == 1) {
            for (c = 0; c < 26; c++) {                         /* chuva de codigo */
                float x = TX0 + 10 + c * 20.0f, sp = 1.2f + (c % 5) * 0.4f;
                float hy = fmodf(mt * sp + c * 61.0f, Hh + 90.0f) - 10.0f;
                for (j = 0; j < 7; j++) {
                    float y = hy - j * 11.0f;
                    int a = (j == 0) ? 0x78 : 0x50 - j * 10;
                    if (y < 0 || y > Hh - 8) continue;
                    if (a < 6) a = 6;
                    rect(x, TY0 + y, x + 5, TY0 + y + 8, j == 0 ? CA(200, 255, 210, a) : CA(40, 230, 90, a));
                    if (((mt / 6) + c * 3 + j) % 3 == 0) rect(x + 1.5f, TY0 + y + 2, x + 3.5f, TY0 + y + 6, CA(0, 20, 0, a));
                }
            }
        } else {
            for (k = 0; k < 6; k++) {
                ring(PX[k], PY[k], PR[k] + 4.5f, CA(60, 255, 100, 0x80));
                ring(PX[k], PY[k], PR[k] + 6.5f, CA(60, 255, 100, 0x30));
            }
        }
    } else if (style == 7) {                                   /* VEGAS */
        if (stage == 0) {
            for (k = 0; k < 84; k++) {                         /* lampadas piscando em volta */
                float px, py, nx, ny;
                perim(k, 84, 26.5f, &px, &py, &nx, &ny);
                if (((k + mt / 7) % 3) == 0) {
                    discN(px, py, 5.0f, CA(255, 200, 60, 0x14), 8);
                    rect(px - 2.0f, py - 2.0f, px + 2.0f, py + 2.0f, CA(255, 240, 150, 0x7c));
                } else rect(px - 1.5f, py - 1.5f, px + 1.5f, py + 1.5f, CA(120, 90, 40, 0x60));
            }
        } else if (stage == 1) {
            outlineRect(TX0 + 9, TY0 + 9, TX1 - 9, TY1 - 9, CA(255, 215, 90, 0x30));
            ring(TCX, TCY, 30.0f, CA(255, 215, 90, 0x28)); ring(TCX, TCY, 38.0f, CA(255, 215, 90, 0x28));
            for (k = 0; k < 2; k++) {                          /* losangos (naipe) */
                float dx = k ? TX1 - 60.0f : TX0 + 60.0f;
                quad(dx, TCY - 8, dx + 5, TCY, dx, TCY + 8, dx - 5, TCY, CA(255, 215, 90, 0x30));
            }
            for (k = 0; k < 8; k++) {                          /* brilhos */
                float sx = TX0 + 20 + fmodf(k * 173.3f, 488.0f), sy = TY0 + 14 + fmodf(k * 91.7f, 236.0f);
                float tw2 = sinf(mt * 0.09f + k * 2.2f);
                if (tw2 < 0.1f) continue;
                line(sx - 3, sy, sx + 3, sy, CA(255, 240, 170, 0x20 + (int)(0x60 * tw2)));
                line(sx, sy - 3, sx, sy + 3, CA(255, 240, 170, 0x20 + (int)(0x60 * tw2)));
            }
        } else {
            for (k = 0; k < 6; k++) {
                int on = (((k + mt / 9) & 1) == 0);
                ring(PX[k], PY[k], PR[k] + 4.5f, on ? CA(255, 225, 100, 0x80) : CA(190, 140, 50, 0x50));
            }
        }
    } else if (style == 8) {                                   /* ARCO-IRIS */
        if (stage == 0) {
            outlineRect(TX0 - 14.0f, TY0 - 14.0f, TX1 + 14.0f, TY1 + 14.0f, hueCol(t * 0.4f, 0x70));
            outlineRect(TX0 - 17.5f, TY0 - 17.5f, TX1 + 17.5f, TY1 + 17.5f, hueCol(t * 0.4f + 0.33f, 0x70));
            outlineRect(TX0 - 21.0f, TY0 - 21.0f, TX1 + 21.0f, TY1 + 21.0f, hueCol(t * 0.4f + 0.66f, 0x70));
        } else if (stage == 1) {
            for (k = 0; k < 8; k++)                            /* faixas de cor no feltro */
                rect(TX0, TY0 + k * Hh / 8.0f, TX1, TY0 + (k + 1) * Hh / 8.0f, hueCol(t * 0.15f + k / 8.0f, 0x24));
        } else {
            for (k = 0; k < 6; k++) ring(PX[k], PY[k], PR[k] + 4.5f, hueCol(k / 6.0f + mt * 0.006f, 0x80));
        }
    } else if (style == 9) {                                   /* FAROESTE */
        float W = TX1 - TX0;
        if (stage == 0) {
            outlineRect(TX0 - 12.0f, TY0 - 12.0f, TX1 + 12.0f, TY1 + 12.0f, CA(222, 176, 100, 0x50));   /* corda */
            outlineRect(TX0 - 13.5f, TY0 - 13.5f, TX1 + 13.5f, TY1 + 13.5f, CA(120, 80, 40, 0x50));
            for (k = 0; k < 72; k++) {                         /* pregos nas tabuas */
                float px, py, nx, ny;
                perim(k, 72, 24.0f, &px, &py, &nx, &ny);
                discN(px, py, 2.0f, CA(28, 20, 14, 0x70), 6);
                rect(px - 0.8f, py - 1.2f, px + 0.4f, py - 0.2f, CA(235, 205, 150, 0x70));
            }
        } else if (stage == 1) {
            float tx = TX0 - 20.0f + fmodf(mt * 1.1f, W + 40.0f), ty = TY1 - 30.0f - fabsf(sinf(mt * 0.06f)) * 22.0f, a = mt * 0.12f;
            for (k = 0; k < 10; k++) {                         /* estrela de xerife no centro */
                float a0 = -1.5708f + k * 0.62832f, a1 = a0 + 0.62832f;
                float r0 = (k & 1) ? 14.0f : 34.0f, r1 = (k & 1) ? 34.0f : 14.0f;
                tri(TCX, TCY, TCX + cosf(a0) * r0, TCY + sinf(a0) * r0, TCX + cosf(a1) * r1, TCY + sinf(a1) * r1, CA(96, 54, 22, 0x24));
            }
            ring(TCX, TCY, 42.0f, CA(96, 54, 22, 0x30));
            for (k = 0; k < 2; k++) {                          /* cactos nos cantos */
                float cx0 = k ? TX1 - 30.0f : TX0 + 26.0f, cy0 = k ? TY0 + 44.0f : TY1 - 6.0f;
                u64 cg = CA(46, 96, 44, 0x58);
                rect(cx0 - 3, cy0 - 30, cx0 + 3, cy0, cg);
                rect(cx0 - 11, cy0 - 20, cx0 - 3, cy0 - 15, cg); rect(cx0 - 11, cy0 - 28, cx0 - 7, cy0 - 20, cg);
                rect(cx0 + 3, cy0 - 14, cx0 + 11, cy0 - 9, cg);  rect(cx0 + 7, cy0 - 23, cx0 + 11, cy0 - 14, cg);
            }
            for (k = 0; k < 4; k++) {                          /* poeira soprando */
                float dxp = TX0 - 50.0f + fmodf(mt * (1.5f + k * 0.4f) + k * 160.0f, W + 100.0f), dyp = TY0 + 30.0f + k * 60.0f;
                line(dxp, dyp, dxp + 24.0f, dyp, CA(240, 215, 165, 0x1c));
                line(dxp + 6.0f, dyp + 3.0f, dxp + 20.0f, dyp + 3.0f, CA(240, 215, 165, 0x12));
            }
            ringN(tx, ty, 11.0f, 1.6f, 14, CA(112, 76, 38, 0x70));                  /* bola de mato rolando */
            for (k = 0; k < 3; k++) {
                float ca = a + k * 1.0472f;
                line(tx - cosf(ca) * 10.0f, ty - sinf(ca) * 10.0f, tx + cosf(ca) * 10.0f, ty + sinf(ca) * 10.0f, CA(112, 76, 38, 0x60));
            }
        } else {
            for (k = 0; k < 6; k++) {
                ring(PX[k], PY[k], PR[k] + 4.5f, CA(190, 130, 66, 0x80));
                ring(PX[k], PY[k], PR[k] + 6.0f, CA(110, 70, 34, 0x60));
            }
        }
    }
}

/* ---------- mesa NOITE LUA (style 10): ceu escuro, lua crescente, estrelas, nuvens e estrela cadente ---------- */
static void moonCrescent(float cx, float cy, float r, int a, int cr, int cg, int cb)
{
    float dy, ri = r * 0.84f, off = r * 0.42f, step = r > 12.0f ? 1.5f : 1.0f;
    for (dy = -r + 0.01f; dy < r; dy += step) {
        float wo = sqrtf(r * r - dy * dy), xl = cx - wo, xr = cx + wo, wi2 = ri * ri - dy * dy;
        if (wi2 > 0.0f) {
            float wi = sqrtf(wi2), ia = cx + off - wi, ib = cx + off + wi;
            if (ia > xl) rect(xl, cy + dy, ia < xr ? ia : xr, cy + dy + step, CA(cr, cg, cb, a));
            if (ib < xr) rect(ib, cy + dy, xr, cy + dy + step, CA(cr, cg, cb, a));
        } else {
            rect(xl, cy + dy, xr, cy + dy + step, CA(cr, cg, cb, a));
        }
    }
}

static void tableDecoNight(int stage, int mt)
{
    int k;
    float W = TX1 - TX0;
    if (stage == 0) {
        outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, COL(150,162,200));
        outlineRect(TX0 - 21.5f, TY0 - 21.5f, TX1 + 21.5f, TY1 + 21.5f, CA(90, 105, 160, 0x60));
        for (k = 0; k < 28; k++) {                          /* estrelinhas na moldura */
            float px, py, nx, ny, tw2 = sinf(mt * 0.06f + k * 2.3f);
            perim(k, 28, 19.0f, &px, &py, &nx, &ny);
            if (tw2 < 0) tw2 = 0;
            rect(px - 1.0f, py - 1.0f, px + 1.0f, py + 1.0f, CA(215, 225, 255, 0x28 + (int)(0x50 * tw2)));
        }
    } else if (stage == 1) {
        float ph = fmodf((float)mt, 480.0f);
        discN(TCX, TCY, 92.0f, CA(150, 175, 255, 0x05), 28);           /* brilho da lua */
        discN(TCX, TCY, 70.0f, CA(170, 190, 255, 0x06), 28);
        discN(TCX, TCY, 50.0f, CA(190, 205, 255, 0x08), 28);
        moonCrescent(TCX, TCY, 36.0f, 0x44, 236, 236, 214);
        moonCrescent(TCX, TCY, 36.0f, 0x14, 255, 255, 240);
        for (k = 0; k < 40; k++) {                                     /* estrelas piscando */
            float sx = TX0 + 10 + fmodf(k * 137.5f, 508.0f), sy = TY0 + 8 + fmodf(k * 71.3f, 248.0f);
            float tw2 = sinf(mt * 0.05f + k * 1.9f);
            if (tw2 < 0) tw2 = 0;
            disc(sx, sy, (k % 5 == 0) ? 1.6f : 1.1f, CA(205, 220, 255, 0x10 + (int)(0x58 * tw2)));
            if (k % 7 == 0 && tw2 > 0.5f) {                            /* brilho em cruz nas maiores */
                line(sx - 3.5f, sy, sx + 3.5f, sy, CA(205, 220, 255, 0x30));
                line(sx, sy - 3.5f, sx, sy + 3.5f, CA(205, 220, 255, 0x30));
            }
        }
        for (k = 0; k < 3; k++) {                                      /* nuvens passando devagar */
            float cx0 = TX0 - 70.0f + fmodf(mt * (0.18f + k * 0.07f) + k * 230.0f, W + 140.0f);
            float cy0 = TY0 + 50.0f + k * 70.0f;
            discN(cx0, cy0, 16.0f, CA(120, 135, 190, 0x0a), 12);
            discN(cx0 + 18.0f, cy0 - 5.0f, 20.0f, CA(120, 135, 190, 0x0a), 12);
            discN(cx0 + 40.0f, cy0, 15.0f, CA(120, 135, 190, 0x0a), 12);
        }
        if (ph < 45.0f) {                                              /* estrela cadente */
            float u = ph / 45.0f, sx = TX0 + 60.0f + u * 220.0f, sy = TY0 + 18.0f + u * 90.0f;
            int a = (int)(0x70 * (1.0f - u));
            glowFade(sx - 46.0f, sy - 20.0f, sx, sy, 0, a, 215, 225, 255);
            disc(sx, sy, 1.8f, CA(255, 255, 255, a));
        }
    } else {
        for (k = 0; k < 6; k++) {
            float pulse = 0.5f + 0.5f * sinf(mt * 0.08f + k * 1.1f);
            discN(PX[k], PY[k], PR[k] + 7.0f, CA(150, 175, 255, 0x0c + (int)(0x08 * pulse)), 12);
            ring(PX[k], PY[k], PR[k] + 4.5f, CA(175, 192, 255, 0x78));
        }
        line(HEADX, TY0, HEADX, TY1, CA(170, 190, 255, 0x2c));
    }
}


/* ---------- mesa HALLOWEEN (style 11): abobora, morcegos, fantasma, aranha, teias e luzes laranja/verde ---------- */
static void batShape(float x, float y, float sc, float fl, int a)
{
    float w = 13.0f * sc, h = (3.0f + 7.0f * fl) * sc;           /* fl: -1..1 (asa batendo) */
    u64 c = CA(12, 5, 20, a);
    tri(x, y - 2.0f * sc, x - w, y - h, x - w * 0.45f, y + 3.0f * sc, c);
    tri(x, y - 2.0f * sc, x + w, y - h, x + w * 0.45f, y + 3.0f * sc, c);
    discN(x, y + 0.5f * sc, 3.2f * sc, c, 8);
    tri(x - 2.4f * sc, y - 2.0f * sc, x - 1.2f * sc, y - 6.0f * sc, x, y - 2.0f * sc, c);
    tri(x + 2.4f * sc, y - 2.0f * sc, x + 1.2f * sc, y - 6.0f * sc, x, y - 2.0f * sc, c);
}

static void pumpkinJ(float x, float y, float r, float flick)
{
    u64 og = COL(246, 128, 18), od = COL(214, 90, 8), ink = COL(46, 14, 4);
    discN(x, y, r * 2.0f, CA(255, 120, 20, (int)(0x14 * flick)), 14);       /* brilho da vela */
    discN(x - r * 0.5f, y, r * 0.85f, od, 12);
    discN(x + r * 0.5f, y, r * 0.85f, od, 12);
    discN(x, y, r * 0.92f, og, 12);
    rect(x - r * 0.13f, y - r * 1.2f, x + r * 0.13f, y - r * 0.8f, COL(44, 96, 24));
    tri(x - r * 0.55f, y - r * 0.05f, x - r * 0.15f, y - r * 0.05f, x - r * 0.35f, y - r * 0.5f, ink);
    tri(x + r * 0.15f, y - r * 0.05f, x + r * 0.55f, y - r * 0.05f, x + r * 0.35f, y - r * 0.5f, ink);
    tri(x - r * 0.55f, y + r * 0.25f, x + r * 0.55f, y + r * 0.25f, x, y + r * 0.62f, ink);
    tri(x - r * 0.2f, y + r * 0.25f, x + r * 0.05f, y + r * 0.25f, x - r * 0.08f, y + r * 0.1f, og);
}

static void webCorner(float x, float y, float dx, float dy, float len, int a)
{
    int k, j;
    for (k = 0; k < 4; k++) {
        float an = k * 0.5236f;
        line(x, y, x + dx * len * cosf(an), y + dy * len * sinf(an), CA(225, 225, 240, a));
    }
    for (j = 1; j <= 3; j++)
        for (k = 0; k < 3; k++) {
            float r = len * j / 3.0f, a0 = k * 0.5236f, a1 = (k + 1) * 0.5236f, m = r * 0.93f, am = (a0 + a1) * 0.5f;
            line(x + dx * r * cosf(a0), y + dy * r * sinf(a0), x + dx * m * cosf(am), y + dy * m * sinf(am), CA(225, 225, 240, a));
            line(x + dx * m * cosf(am), y + dy * m * sinf(am), x + dx * r * cosf(a1), y + dy * r * sinf(a1), CA(225, 225, 240, a));
        }
}

static void tableDecoHalloween(int stage, int mt)
{
    int k;
    float W = TX1 - TX0;
    if (stage == 0) {
        outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, COL(255, 130, 20));
        outlineRect(TX0 - 21.5f, TY0 - 21.5f, TX1 + 21.5f, TY1 + 21.5f, CA(120, 255, 70, 0x50));
        for (k = 0; k < 30; k++) {                                   /* luzes laranja e verdes piscando */
            float px, py, nx, ny, pu = 0.5f + 0.5f * sinf(mt * 0.1f + k * 0.9f);
            perim(k, 30, 19.0f, &px, &py, &nx, &ny);
            if (k & 1) { discN(px, py, 4.5f, CA(255, 130, 20, 0x14), 8);  rect(px - 1.5f, py - 1.5f, px + 1.5f, py + 1.5f, CA(255, 170, 50, 0x40 + (int)(0x40 * pu))); }
            else       { discN(px, py, 4.5f, CA(110, 255, 70, 0x14), 8);  rect(px - 1.5f, py - 1.5f, px + 1.5f, py + 1.5f, CA(140, 255, 100, 0x40 + (int)(0x40 * pu))); }
        }
        for (k = 0; k < 4; k++)                                      /* aboboras nos cantos */
            pumpkinJ((k & 1) ? TX1 + 22.0f : TX0 - 22.0f, (k & 2) ? TY1 + 22.0f : TY0 - 22.0f, 7.5f, 0.7f + 0.3f * sinf(mt * 0.13f + k * 1.9f));
    } else if (stage == 1) {
        float ph = fmodf((float)mt, 600.0f);
        discN(TCX, TCY, 64.0f, CA(255, 150, 30, 0x06), 28);            /* lua alaranjada enorme */
        discN(TCX, TCY, 44.0f, CA(255, 170, 50, 0x0a), 28);
        discN(TCX, TCY, 30.0f, CA(255, 190, 80, 0x10), 24);
        for (k = 0; k < 5; k++) {                                      /* neblina passando */
            float fx = TX0 - 60.0f + fmodf(mt * (0.25f + k * 0.07f) + k * 170.0f, W + 120.0f), fy = TY0 + 30.0f + k * 52.0f;
            discN(fx, fy, 34.0f, CA(190, 160, 240, 0x07), 14);
            discN(fx + 30.0f, fy + 6.0f, 26.0f, CA(190, 160, 240, 0x07), 14);
        }
        webCorner(TX0, TY0,  1.0f,  1.0f, 52.0f, 0x34);
        webCorner(TX1, TY0, -1.0f,  1.0f, 52.0f, 0x34);
        webCorner(TX0, TY1,  1.0f, -1.0f, 52.0f, 0x34);
        webCorner(TX1, TY1, -1.0f, -1.0f, 52.0f, 0x34);
        {                                                              /* aranha descendo da tabela */
            float sx = TX1 - 120.0f, len = 26.0f + 24.0f * (0.5f + 0.5f * sinf(mt * 0.03f)), sy = TY0 + len;
            line(sx, TY0, sx, sy, CA(235, 235, 245, 0x60));
            for (k = -1; k <= 1; k += 2) {
                line(sx, sy, sx + k * 9.0f, sy - 5.0f, CA(30, 14, 40, 0x90)); line(sx + k * 9.0f, sy - 5.0f, sx + k * 12.0f, sy + 2.0f, CA(30, 14, 40, 0x90));
                line(sx, sy, sx + k * 8.0f, sy + 1.0f, CA(30, 14, 40, 0x90)); line(sx + k * 8.0f, sy + 1.0f, sx + k * 10.0f, sy + 7.0f, CA(30, 14, 40, 0x90));
            }
            discN(sx, sy, 4.6f, COL(24, 10, 32), 10);
            discN(sx - 1.6f, sy - 1.2f, 0.9f, COL(255, 60, 60), 6); discN(sx + 1.6f, sy - 1.2f, 0.9f, COL(255, 60, 60), 6);
        }
        {                                                              /* fantasma flutuando */
            float gx = TX0 + 60.0f + fmodf(mt * 0.22f, W - 120.0f), gy = TCY + 22.0f * sinf(mt * 0.035f), wv = sinf(mt * 0.2f);
            u64 gc = CA(236, 240, 255, 0x1e);
            discN(gx, gy - 8.0f, 12.0f, gc, 14);
            rect(gx - 12.0f, gy - 8.0f, gx + 12.0f, gy + 10.0f, gc);
            for (k = 0; k < 3; k++)
                tri(gx - 12.0f + k * 8.0f, gy + 10.0f, gx - 4.0f + k * 8.0f, gy + 10.0f, gx - 8.0f + k * 8.0f + wv * 2.0f, gy + 16.0f, gc);
            discN(gx - 4.5f, gy - 8.0f, 2.2f, CA(20, 16, 40, 0x70), 8); discN(gx + 4.5f, gy - 8.0f, 2.2f, CA(20, 16, 40, 0x70), 8);
            discN(gx, gy - 2.0f, 2.4f, CA(20, 16, 40, 0x60), 8);
        }
        for (k = 0; k < 3; k++) {                                      /* morcegos */
            float bx = TX0 - 30.0f + fmodf(mt * (0.7f + k * 0.35f) + k * 190.0f, W + 60.0f);
            float by = TY0 + 36.0f + k * 78.0f + 14.0f * sinf(mt * 0.05f + k * 2.0f);
            batShape(bx, by, 1.0f, sinf(mt * 0.4f + k), 0xa0);
        }
        if (ph < 90.0f) {                                              /* morcego grande cruzando a lua */
            float u = ph / 90.0f;
            batShape(TX0 + u * W, TCY - 40.0f + 20.0f * sinf(u * 6.0f), 1.7f, sinf(mt * 0.45f), 0x90);
        }
        for (k = 0; k < 20; k++) {                                     /* pontinhos de luz (vagalumes) */
            float fx = TX0 + 8.0f + fmodf(k * 137.5f, 512.0f), fy = TY0 + 8.0f + fmodf(k * 71.3f, 248.0f) + 4.0f * sinf(mt * 0.05f + k);
            float tw2 = sinf(mt * 0.06f + k * 1.7f);
            if (tw2 < 0) tw2 = 0;
            disc(fx, fy, 1.2f, (k & 1) ? CA(150, 255, 110, 0x10 + (int)(0x50 * tw2)) : CA(255, 190, 80, 0x10 + (int)(0x50 * tw2)));
        }
    } else {
        for (k = 0; k < 6; k++) {                                      /* cacapas com brilho verde de pocao */
            float pulse = 0.5f + 0.5f * sinf(mt * 0.09f + k * 1.2f);
            discN(PX[k], PY[k], PR[k] + 8.0f, CA(110, 255, 70, 0x0e + (int)(0x0a * pulse)), 12);
            ring(PX[k], PY[k], PR[k] + 4.5f, CA(255, 130, 20, 0x90));
            ring(PX[k], PY[k], PR[k] + 6.2f + pulse * 1.6f, CA(130, 255, 90, 0x50));
        }
        line(HEADX, TY0, HEADX, TY1, CA(255, 140, 30, 0x30));
    }
}

/* ---------- mesa VAMPIRO (style 12): velas, espinhos goticos, lua palida, morcegos e sangue escorrendo ---------- */
static void candleV(float x, float y, float fl)
{
    discN(x, y - 6.0f, 13.0f, CA(255, 170, 60, 0x0c + (int)(0x08 * fl)), 12);
    rect(x - 2.6f, y - 2.0f, x + 2.6f, y + 8.0f, COL(240, 232, 210));
    rect(x - 2.6f, y - 2.0f, x - 1.0f, y + 8.0f, COL(255, 250, 235));
    tri(x - 2.2f, y - 2.0f, x + 2.2f, y - 2.0f, x + fl * 0.8f, y - 8.0f - fl * 2.0f, CA(255, 190, 60, 0xb0));
    discN(x, y - 3.5f, 1.6f, CA(255, 250, 200, 0xc0), 6);
}

static void tableDecoVampire(int stage, int mt)
{
    int k;
    float W = TX1 - TX0, H = TY1 - TY0;
    if (stage == 0) {
        outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, COL(150, 16, 36));
        outlineRect(TX0 - 21.5f, TY0 - 21.5f, TX1 + 21.5f, TY1 + 21.5f, CA(200, 200, 215, 0x50));
        for (k = 0; k < 14; k++) {                                   /* espinhos gotico */
            float x = TX0 + 22.0f + k * ((W - 44.0f) / 13.0f);
            tri(x - 4.0f, TY0 - 22.0f, x + 4.0f, TY0 - 22.0f, x, TY0 - 29.0f, CA(190, 190, 205, 0x90));
            tri(x - 4.0f, TY1 + 22.0f, x + 4.0f, TY1 + 22.0f, x, TY1 + 29.0f, CA(190, 190, 205, 0x90));
        }
        for (k = 0; k < 4; k++)                                      /* velas nos cantos */
            candleV((k & 1) ? TX1 + 21.0f : TX0 - 21.0f, ((k & 2) ? TY1 + 21.0f : TY0 - 21.0f) - 2.0f, sinf(mt * 0.2f + k * 1.7f));
    } else if (stage == 1) {
        discN(TCX, TCY, 74.0f, CA(235, 228, 245, 0x05), 28);         /* lua palida */
        discN(TCX, TCY, 54.0f, CA(235, 228, 245, 0x08), 28);
        discN(TCX, TCY, 38.0f, CA(235, 228, 245, 0x0e), 24);
        ring(TCX, TCY, 38.0f, CA(235, 228, 245, 0x20));
        discN(TCX - 11.0f, TCY - 8.0f, 6.0f, CA(180, 170, 200, 0x10), 10);
        discN(TCX + 12.0f, TCY + 10.0f, 4.0f, CA(180, 170, 200, 0x10), 10);
        for (k = 0; k < 4; k++) {                                    /* nevoa baixa */
            float fx = TX0 - 60.0f + fmodf(mt * (0.22f + k * 0.06f) + k * 190.0f, W + 120.0f), fy = TY1 - 30.0f - k * 14.0f;
            discN(fx, fy, 30.0f, CA(200, 150, 200, 0x07), 14);
            discN(fx + 32.0f, fy + 5.0f, 24.0f, CA(200, 150, 200, 0x07), 14);
        }
        for (k = 0; k < 2; k++)                                      /* morcegos */
            batShape(TX0 - 30.0f + fmodf(mt * (0.8f + k * 0.4f) + k * 260.0f, W + 60.0f), TY0 + 50.0f + k * 110.0f + 12.0f * sinf(mt * 0.05f + k * 2.0f), 1.1f, sinf(mt * 0.4f + k), 0xa0);
        for (k = 0; k < 6; k++) {                                    /* sangue escorrendo da tabela */
            float x = TX0 + 40.0f + k * ((W - 80.0f) / 5.0f), y = TY0 + fmodf(mt * 0.6f + k * 41.0f, H * 0.85f);
            line(x, TY0, x, y - 6.0f, CA(150, 8, 24, 0x50));
            tri(x - 2.0f, y - 1.0f, x + 2.0f, y - 1.0f, x, y - 7.0f, CA(190, 10, 30, 0x90));
            discN(x, y, 2.1f, CA(190, 10, 30, 0x90), 8);
        }
    } else {
        for (k = 0; k < 6; k++) {
            float pulse = 0.5f + 0.5f * sinf(mt * 0.08f + k * 1.3f);
            discN(PX[k], PY[k], PR[k] + 8.0f, CA(230, 20, 50, 0x0e + (int)(0x0a * pulse)), 12);
            ring(PX[k], PY[k], PR[k] + 4.5f, CA(235, 30, 60, 0x90));
            ring(PX[k], PY[k], PR[k] + 6.2f + pulse * 1.4f, CA(200, 200, 215, 0x40));
        }
        line(HEADX, TY0, HEADX, TY1, CA(230, 30, 60, 0x30));
    }
}

/* ---------- mesa NATAL (style 13): pisca-pisca, bolas de Natal, neve, estrelas e o trenó do Papai Noel ---------- */
static void sleighX(float x, float y, int mt)
{
    int r;
    float bn = sinf(mt * 0.3f);
    quad(x, y, x + 26.0f, y, x + 22.0f, y + 10.0f, x + 3.0f, y + 10.0f, CA(200, 30, 40, 0xb0));
    line(x - 2.0f, y + 14.0f, x + 30.0f, y + 14.0f, CA(255, 214, 80, 0xb0));
    line(x + 3.0f, y + 10.0f, x + 3.0f, y + 14.0f, CA(255, 214, 80, 0xb0)); line(x + 22.0f, y + 10.0f, x + 22.0f, y + 14.0f, CA(255, 214, 80, 0xb0));
    discN(x + 10.0f, y - 3.5f, 3.4f, CA(240, 190, 150, 0xc0), 8);
    tri(x + 6.0f, y - 5.5f, x + 14.0f, y - 5.5f, x + 8.0f, y - 12.0f, CA(210, 30, 40, 0xc0));
    for (r = 0; r < 2; r++) {
        float rx = x + 42.0f + r * 26.0f, ry = y + 5.0f + bn * 1.6f * (r ? -1.0f : 1.0f);
        line(x + 26.0f, y + 4.0f, rx - 4.0f, ry, CA(255, 214, 80, 0x70));
        discN(rx + 4.0f, ry, 5.0f, CA(124, 78, 42, 0xc0), 8);
        discN(rx + 11.0f, ry - 4.0f, 3.0f, CA(124, 78, 42, 0xc0), 8);
        line(rx + 11.0f, ry - 6.0f, rx + 8.0f, ry - 12.0f, CA(220, 200, 160, 0xb0)); line(rx + 12.0f, ry - 6.0f, rx + 15.0f, ry - 12.0f, CA(220, 200, 160, 0xb0));
        line(rx, ry + 4.0f, rx - 2.0f, ry + 9.0f + bn, CA(90, 56, 30, 0xb0)); line(rx + 8.0f, ry + 4.0f, rx + 10.0f, ry + 9.0f - bn, CA(90, 56, 30, 0xb0));
        if (r == 1) { discN(rx + 14.0f, ry - 3.0f, 1.6f, CA(255, 40, 40, 0xe0), 6); discN(rx + 14.0f, ry - 3.0f, 5.0f, CA(255, 40, 40, 0x18), 8); }
    }
    for (r = 0; r < 8; r++) disc(x - 4.0f - r * 6.0f, y + 10.0f + sinf(mt * 0.2f + r) * 3.0f, 1.6f - r * 0.15f, CA(255, 240, 180, 0x70 - r * 8));
}

static void tableDecoXmas(int stage, int mt)
{
    int k;
    float W = TX1 - TX0, H = TY1 - TY0;
    if (stage == 0) {
        outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, COL(240, 240, 248));
        outlineRect(TX0 - 21.5f, TY0 - 21.5f, TX1 + 21.5f, TY1 + 21.5f, CA(255, 214, 80, 0x80));
        for (k = 0; k < 40; k++) {                                   /* pisca-pisca colorido */
            float px, py, nx, ny;
            int ph = (k + mt / 14) % 4, r = 255, gg = 60, bb = 60;
            if (ph == 1) { r = 70; gg = 240; bb = 100; } else if (ph == 2) { r = 255; gg = 225; bb = 80; } else if (ph == 3) { r = 90; gg = 170; bb = 255; }
            perim(k, 40, 19.0f, &px, &py, &nx, &ny);
            discN(px, py, 4.0f, CA(r, gg, bb, 0x14), 8);
            rect(px - 1.5f, py - 1.5f, px + 1.5f, py + 1.5f, CA(r, gg, bb, ((k + mt / 14) & 1) ? 0xb0 : 0x60));
        }
        for (k = 0; k < 4; k++) {                                    /* bolas de Natal nos cantos */
            float x = (k & 1) ? TX1 + 21.0f : TX0 - 21.0f, y = ((k & 2) ? TY1 + 21.0f : TY0 - 21.0f) + 1.0f;
            discN(x, y, 7.2f, (k & 1) ? COL(214, 30, 44) : COL(30, 150, 70), 12);
            discN(x - 2.2f, y - 2.4f, 2.2f, CA(255, 255, 255, 0x90), 6);
            rect(x - 2.0f, y - 9.6f, x + 2.0f, y - 7.0f, COL(255, 214, 80));
        }
    } else if (stage == 1) {
        float ph = fmodf((float)mt, 900.0f);
        for (k = 0; k < 16; k++) {                                   /* estrelas */
            float sx = TX0 + 10.0f + fmodf(k * 131.7f, 508.0f), sy = TY0 + 8.0f + fmodf(k * 67.3f, 248.0f), tw2 = sinf(mt * 0.06f + k * 1.9f);
            if (tw2 < 0) tw2 = 0;
            disc(sx, sy, 1.2f, CA(255, 245, 190, 0x10 + (int)(0x50 * tw2)));
        }
        for (k = 0; k < 3; k++) {                                    /* flocos grandes girando */
            float fx = TX0 + 90.0f + k * 180.0f, fy = TY0 + 60.0f + (k & 1) * 120.0f, a = mt * 0.02f + k, q;
            for (q = 0; q < 3; q++) {
                float aa = a + q * 1.0472f;
                line(fx - cosf(aa) * 9.0f, fy - sinf(aa) * 9.0f, fx + cosf(aa) * 9.0f, fy + sinf(aa) * 9.0f, CA(235, 248, 255, 0x2c));
            }
        }
        for (k = 0; k < 46; k++) {                                   /* neve caindo */
            float sx = TX0 + fmodf(k * 47.3f + 10.0f * sinf(mt * 0.03f + k), W), sy = TY0 + fmodf(mt * (0.35f + (k % 4) * 0.18f) + k * 31.0f, H);
            disc(sx, sy, (k % 5 == 0) ? 1.8f : 1.2f, CA(255, 255, 255, 0x50 + (k % 3) * 0x10));
        }
        if (ph < 280.0f) {                                           /* trenó do Papai Noel cruzando */
            float u = ph / 280.0f;
            sleighX(TX0 - 80.0f + u * (W + 160.0f), TY0 + 48.0f + 18.0f * sinf(u * 8.0f), mt);
        }
    } else {
        for (k = 0; k < 6; k++) {
            float pulse = 0.5f + 0.5f * sinf(mt * 0.09f + k);
            discN(PX[k], PY[k], PR[k] + 8.0f, CA(255, 255, 255, 0x0c + (int)(0x08 * pulse)), 12);
            ring(PX[k], PY[k], PR[k] + 4.5f, (k & 1) ? CA(70, 240, 100, 0x90) : CA(255, 70, 70, 0x90));
            ring(PX[k], PY[k], PR[k] + 6.2f + pulse * 1.4f, CA(255, 255, 255, 0x40));
        }
        line(HEADX, TY0, HEADX, TY1, CA(255, 255, 255, 0x30));
    }
}

/* ---------- mesa HACK (style 14): grade, varredura, pacotes de dados, falhas e mira nas cacapas ---------- */
static void tableDecoHack(int stage, int mt)
{
    int k, q;
    float H = TY1 - TY0;
    if (stage == 0) {
        outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, COL(0, 220, 200));
        outlineRect(TX0 - 21.5f, TY0 - 21.5f, TX1 + 21.5f, TY1 + 21.5f, CA(255, 40, 190, 0x70));
        for (k = 0; k < 6; k++)                                      /* pacotes de dados correndo em volta */
            for (q = 0; q < 5; q++) {
                float px, py, nx, ny;
                int idx = ((mt / 2 + k * 40 - q * 2) % 240 + 240) % 240;
                perim(idx, 240, 18.5f, &px, &py, &nx, &ny);
                rect(px - 2.0f, py - 2.0f, px + 2.0f, py + 2.0f, (k & 1) ? CA(255, 40, 190, 0xa0 - q * 0x1c) : CA(0, 255, 220, 0xa0 - q * 0x1c));
            }
        for (k = 0; k < 4; k++) {                                    /* cantoneiras [ ] */
            float x = (k & 1) ? TX1 + 25.0f : TX0 - 25.0f, y = (k & 2) ? TY1 + 25.0f : TY0 - 25.0f, dx = (k & 1) ? -1.0f : 1.0f, dy = (k & 2) ? -1.0f : 1.0f;
            line(x, y, x + dx * 12.0f, y, COL(0, 255, 220)); line(x, y, x, y + dy * 12.0f, COL(0, 255, 220));
        }
    } else if (stage == 1) {
        float sy = TY0 + fmodf(mt * 1.6f, H);
        for (k = 1; k < 12; k++) line(TX0 + k * 44.0f, TY0, TX0 + k * 44.0f, TY1, CA(0, 220, 200, 0x0c));
        for (k = 1; k < 6; k++)  line(TX0, TY0 + k * 44.0f, TX1, TY0 + k * 44.0f, CA(0, 220, 200, 0x0c));
        rect(TX0, sy, TX1, sy + 10.0f > TY1 ? TY1 : sy + 10.0f, CA(0, 255, 220, 0x0c));
        line(TX0, sy, TX1, sy, CA(0, 255, 220, 0x28));
        for (k = 0; k < 12; k++)                                     /* chuva de bits */
            for (q = 0; q < 6; q++) {
                float x = TX0 + 20.0f + k * 44.0f, y = TY0 + fmodf(mt * (1.0f + (k % 3) * 0.6f) + k * 37.0f - q * 9.0f + 540.0f, H + 54.0f) - 27.0f;
                if (y < TY0 || y > TY1 - 6.0f) continue;
                rect(x - 1.5f, y, x + 1.5f, y + 6.0f, (k & 1) ? CA(255, 40, 190, 0x58 - q * 0x0c) : CA(0, 255, 220, 0x58 - q * 0x0c));
            }
        if ((mt % 150) < 7)                                          /* falha (glitch) */
            for (k = 0; k < 3; k++) {
                float y = TY0 + fmodf(k * 83.0f + mt * 5.0f, H - 6.0f);
                rect(TX0 + k * 14.0f, y, TX1 - 30.0f + k * 12.0f, y + 4.0f, CA(255, 40, 190, 0x22));
            }
        text(TCX - 44.0f, TCY - 14.0f, 0.9f, CA(0, 255, 220, ((mt / 30) & 1) ? 0x1a : 0x0e), "HACK");
    } else {
        for (k = 0; k < 6; k++) {
            float pulse = 0.5f + 0.5f * sinf(mt * 0.1f + k);
            ring(PX[k], PY[k], PR[k] + 4.5f, CA(0, 255, 220, 0x90));
            ring(PX[k], PY[k], PR[k] + 7.0f + pulse * 2.0f, CA(255, 40, 190, 0x58));
            line(PX[k] - PR[k] - 10.0f, PY[k], PX[k] - PR[k] - 3.0f, PY[k], CA(0, 255, 220, 0x80)); line(PX[k] + PR[k] + 3.0f, PY[k], PX[k] + PR[k] + 10.0f, PY[k], CA(0, 255, 220, 0x80));
            line(PX[k], PY[k] - PR[k] - 10.0f, PX[k], PY[k] - PR[k] - 3.0f, CA(0, 255, 220, 0x80)); line(PX[k], PY[k] + PR[k] + 3.0f, PX[k], PY[k] + PR[k] + 10.0f, CA(0, 255, 220, 0x80));
        }
        line(HEADX, TY0, HEADX, TY1, CA(0, 255, 220, 0x30));
    }
}

/* ---------- mesa CHAPOLIN (style 15): feltro vermelho, moldura amarela, coracoes e estrelas ---------- */
static void heartS(float x, float y, float r, u64 c)
{
    discN(x - r * 0.5f, y - r * 0.25f, r * 0.55f, c, 10);
    discN(x + r * 0.5f, y - r * 0.25f, r * 0.55f, c, 10);
    tri(x - r * 1.02f, y - r * 0.05f, x + r * 1.02f, y - r * 0.05f, x, y + r * 1.05f, c);
}

static void tableDecoChapolin(int stage, int mt)
{
    int k;
    float W = TX1 - TX0, H = TY1 - TY0;
    if (stage == 0) {
        outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, COL(214, 36, 40));
        outlineRect(TX0 - 21.5f, TY0 - 21.5f, TX1 + 21.5f, TY1 + 21.5f, CA(255, 255, 255, 0x60));
        for (k = 0; k < 44; k++) {                                   /* faixas vermelhas e amarelas na moldura */
            float px, py, nx, ny;
            perim(k, 44, 19.0f, &px, &py, &nx, &ny);
            rect(px - 2.2f, py - 2.2f, px + 2.2f, py + 2.2f, ((k + mt / 20) & 1) ? COL(214, 36, 40) : COL(255, 230, 90));
        }
        for (k = 0; k < 4; k++) {                                    /* coracoes nos cantos */
            float x = (k & 1) ? TX1 + 21.0f : TX0 - 21.0f, y = (k & 2) ? TY1 + 21.0f : TY0 - 21.0f, pu = 1.0f + 0.12f * sinf(mt * 0.15f + k);
            heartS(x, y, 8.5f * pu, COL(120, 14, 20));
            heartS(x, y, 7.0f * pu, COL(255, 214, 40));
        }
    } else if (stage == 1) {
        heartS(TCX, TCY, 62.0f, CA(255, 214, 40, 0x10));             /* coracao grande do peito */
        for (k = 0; k < 18; k++) {                                   /* estrelas */
            float sx = TX0 + 10.0f + fmodf(k * 131.7f, 508.0f), sy = TY0 + 8.0f + fmodf(k * 67.3f, 248.0f), tw2 = sinf(mt * 0.07f + k * 1.9f);
            if (tw2 < 0) tw2 = 0;
            disc(sx, sy, 1.3f, CA(255, 240, 150, 0x10 + (int)(0x50 * tw2)));
        }
        for (k = 0; k < 10; k++) {                                   /* coracoes subindo */
            float hx = TX0 + 30.0f + k * ((W - 60.0f) / 9.0f) + 8.0f * sinf(mt * 0.04f + k * 1.3f);
            float hy = TY1 - fmodf(mt * (0.4f + (k % 3) * 0.15f) + k * 43.0f, H);
            heartS(hx, hy, 4.0f, CA(255, 214, 40, 0x58));
        }
        for (k = 0; k < 2; k++) {                                    /* antenas saltitantes */
            float ax = TX0 + 120.0f + k * 280.0f, bn = 14.0f * fabsf(sinf(mt * 0.07f + k * 1.5f));
            line(ax, TY1, ax, TY1 - 20.0f - bn, CA(40, 20, 20, 0x70));
            discN(ax, TY1 - 24.0f - bn, 5.0f, CA(255, 214, 40, 0xa0), 10);
            discN(ax - 1.4f, TY1 - 25.6f - bn, 1.5f, CA(255, 255, 255, 0xa0), 6);
        }
    } else {
        for (k = 0; k < 6; k++) {
            float pulse = 0.5f + 0.5f * sinf(mt * 0.1f + k);
            discN(PX[k], PY[k], PR[k] + 8.0f, CA(255, 214, 40, 0x0e + (int)(0x0a * pulse)), 12);
            ring(PX[k], PY[k], PR[k] + 4.5f, CA(255, 214, 40, 0x90));
            ring(PX[k], PY[k], PR[k] + 6.2f + pulse * 1.4f, CA(255, 255, 255, 0x40));
        }
        line(HEADX, TY0, HEADX, TY1, CA(255, 214, 40, 0x38));
    }
}

static void tableDecoTime(int stage, int mt)
{
    int k;
    if (stage == 0) {
        outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, COL(255, 214, 90));
        outlineRect(TX0 - 21.5f, TY0 - 21.5f, TX1 + 21.5f, TY1 + 21.5f, CA(120, 200, 255, 0x60));
        for (k = 0; k < 48; k++) {                                   /* marcas de relogio na moldura; uma luz corre como o ponteiro */
            float px, py, nx, ny;
            u64 c = (k == (mt / 10) % 48) ? COL(255, 255, 255) : (((k & 3) == 0) ? COL(255, 214, 90) : CA(120, 200, 255, 0x90));
            perim(k, 48, 19.0f, &px, &py, &nx, &ny);
            rect(px - 2.0f, py - 2.0f, px + 2.0f, py + 2.0f, c);
        }
        for (k = 0; k < 4; k++) {                                    /* mini relogios nos cantos */
            float x = (k & 1) ? TX1 + 21.0f : TX0 - 21.0f, y = (k & 2) ? TY1 + 21.0f : TY0 - 21.0f, a = mt * 0.05f + k * 1.3f;
            discN(x, y, 8.0f, COL(190, 146, 40), 12);
            discN(x, y, 6.2f, COL(240, 244, 255), 12);
            line(x, y, x + cosf(a) * 5.0f, y + sinf(a) * 5.0f, COL(20, 26, 70));
            line(x, y, x + cosf(a * 0.083f) * 3.2f, y + sinf(a * 0.083f) * 3.2f, COL(20, 26, 70));
        }
    } else if (stage == 1) {
        float am = mt * 0.03f;
        ring(TCX, TCY, 66.0f, CA(255, 214, 90, 0x2c));               /* mostrador gigante no feltro */
        ring(TCX, TCY, 60.0f, CA(120, 200, 255, 0x24));
        for (k = 0; k < 12; k++) {
            float an = k * 0.5236f;
            line(TCX + cosf(an) * 52.0f, TCY + sinf(an) * 52.0f, TCX + cosf(an) * 62.0f, TCY + sinf(an) * 62.0f, CA(255, 214, 90, 0x3c));
        }
        line(TCX, TCY, TCX + cosf(am) * 50.0f, TCY + sinf(am) * 50.0f, CA(120, 200, 255, 0x48));
        line(TCX, TCY, TCX + cosf(am / 12.0f) * 32.0f, TCY + sinf(am / 12.0f) * 32.0f, CA(255, 214, 90, 0x48));
        discN(TCX, TCY, 3.0f, CA(255, 214, 90, 0x58), 8);
        for (k = 0; k < 18; k++) {                                   /* brilhos de poeira do tempo */
            float sx = TX0 + 10.0f + fmodf(k * 131.7f, 508.0f), sy = TY0 + 8.0f + fmodf(k * 67.3f, 248.0f), tw2 = sinf(mt * 0.07f + k * 1.9f);
            if (tw2 < 0) tw2 = 0;
            disc(sx, sy, 1.3f, CA(190, 225, 255, 0x10 + (int)(0x50 * tw2)));
        }
    } else {
        for (k = 0; k < 6; k++) {
            float pulse = 0.5f + 0.5f * sinf(mt * 0.1f + k);
            discN(PX[k], PY[k], PR[k] + 8.0f, CA(120, 200, 255, 0x0e + (int)(0x0a * pulse)), 12);
            ring(PX[k], PY[k], PR[k] + 4.5f, CA(255, 214, 90, 0x90));
            ring(PX[k], PY[k], PR[k] + 6.2f + pulse * 1.4f, CA(120, 200, 255, 0x40));
        }
        line(HEADX, TY0, HEADX, TY1, CA(255, 214, 90, 0x38));
    }
}

/* stage 0: moldura (antes do feltro) | 1: feltro (antes das tabelas) | 2: por cima das cacapas */
/* ---------- mesa GRINCH (style 17): moldura verde e vermelha, coracao que cresce 3 tamanhos, fumaca verde e presentes roubados ---------- */
static void heartPt(float a, float sc, float *x, float *y)
{
    float sn = sinf(a);
    *x = TCX + 16.0f * sn * sn * sn * sc;
    *y = TCY - (13.0f * cosf(a) - 5.0f * cosf(2.0f * a) - 2.0f * cosf(3.0f * a) - cosf(4.0f * a)) * sc;
}

static void tableDecoGrinch(int stage, int mt)
{
    int k;
    float W = TX1 - TX0, H = TY1 - TY0;
    if (stage == 0) {
        outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, COL(214, 36, 48));
        outlineRect(TX0 - 21.5f, TY0 - 21.5f, TX1 + 21.5f, TY1 + 21.5f, CA(120, 220, 70, 0x90));
        for (k = 0; k < 40; k++) {                                   /* luzes piscando: verde, vermelho e branco */
            float px, py, nx, ny;
            int ph = (k + mt / 12) % 3;
            perim(k, 40, 19.0f, &px, &py, &nx, &ny);
            rect(px - 1.5f, py - 1.5f, px + 1.5f, py + 1.5f,
                 ph == 0 ? CA(120, 230, 70, 0xb0) : (ph == 1 ? CA(230, 40, 50, 0xb0) : CA(255, 255, 255, 0x90)));
        }
        for (k = 0; k < 4; k++) {                                    /* carinha do Grinch nos cantos */
            float x = (k & 1) ? TX1 + 21.0f : TX0 - 21.0f, y = (k & 2) ? TY1 + 21.0f : TY0 - 21.0f;
            discN(x, y, 8.0f, COL(88, 170, 52), 12);
            discN(x - 3.0f, y - 1.5f, 2.4f, COL(255, 230, 60), 8);
            discN(x + 3.0f, y - 1.5f, 2.4f, COL(255, 230, 60), 8);
            rect(x - 3.4f, y - 3.0f, x - 2.6f, y, COL(34, 22, 22));
            rect(x + 2.6f, y - 3.0f, x + 3.4f, y, COL(34, 22, 22));
            line(x - 4.0f, y + 3.4f, x, y + 4.4f, COL(34, 22, 22));
            line(x, y + 4.4f, x + 4.0f, y + 3.4f, COL(34, 22, 22));
        }
    } else if (stage == 1) {
        float hr = 18.0f + 9.0f * fabsf(sinf(mt * 0.025f));          /* o coracao cresce, cresce, cresce... */
        for (k = 0; k < 28; k++) {
            float ax0, ay0, ax1, ay1;
            heartPt(k * 6.2831853f / 28.0f, hr / 16.0f, &ax0, &ay0);
            heartPt((k + 1) * 6.2831853f / 28.0f, hr / 16.0f, &ax1, &ay1);
            line(ax0, ay0, ax1, ay1, CA(214, 36, 48, 0x58));
        }
        ring(TCX, TCY, hr * 1.5f, CA(255, 230, 70, 0x1c));
        for (k = 0; k < 16; k++) {                                   /* fumaca verde subindo */
            float sx = TX0 + fmodf(k * 61.7f + 8.0f * sinf(mt * 0.03f + k), W), sy = TY1 - fmodf(mt * (0.25f + (k % 4) * 0.1f) + k * 29.0f, H);
            discN(sx, sy, 3.0f + (k % 3), CA(110, 220, 70, 0x10), 10);
        }
        for (k = 0; k < 36; k++) {                                   /* neve caindo */
            float sx = TX0 + fmodf(k * 47.3f + 10.0f * sinf(mt * 0.03f + k), W), sy = TY0 + fmodf(mt * (0.35f + (k % 4) * 0.18f) + k * 31.0f, H);
            disc(sx, sy, (k % 5 == 0) ? 1.8f : 1.2f, CA(235, 255, 235, 0x4c + (k % 3) * 0x10));
        }
        for (k = 0; k < 3; k++) {                                    /* presentes roubados flutuando */
            float gx = TX0 + fmodf(mt * (0.18f + k * 0.05f) + k * 190.0f, W), gy = TY0 + 50.0f + k * 80.0f + 6.0f * sinf(mt * 0.04f + k * 2.0f);
            rect(gx - 5.0f, gy - 5.0f, gx + 5.0f, gy + 5.0f, (k & 1) ? CA(230, 40, 50, 0x48) : CA(255, 214, 80, 0x48));
            line(gx, gy - 5.0f, gx, gy + 5.0f, CA(255, 255, 255, 0x60));
            line(gx - 5.0f, gy, gx + 5.0f, gy, CA(255, 255, 255, 0x60));
        }
    } else {
        for (k = 0; k < 6; k++) {
            float pulse = 0.5f + 0.5f * sinf(mt * 0.09f + k);
            discN(PX[k], PY[k], PR[k] + 8.0f, CA(110, 220, 70, 0x0c + (int)(0x08 * pulse)), 12);
            ring(PX[k], PY[k], PR[k] + 4.5f, (k & 1) ? CA(120, 230, 70, 0x90) : CA(230, 40, 50, 0x90));
            ring(PX[k], PY[k], PR[k] + 6.2f + pulse * 1.4f, CA(255, 230, 70, 0x40));
        }
        line(HEADX, TY0, HEADX, TY1, CA(120, 230, 70, 0x30));
    }
}

/* ---------- mesa ABISMO (style 18): fundo do mar, ondas de luz, bolhas, peixes, corais e redemoinhos nas cacapas ---------- */
static void tableDecoAbyss(int stage, int mt)
{
    int k, j;
    float W = TX1 - TX0, H = TY1 - TY0;
    if (stage == 0) {
        outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, COL(40, 170, 205));
        outlineRect(TX0 - 21.5f, TY0 - 21.5f, TX1 + 21.5f, TY1 + 21.5f, CA(150, 235, 255, 0x70));
        for (k = 0; k < 44; k++) {                                   /* agua correndo na moldura: pontinhos em onda */
            float px, py, nx, ny, wv = sinf(mt * 0.1f - k * 0.7f);
            perim(k, 44, 18.5f + 1.6f * wv, &px, &py, &nx, &ny);
            rect(px - 1.4f, py - 1.4f, px + 1.4f, py + 1.4f, CA(150, 235, 255, 0x50 + (int)(0x40 * (0.5f + 0.5f * wv))));
        }
        for (k = 0; k < 4; k++) {                                    /* corais e conchas nos cantos */
            float x = (k & 1) ? TX1 + 21.0f : TX0 - 21.0f, y = (k & 2) ? TY1 + 21.0f : TY0 - 21.0f, sw = 1.5f * sinf(mt * 0.06f + k);
            for (j = -1; j <= 1; j++)
                tri(x + j * 3.0f - 2.0f, y + 4.0f, x + j * 3.0f + 2.0f, y + 4.0f, x + j * 6.0f + sw, y - 7.0f - (j == 0 ? 3.0f : 0.0f),
                    j == 0 ? COL(255, 120, 110) : COL(230, 84, 96));
            discN(x, y + 4.0f, 4.0f, COL(250, 190, 200), 8);
            discN(x, y + 4.0f, 1.6f, COL(255, 235, 240), 6);
        }
    } else if (stage == 1) {
        rect(TX0, TY0, TX1, TY1, CA(10, 70, 150, 0x10));                           /* tom de fundo do mar */
        for (k = 0; k < 4; k++) {                                                  /* raios de luz atravessando a agua */
            float x0 = TX0 + fmodf(k * 150.0f + mt * 0.25f + 40.0f * sinf(mt * 0.02f + k), W + 40.0f) - 20.0f, x1 = x0 + 26.0f;
            if (x0 < TX0) x0 = TX0;
            if (x1 > TX1) x1 = TX1;
            if (x1 > x0) rect(x0, TY0, x1, TY1, CA(170, 235, 255, 0x0a));
        }
        for (k = 0; k < 5; k++) {                                                  /* ondas de luz ondulando no feltro */
            float yb = TY0 + 30.0f + k * 50.0f;
            for (j = 0; j < 22; j++) {
                float xa = TX0 + j * (W / 22.0f), xb = xa + W / 22.0f;
                float ya = yb + 5.0f * sinf(mt * 0.05f + j * 0.7f + k * 1.3f), yc = yb + 5.0f * sinf(mt * 0.05f + (j + 1) * 0.7f + k * 1.3f);
                line(xa, ya, xb, yc, CA(190, 240, 255, 0x16));
            }
        }
        for (k = 0; k < 24; k++) {                                                 /* bolhas subindo */
            float sx = TX0 + fmodf(k * 53.1f + 8.0f * sinf(mt * 0.04f + k), W), sy = TY1 - fmodf(mt * (0.3f + (k % 4) * 0.12f) + k * 37.0f, H);
            float br = 1.4f + (k % 3) * 0.8f;
            ringN(sx, sy, br, 0.7f, 8, CA(205, 245, 255, 0x58));
            disc(sx - br * 0.35f, sy - br * 0.35f, 0.5f, CA(255, 255, 255, 0x70));
        }
        for (k = 0; k < 3; k++) {                                                  /* peixes passando */
            int dir = (k & 1) ? -1 : 1;
            float u = fmodf(mt * (0.45f + k * 0.17f) + k * 190.0f, W - 40.0f);
            float fx = dir > 0 ? TX0 + 20.0f + u : TX1 - 20.0f - u, fy = TY0 + 42.0f + k * 80.0f + 7.0f * sinf(mt * 0.05f + k * 2.0f);
            u64 fc = k == 0 ? CA(255, 170, 60, 0x50) : (k == 1 ? CA(120, 230, 255, 0x50) : CA(255, 120, 170, 0x50));
            discN(fx, fy, 4.4f, fc, 10);
            discN(fx + dir * 3.0f, fy, 3.2f, fc, 8);
            tri(fx - dir * 3.0f, fy, fx - dir * 10.0f, fy - 4.5f + 1.5f * sinf(mt * 0.3f + k), fx - dir * 10.0f, fy + 4.5f, fc);
            disc(fx + dir * 4.2f, fy - 1.0f, 0.8f, CA(20, 30, 50, 0x80));
        }
    } else {
        for (k = 0; k < 6; k++) {                                                  /* cacapas: redemoinhos e ondas */
            float pulse = 0.5f + 0.5f * sinf(mt * 0.09f + k), a = mt * 0.07f + k;
            discN(PX[k], PY[k], PR[k] + 8.0f, CA(40, 150, 255, 0x0c + (int)(0x08 * pulse)), 12);
            ring(PX[k], PY[k], PR[k] + 4.5f, CA(130, 235, 255, 0x90));
            for (j = 0; j < 2; j++) {
                float rr = fmodf(mt * 0.3f + j * 6.0f + k * 2.0f, 12.0f);
                ringN(PX[k], PY[k], PR[k] + 3.0f + rr, 0.9f, 20, CA(190, 245, 255, 0x50 - (int)(rr * 4.0f)));
            }
            for (j = 0; j < 3; j++) {
                float aa = a + j * 2.094f;
                disc(PX[k] + cosf(aa) * (PR[k] + 6.0f), PY[k] + sinf(aa) * (PR[k] + 6.0f), 1.3f, CA(210, 248, 255, 0xa0));
            }
        }
        line(HEADX, TY0, HEADX, TY1, CA(130, 235, 255, 0x28));
    }
}

/* ---------- mesa CEMITERIO (style 19): moldura de pedra com musgo, grade de ferro, tumulos, corvos, lua e nevoa ---------- */
static int farFromPocket(float x, float y, float d)
{
    int k;
    for (k = 0; k < 6; k++) { float dx = x - PX[k], dy = y - PY[k]; if (dx * dx + dy * dy < d * d) return 0; }
    return 1;
}

/* tumulo: type 0 arredondado com cruzinha, 1 cruz de pedra, 2 quadrado rachado e torto */
static void tombstone(float x, float y, float sc, int al, int type)
{
    u64 st = CA(130, 140, 134, al), sd = CA(84, 92, 88, al), dk = CA(34, 40, 38, al);
    if (type == 1) {
        rect(x - 2.2f * sc, y - 11.0f * sc, x + 2.2f * sc, y + 8.0f * sc, st);
        rect(x - 7.0f * sc, y - 6.0f * sc, x + 7.0f * sc, y - 2.6f * sc, st);
        rect(x + 0.6f * sc, y - 11.0f * sc, x + 2.2f * sc, y + 8.0f * sc, sd);
    } else if (type == 2) {
        quad(x - 6.0f * sc, y - 8.0f * sc, x + 5.0f * sc, y - 9.0f * sc, x + 6.0f * sc, y + 8.0f * sc, x - 6.0f * sc, y + 8.0f * sc, st);
        quad(x + 1.0f * sc, y - 8.5f * sc, x + 5.0f * sc, y - 9.0f * sc, x + 6.0f * sc, y + 8.0f * sc, x + 1.0f * sc, y + 8.0f * sc, sd);
        line(x - 1.0f * sc, y - 8.0f * sc, x + 1.0f * sc, y - 2.0f * sc, dk);
        line(x + 1.0f * sc, y - 2.0f * sc, x - 2.0f * sc, y + 3.0f * sc, dk);
    } else {
        rect(x - 5.5f * sc, y - 4.0f * sc, x + 5.5f * sc, y + 8.0f * sc, st);
        discN(x, y - 4.0f * sc, 5.5f * sc, st, 12);
        rect(x + 1.5f * sc, y - 4.0f * sc, x + 5.5f * sc, y + 8.0f * sc, sd);
        rect(x - 0.7f * sc, y - 7.5f * sc, x + 0.7f * sc, y + 1.0f * sc, dk);
        rect(x - 2.6f * sc, y - 4.8f * sc, x + 2.6f * sc, y - 3.4f * sc, dk);
    }
    rect(x - 8.0f * sc, y + 8.0f * sc, x + 8.0f * sc, y + 10.0f * sc, sd);
    discN(x - 3.0f * sc, y + 7.0f * sc, 2.4f * sc, CA(70, 120, 60, al * 3 / 4), 8);      /* musgo */
}

/* corvo pousado (dir = +1 olha para a direita) */
static void crowPerch(float x, float y, float sc, int dir, int mt, int k)
{
    float bob = (((mt / 40) + k) % 6 == 0) ? 1.2f * sc : 0.0f;                           /* de vez em quando bica */
    u64 bk = COL(16, 16, 22), bl = COL(52, 56, 76);
    tri(x - dir * 5.0f * sc, y - 2.0f * sc, x - dir * 13.0f * sc, y + 3.0f * sc, x - dir * 6.0f * sc, y + 3.5f * sc, bk);
    discN(x, y, 5.5f * sc, bk, 12);
    discN(x - dir * 0.8f * sc, y - 1.5f * sc, 3.2f * sc, bl, 10);
    discN(x + dir * 5.0f * sc, y - 4.0f * sc + bob, 3.0f * sc, bk, 10);
    tri(x + dir * 7.6f * sc, y - 4.8f * sc + bob, x + dir * 7.6f * sc, y - 2.6f * sc + bob, x + dir * 11.5f * sc, y - 3.4f * sc + bob, COL(150, 150, 160));
    discN(x + dir * 5.8f * sc, y - 4.8f * sc + bob, 0.9f * sc, COL(235, 60, 60), 6);
    line(x - 1.5f * sc, y + 5.0f * sc, x - 1.5f * sc, y + 8.0f * sc, bk);
    line(x + 1.5f * sc, y + 5.0f * sc, x + 1.5f * sc, y + 8.0f * sc, bk);
}

/* corvo voando (fl = -1..1 bate as asas) */
static void crowFly(float x, float y, float sc, int dir, float fl, int al)
{
    u64 bk = CA(10, 10, 16, al);
    float wy = 6.0f * sc * fl;
    tri(x, y - 1.5f * sc, x, y + 1.5f * sc, x - 10.0f * sc, y - wy, bk);
    tri(x, y - 1.5f * sc, x, y + 1.5f * sc, x + 10.0f * sc, y - wy, bk);
    discN(x, y, 3.0f * sc, bk, 10);
    discN(x + dir * 3.6f * sc, y - 0.8f * sc, 1.9f * sc, bk, 8);
    tri(x + dir * 5.0f * sc, y - 1.4f * sc, x + dir * 5.0f * sc, y - 0.2f * sc, x + dir * 8.0f * sc, y - 0.6f * sc, CA(150, 150, 160, al));
    tri(x - dir * 2.0f * sc, y - 1.0f * sc, x - dir * 2.0f * sc, y + 1.0f * sc, x - dir * 7.0f * sc, y + 1.0f * sc, bk);
}

/* COVA do Coveiro: buraco no meio da mesa (a = 1 normal, menor = previa na mira) */
static void drawGraveHole(float a)
{
    int al = (int)(0x80 * a), k;
    discN(TCX, TCY, GRAVE_R + 5.0f, CA(70, 48, 28, al * 3 / 4), 24);
    discN(TCX, TCY, GRAVE_R + 1.0f, CA(40, 28, 16, al), 24);
    discN(TCX, TCY, GRAVE_R - 2.0f, CA(2, 2, 4, al), 24);
    ringN(TCX, TCY, GRAVE_R + 3.0f + 1.2f * sinf(menuT * 0.2f), 1.6f, 28, CA(150, 255, 170, al / 2));
    for (k = 0; k < 8; k++)
        disc(TCX + cosf(k * 0.7854f + 0.3f) * (GRAVE_R + 7.0f), TCY + sinf(k * 0.7854f + 0.3f) * (GRAVE_R + 7.0f), 2.4f, CA(96, 66, 38, al));
}

static void tableDecoGrave(int stage, int mt)
{
    int k;
    float W = TX1 - TX0, H = TY1 - TY0, tp = tabPock();
    if (stage == 0) {
        /* moldura de pedra: lajes, rachaduras e musgo */
        rect(TX0 - 25, TY0 - 25, TX1 + 25, TY1 + 25, COL(56, 60, 60));
        for (k = 0; k < 6 + (int)(W / 22.0f); k++) {
            float x = TX0 - 25 + k * 22.0f;
            if (x > TX1 + 25) break;
            line(x, TY0 - 25, x, TY0 - 12, COL(30, 34, 34));
            line(x + 11.0f, TY1 + 12, x + 11.0f, TY1 + 25, COL(30, 34, 34));
        }
        for (k = 0; k < 14; k++) {
            float y = TY0 - 25 + k * 22.0f;
            if (y > TY1 + 25) break;
            line(TX0 - 25, y, TX0 - 12, y, COL(30, 34, 34));
            line(TX1 + 12, y + 11.0f, TX1 + 25, y + 11.0f, COL(30, 34, 34));
        }
        line(TX0 - 25, TY0 - 25, TX1 + 25, TY0 - 25, COL(96, 104, 102));
        line(TX0 - 25, TY0 - 25, TX0 - 25, TY1 + 25, COL(96, 104, 102));
        for (k = 0; k < 30; k++) {                                   /* musgo */
            float px, py, nx, ny;
            perim(k, 30, 14.0f + (float)((k * 7) % 9), &px, &py, &nx, &ny);
            discN(px, py, 2.4f + (k % 3), CA(70, 126, 58, 0x58), 8);
        }
        for (k = 0; k < 8; k++) {                                    /* rachaduras */
            float px, py, nx, ny;
            perim(k * 4 + 1, 32, 18.0f, &px, &py, &nx, &ny);
            line(px, py, px + 5.0f, py + 6.0f, COL(24, 28, 28));
            line(px + 5.0f, py + 6.0f, px + 2.0f, py + 12.0f, COL(24, 28, 28));
        }
        rect(TX0 - 12, TY0 - 12, TX1 + 12, TY1 + 12, COL(16, 20, 18));      /* sulco */
        outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, CA(120, 230, 150, 0x50));
        /* tumulos na moldura, longe das cacapas */
        tombstone(TX0 + 99.0f, TY0 - 19.0f, 0.9f, 0x80, 0);
        tombstone(TX0 + 165.0f, TY0 - 19.0f, 0.9f, 0x80, 1);
        tombstone(TX1 - 165.0f, TY0 - 19.0f, 0.9f, 0x80, 2);
        tombstone(TX1 - 99.0f, TY0 - 19.0f, 0.9f, 0x80, 0);
        tombstone(TX0 + 99.0f, TY1 + 19.0f, 0.9f, 0x80, 2);
        tombstone(TX0 + 165.0f, TY1 + 19.0f, 0.9f, 0x80, 0);
        tombstone(TX1 - 165.0f, TY1 + 19.0f, 0.9f, 0x80, 1);
        tombstone(TX1 - 99.0f, TY1 + 19.0f, 0.9f, 0x80, 2);
        tombstone(TX0 - 19.0f, TY0 + 99.0f, 0.9f, 0x80, 1);
        tombstone(TX1 + 19.0f, TY0 + 165.0f, 0.9f, 0x80, 0);
        /* grade de ferro com pontas de lanca (4 lados, pulando as cacapas) */
        for (k = 0; k < 24; k++) {
            float x = TX0 - 10.0f + k * ((W + 20.0f) / 23.0f);
            if (farFromPocket(x, TY0 - 29.0f, 30.0f)) {
                rect(x - 0.8f, TY0 - 33.0f, x + 0.8f, TY0 - 26.0f, COL(30, 34, 38));
                tri(x - 2.6f, TY0 - 33.0f, x + 2.6f, TY0 - 33.0f, x, TY0 - 39.0f, COL(58, 64, 70));
            }
            if (farFromPocket(x, TY1 + 29.0f, 30.0f)) {
                rect(x - 0.8f, TY1 + 26.0f, x + 0.8f, TY1 + 33.0f, COL(30, 34, 38));
                tri(x - 2.6f, TY1 + 33.0f, x + 2.6f, TY1 + 33.0f, x, TY1 + 39.0f, COL(58, 64, 70));
            }
        }
        for (k = 0; k < 11; k++) {
            float y = TY0 + k * (H / 10.0f);
            if (farFromPocket(TX0 - 29.0f, y, 30.0f)) {
                rect(TX0 - 33.0f, y - 0.8f, TX0 - 26.0f, y + 0.8f, COL(30, 34, 38));
                tri(TX0 - 33.0f, y - 2.6f, TX0 - 33.0f, y + 2.6f, TX0 - 39.0f, y, COL(58, 64, 70));
            }
            if (farFromPocket(TX1 + 29.0f, y, 30.0f)) {
                rect(TX1 + 26.0f, y - 0.8f, TX1 + 33.0f, y + 0.8f, COL(30, 34, 38));
                tri(TX1 + 33.0f, y - 2.6f, TX1 + 33.0f, y + 2.6f, TX1 + 39.0f, y, COL(58, 64, 70));
            }
        }
        line(TX0 + 24.0f, TY0 - 28.0f, TX1 - 24.0f, TY0 - 28.0f, COL(40, 44, 48));      /* travessas */
        line(TX0 + 24.0f, TY1 + 28.0f, TX1 - 24.0f, TY1 + 28.0f, COL(40, 44, 48));
        /* corvos pousados na grade (de vez em quando bicam) */
        crowPerch(TX0 + 70.0f, TY0 - 38.0f, 0.95f, 1, mt, 0);
        crowPerch(TX1 - 120.0f, TY0 - 38.0f, 0.95f, -1, mt, 2);
        crowPerch(TCX + 40.0f, TY0 - 38.0f, 0.85f, 1, mt, 4);
        crowPerch(TX0 + 130.0f, TY1 + 38.0f, 0.95f, -1, mt, 1);
        crowPerch(TX1 - 80.0f, TY1 + 38.0f, 0.95f, 1, mt, 3);
    } else if (stage == 1) {
        discN(TX1 - 74.0f, TY0 + 52.0f, 46.0f, CA(215, 235, 205, 0x05), 30);         /* lua pálida com brilho */
        discN(TX1 - 74.0f, TY0 + 52.0f, 32.0f, CA(215, 235, 205, 0x06), 26);
        moonCrescent(TX1 - 74.0f, TY0 + 52.0f, 24.0f, 0x22, 225, 240, 215);
        tombstone(TX0 + 28.0f, TY1 - 24.0f, 1.5f, 0x1c, 0);                            /* tumulos apagados nos cantos do feltro */
        tombstone(TX0 + 56.0f, TY1 - 20.0f, 1.2f, 0x1a, 1);
        tombstone(TX1 - 30.0f, TY1 - 24.0f, 1.5f, 0x1c, 2);
        tombstone(TX0 + 30.0f, TY0 + 26.0f, 1.2f, 0x18, 2);
        for (k = 0; k < 34; k++) {                                   /* grama morta no chao */
            float gx = TX0 + 6.0f + k * ((W - 12.0f) / 33.0f);
            tri(gx - 1.6f, TY1, gx + 1.6f, TY1, gx + (k & 1 ? 2.5f : -2.5f), TY1 - 6.0f - (float)(k % 4), CA(70, 110, 60, 0x40));
        }
        for (k = 0; k < 4; k++) {                                    /* nevoa baixa */
            float fx = TX0 - 60.0f + fmodf(mt * (0.2f + k * 0.05f) + k * 190.0f, W + 120.0f), fy = TY1 - 26.0f - k * 16.0f;
            discN(fx, fy, 30.0f, CA(170, 210, 190, 0x08), 14);
            discN(fx + 32.0f, fy + 5.0f, 24.0f, CA(170, 210, 190, 0x08), 14);
        }
        for (k = 0; k < 8; k++) {                                    /* fogo-fatuo subindo */
            float wx = TX0 + fmodf(k * 83.1f + 12.0f * sinf(mt * 0.03f + k), W), wy = TY1 - fmodf(mt * (0.25f + (k % 3) * 0.1f) + k * 37.0f, H), tw2 = 0.5f + 0.5f * sinf(mt * 0.1f + k);
            discN(wx, wy, 4.5f, CA(150, 255, 170, 0x08 + (int)(0x08 * tw2)), 10);
            disc(wx, wy, 1.5f, CA(190, 255, 200, 0x40 + (int)(0x30 * tw2)));
        }
        for (k = 0; k < 3; k++) {                                    /* corvos cruzando o ceu */
            float u = fmodf(mt * (0.7f + k * 0.25f) + k * 210.0f, W + 80.0f);
            int dir = (k & 1) ? -1 : 1;
            float cxp = dir > 0 ? TX0 - 40.0f + u : TX1 + 40.0f - u;
            crowFly(cxp, TY0 + 40.0f + k * 70.0f + 10.0f * sinf(mt * 0.03f + k * 2.0f), 0.9f, dir, sinf(mt * 0.28f + k * 1.7f), 0x70);
        }
    } else {
        for (k = 0; k < 6; k++) {
            float pulse = 0.5f + 0.5f * sinf(mt * 0.09f + k * 1.3f);
            discN(PX[k], PY[k], (PR[k] + 8.0f) * tp, CA(120, 255, 160, 0x0c + (int)(0x08 * pulse)), 14);
            ring(PX[k], PY[k], (PR[k] + 4.5f) * tp, CA(150, 255, 170, 0x90));
            ring(PX[k], PY[k], (PR[k] + 6.2f) * tp + pulse * 1.4f, CA(200, 210, 200, 0x40));
        }
        line(HEADX, TY0, HEADX, TY1, CA(150, 255, 170, 0x28));
    }
}

/* ---------- mesa DELEGACIA (style 20): moldura azul-marinho com fita de isolamento, sirenes vermelha/azul, holofotes e luzes nas cacapas ---------- */
static void tableDecoPolice(int stage, int mt)
{
    int k;
    float W = TX1 - TX0, H = TY1 - TY0, tp = tabPock();
    if (stage == 0) {
        rect(TX0 - 25, TY0 - 25, TX1 + 25, TY1 + 25, COL(18, 26, 54));
        line(TX0 - 25, TY0 - 25, TX1 + 25, TY0 - 25, COL(60, 84, 150));
        line(TX0 - 25, TY0 - 25, TX0 - 25, TY1 + 25, COL(60, 84, 150));
        rect(TX0 - 23, TY0 - 23, TX1 + 23, TY0 - 15, COL(14, 14, 18));            /* fita de isolamento: base preta e listras amarelas */
        rect(TX0 - 23, TY1 + 15, TX1 + 23, TY1 + 23, COL(14, 14, 18));
        rect(TX0 - 23, TY0 - 15, TX0 - 15, TY1 + 15, COL(14, 14, 18));
        rect(TX1 + 15, TY0 - 15, TX1 + 23, TY1 + 15, COL(14, 14, 18));
        for (k = 0; k < (int)(W / 14.0f) + 2; k++) {
            float x = TX0 - 19.0f + k * 14.0f;
            if (x + 7.0f > TX1 + 23.0f) break;
            quad(x, TY0 - 23, x + 7.0f, TY0 - 23, x + 3.0f, TY0 - 15, x - 4.0f, TY0 - 15, COL(250, 200, 30));
            quad(x, TY1 + 15, x + 7.0f, TY1 + 15, x + 3.0f, TY1 + 23, x - 4.0f, TY1 + 23, COL(250, 200, 30));
        }
        for (k = 0; k < (int)(H / 14.0f) + 1; k++) {
            float y = TY0 - 11.0f + k * 14.0f;
            if (y + 7.0f > TY1 + 15.0f) break;
            quad(TX0 - 23, y, TX0 - 15, y, TX0 - 19, y + 7.0f, TX0 - 23, y + 7.0f, COL(250, 200, 30));
            quad(TX1 + 15, y, TX1 + 23, y, TX1 + 23, y + 7.0f, TX1 + 19, y + 7.0f, COL(250, 200, 30));
        }
        rect(TX0 - 12, TY0 - 12, TX1 + 12, TY1 + 12, COL(10, 14, 30));              /* sulco */
        outlineRect(TX0 - 13.0f, TY0 - 13.0f, TX1 + 13.0f, TY1 + 13.0f, CA(110, 150, 240, 0x80));
        for (k = 0; k < 4; k++) {                                                    /* sirenes nas tabelas, longe das cacapas */
            float lx = (k & 1) ? TX1 - 70.0f : TX0 + 70.0f, ly = (k & 2) ? TY1 + 19.0f : TY0 - 19.0f;
            int lit = ((mt / 10) + k) & 1;
            discN(lx, ly, 15.0f, lit ? CA(255, 60, 70, 0x14) : CA(80, 140, 255, 0x14), 16);
            discN(lx, ly, 6.5f, CA(10, 12, 24, 0xc0), 12);
            discN(lx, ly, 4.6f, lit ? COL(255, 60, 70) : COL(80, 140, 255), 12);
            discN(lx - 1.3f, ly - 1.5f, 1.5f, COL(255, 255, 255), 6);
        }
    } else if (stage == 1) {
        float s1 = 0.5f + 0.5f * sinf(mt * 0.02f), s2 = 0.5f + 0.5f * cosf(mt * 0.02f);
        float b1 = TX0 + W * (0.15f + 0.30f * s1), b2 = TX1 - W * (0.15f + 0.30f * s2);
        tri(TX0 + 70.0f, TY0, b1 - 50.0f, TY1, b1 + 50.0f, TY1, CA(255, 60, 70, 0x0a));    /* holofotes vermelho e azul cruzando o feltro */
        tri(TX1 - 70.0f, TY0, b2 - 50.0f, TY1, b2 + 50.0f, TY1, CA(80, 140, 255, 0x0a));
        ringN(TCX, TCY, 44.0f, 2.0f, 32, CA(255, 215, 80, 0x14));                    /* distintivo apagado no centro */
        ringN(TCX, TCY, 30.0f, 1.2f, 28, CA(255, 215, 80, 0x10));
        for (k = 0; k < 5; k++) {                                                    /* marcas da tabela de altura na lateral */
            float y = TY0 + 20.0f + k * 22.0f;
            line(TX0 + 4.0f, y, TX0 + 16.0f, y, CA(235, 235, 245, 0x20));
        }
    } else {
        for (k = 0; k < 6; k++) {
            int lit = ((mt / 10) + k) & 1;
            ring(PX[k], PY[k], (PR[k] + 4.5f) * tp, lit ? CA(255, 60, 70, 0x90) : CA(80, 140, 255, 0x90));
            ring(PX[k], PY[k], (PR[k] + 6.2f) * tp, CA(235, 235, 245, 0x40));
        }
    }
}

/* ---------- mesa POOL AZUL (style 21): feltro azul com luz no centro, madeira vermelha ACOLCHOADA (losangos), tabelas azuis com brilho, placas metalicas nos cantos, cacapas pretas com aro prateado ---------- */
static void tableDecoPool(int stage)
{
    int k;
    if (stage == 0) {
        float x, y;
        tcCush = COL(26, 112, 178); tcCushHi = COL(140, 214, 252); tcCushLo = COL(14, 68, 120);      /* tabelas azuis (mais claras que o padrao) */
        outlineRect(TX0 - 27.5f, TY0 - 27.5f, TX1 + 27.5f, TY1 + 27.5f, CA(255, 110, 110, 0x46));     /* brilho do verniz na borda */
        outlineRect(TX0 - 21.5f, TY0 - 21.5f, TX1 + 21.5f, TY1 + 21.5f, CA(255, 255, 255, 0x14));
        outlineRect(TX0 - 18.0f, TY0 - 18.0f, TX1 + 18.0f, TY1 + 18.0f, CA(40, 4, 10, 0x50));          /* sombra funda perto da borracha */
        /* acolchoado da madeira: losangos cruzados nas 4 faixas da moldura (como na mesa do 8 Ball Pool) */
        for (x = TX0 - 25.0f; x < TX1 + 25.0f; x += 9.0f) {
            float x2 = x + 13.0f;
            line(x, TY0 - 25.0f, x2, TY0 - 12.0f, CA(60, 4, 14, 0x4c));
            line(x2, TY0 - 25.0f, x, TY0 - 12.0f, CA(60, 4, 14, 0x4c));
            line(x, TY1 + 12.0f, x2, TY1 + 25.0f, CA(60, 4, 14, 0x4c));
            line(x2, TY1 + 12.0f, x, TY1 + 25.0f, CA(60, 4, 14, 0x4c));
            disc(x + 6.5f, TY0 - 18.5f, 0.9f, CA(255, 120, 130, 0x40));                                /* botoes do estofado */
            disc(x + 6.5f, TY1 + 18.5f, 0.9f, CA(255, 120, 130, 0x40));
        }
        for (y = TY0 - 25.0f; y < TY1 + 25.0f; y += 9.0f) {
            float y2 = y + 13.0f;
            line(TX0 - 25.0f, y, TX0 - 12.0f, y2, CA(60, 4, 14, 0x4c));
            line(TX0 - 12.0f, y, TX0 - 25.0f, y2, CA(60, 4, 14, 0x4c));
            line(TX1 + 12.0f, y, TX1 + 25.0f, y2, CA(60, 4, 14, 0x4c));
            line(TX1 + 25.0f, y, TX1 + 12.0f, y2, CA(60, 4, 14, 0x4c));
            disc(TX0 - 18.5f, y + 6.5f, 0.9f, CA(255, 120, 130, 0x40));
            disc(TX1 + 18.5f, y + 6.5f, 0.9f, CA(255, 120, 130, 0x40));
        }
        /* sem placas metalicas nos cantos: o buraco e igual ao das outras mesas (direto na madeira) */
    } else if (stage == 1) {
        for (k = 0; k < 7; k++)                                                                        /* luz de cima: centro mais claro */
            rect(TX0 + 70.0f + k * 24.0f, TY0 + 30.0f + k * 14.0f, TX1 - 70.0f - k * 24.0f, TY1 - 30.0f - k * 14.0f, CA(150, 225, 255, 0x07));
        for (k = 0; k < 4; k++)                                                                        /* borda do feltro mais escura */
            outlineRect(TX0 + k, TY0 + k, TX1 - k, TY1 - k, CA(6, 30, 62, 0x30 - k * 8));
    } else {
        float ce = PK_TIP, cm = PRC[1];                                                  /* mesmas aberturas visuais das tabelas (cev em drawTable) */
        u64 hi = CA(170, 230, 255, 0x5a);
        line(TX0 + ce, TY0 + 0.5f, TCX - cm, TY0 + 0.5f, hi);                                          /* brilho azul-claro no gume das tabelas */
        line(TCX + cm, TY0 + 0.5f, TX1 - ce, TY0 + 0.5f, hi);
        line(TX0 + ce, TY1 - 0.5f, TCX - cm, TY1 - 0.5f, hi);
        line(TCX + cm, TY1 - 0.5f, TX1 - ce, TY1 - 0.5f, hi);
        line(TX0 + 0.5f, TY0 + ce, TX0 + 0.5f, TY1 - ce, hi);
        line(TX1 - 0.5f, TY0 + ce, TX1 - 0.5f, TY1 - ce, hi);
        /* sem aro prateado nas cacapas (igual as outras mesas) */
        line(HEADX, TY0, HEADX, TY1, CA(200, 240, 255, 0x46));                                         /* linha da cabeceira bem visivel */
    }
}

static void star4(float x, float y, float r, u64 c);
/* MESA DA FINAL (PRETA OURO na final do torneio): luzes de ouro correndo na moldura, estrelas nos cantos, raios de sol girando,
   aneis que se expandem, brilhos subindo no feltro e cacapas douradas pulsando */
static void tableDecoFinal(int stage, int mt)
{
    int k;
    float t = mt * 0.02f;
    if (stage == 0) {
        const int N = 96;
        float W = TX1 - TX0 + 52, H = TY1 - TY0 + 52, L = 2 * (W + H);
        for (k = 0; k < N; k++) {                          /* luzes de ouro correndo em volta da mesa */
            float s = k * L / N, px, py, pulse;
            int a;
            if (s < W)              { px = TX0 - 26 + s;            py = TY0 - 26; }
            else if (s < W + H)     { px = TX1 + 26;                py = TY0 - 26 + (s - W); }
            else if (s < 2*W + H)   { px = TX1 + 26 - (s - W - H);  py = TY1 + 26; }
            else                    { px = TX0 - 26;                py = TY1 + 26 - (s - 2*W - H); }
            pulse = 0.5f + 0.5f * sinf(mt * 0.10f - k * 0.30f);
            a = 0x40 + (int)(0x90 * pulse);
            discN(px, py, 4.0f, CA(255, 200, 70, 0x18), 8);
            rect(px - 1.5f, py - 1.5f, px + 1.5f, py + 1.5f, CA(255, 225 + (int)(30 * pulse), 110, a));
        }
        for (k = 0; k < 4; k++) {                          /* estrelas grandes nos cantos */
            float cx = (k & 1) ? TX1 + 22 : TX0 - 22, cy = (k & 2) ? TY1 + 22 : TY0 - 22;
            float p = 0.5f + 0.5f * sinf(mt * 0.09f + k * 1.6f);
            star4(cx, cy, 7.0f + 5.0f * p, CA(255, 245, 170, 0xb0 + (int)(0x40 * p)));
        }
    } else if (stage == 1) {
        for (k = 0; k < 12; k++) {                         /* raios de sol girando devagar no centro */
            float a0 = t * 0.35f + k * 0.5235988f, a1 = a0 + 0.17f, rr = 118.0f;
            tri(TCX, TCY, TCX + cosf(a0) * rr, TCY + sinf(a0) * rr, TCX + cosf(a1) * rr, TCY + sinf(a1) * rr, CA(255, 215, 90, 0x0c));
        }
        for (k = 0; k < 3; k++) {                          /* aneis de ouro que se expandem e somem */
            float rr = fmodf(mt * 0.7f + k * 42.0f, 126.0f) + 6.0f;
            ringN(TCX, TCY, rr, 2.0f, 40, CA(255, 215, 90, 0x50 - (int)(0x40 * rr / 132.0f)));
        }
        star4(TCX, TCY, 16.0f + 4.0f * sinf(mt * 0.06f), CA(255, 235, 140, 0x28));
        for (k = 0; k < 36; k++) {                         /* brilhos dourados subindo e piscando */
            float sx = TX0 + 10.0f + fmodf(k * 137.5f, 484.0f);
            float sy = TY1 - 8.0f - fmodf(mt * 0.35f + k * 53.0f, (TY1 - TY0) - 16.0f);
            float tw2 = 0.5f + 0.5f * sinf(mt * 0.09f + k * 1.9f);
            star4(sx, sy, 1.5f + 2.5f * tw2, CA(255, 240, 160, 0x30 + (int)(0x70 * tw2)));
        }
    } else {
        for (k = 0; k < 6; k++) {                          /* cacapas douradas pulsando */
            float p = 0.5f + 0.5f * sinf(mt * 0.10f + k * 1.1f);
            discN(PX[k], PY[k], PR[k] + 9.0f, CA(255, 200, 70, 0x12), 14);
            ring(PX[k], PY[k], PR[k] + 6.0f + p * 2.5f, CA(255, 225, 110, 0x58));
        }
    }
}

static void tableDeco(int stage, const TableDef *T)
{
    int k;
    int mt = fxOn ? menuT : 0;                        /* efeitos desligados: mesa parada */
    float t = mt * 0.02f;

    if (perfLvl >= 3 && T->style >= 2 && T->style != 21 && !tourney) return;   /* jogo muito pesado: sem os enfeites animados da mesa */
    if (T->style == 1) {                                   /* PRETA OURO */
        u64 gold = COL(212,175,80), goldD = COL(150,118,48);
        if (stage == 0) {
            outlineRect(TX0 - 22, TY0 - 22, TX1 + 22, TY1 + 22, goldD);
            outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, gold);
            for (k = 0; k < 4; k++) {                      /* ornamentos nos cantos */
                float cx = (k & 1) ? TX1 + 22 : TX0 - 22, cy = (k & 2) ? TY1 + 22 : TY0 - 22;
                discN(cx, cy, 5.0f, goldD, 10);
                discN(cx, cy, 3.6f, COL(18,16,14), 10);
                discN(cx, cy, 1.8f, gold, 8);
            }
            for (k = 0; k < 4; k++) {                      /* perto das cacapas do meio */
                float cx = TCX + ((k & 1) ? 36.0f : -36.0f), cy = (k & 2) ? TY1 + 18.5f : TY0 - 18.5f;
                discN(cx, cy, 2.6f, gold, 8);
            }
        } else if (stage == 1) {
            u64 fl = CA(212,175,80,0x46), fl2 = CA(212,175,80,0x26);
            outlineRect(TX0 + 11, TY0 + 11, TX1 - 11, TY1 - 11, fl);
            ring(TCX, TCY, 30.0f, fl2); ring(TCX, TCY, 38.0f, fl2);
            line(TCX - 48, TCY, TCX - 22, TCY, fl2); line(TCX + 22, TCY, TCX + 48, TCY, fl2);
            line(TCX, TCY - 48, TCX, TCY - 22, fl2); line(TCX, TCY + 22, TCX, TCY + 48, fl2);
            ring(HEADX, TCY, 5.0f, fl); ring(FOOTX, TCY, 5.0f, fl);
        } else {
            for (k = 0; k < 6; k++) ring(PX[k], PY[k], PR[k] + 5.0f, gold);
            line(HEADX, TY0, HEADX, TY1, CA(212,175,80,0x38));
        }
    } else if (T->style == 2) {                            /* NEON animada */
        if (stage == 0) {
            const int N = 120;
            float W = TX1 - TX0 + 52, H = TY1 - TY0 + 52, L = 2 * (W + H);
            for (k = 0; k < N; k++) {                      /* luzes correndo em volta da mesa */
                float s = k * L / N, px, py, pulse;
                int a;
                if (s < W)              { px = TX0 - 26 + s;            py = TY0 - 26; }
                else if (s < W + H)     { px = TX1 + 26;                py = TY0 - 26 + (s - W); }
                else if (s < 2*W + H)   { px = TX1 + 26 - (s - W - H);  py = TY1 + 26; }
                else                    { px = TX0 - 26;                py = TY1 + 26 - (s - 2*W - H); }
                pulse = 0.5f + 0.5f * sinf(mt * 0.12f - k * 0.35f);
                a = 0x30 + (int)(0x50 * pulse);
                discN(px, py, 4.5f, hueCol(k / (float)N - mt * 0.006f, 0x18), 8);
                rect(px - 1.5f, py - 1.5f, px + 1.5f, py + 1.5f, hueCol(k / (float)N - mt * 0.006f, a));
            }
            outlineRect(TX0 - 15.5f, TY0 - 15.5f, TX1 + 15.5f, TY1 + 15.5f, hueCol(t * 0.3f, 0x78));
            outlineRect(TX0 - 21.5f, TY0 - 21.5f, TX1 + 21.5f, TY1 + 21.5f, hueCol(t * 0.3f + 0.5f, 0x40));
        } else if (stage == 1) {
            float rr = fmodf(mt * 0.8f, 125.0f) + 8.0f;
            for (k = 0; k < 3; k++) {                      /* faixas de luz subindo pelo feltro */
                float y0 = fmodf(mt * 0.9f + k * 88.0f, TY1 - TY0), y1 = y0 + 26.0f;
                if (y1 > TY1 - TY0) y1 = TY1 - TY0;
                rect(TX0, TY0 + y0, TX1, TY0 + y1, hueCol(t * 0.3f + k * 0.33f, 0x0e));
            }
            ringN(TCX, TCY, rr, 2.0f, 40, hueCol(t * 0.3f, 0x50 - (int)(0x40 * rr / 133.0f)));
            for (k = 0; k < 30; k++) {                     /* estrelinhas piscando */
                float sx = TX0 + 12 + fmodf(k * 137.5f, 504.0f), sy = TY0 + 10 + fmodf(k * 71.3f, 244.0f);
                float tw2 = sinf(mt * 0.07f + k * 1.9f);
                if (tw2 < 0) tw2 = 0;
                disc(sx, sy, 1.3f, CA(190, 230, 255, 0x10 + (int)(0x50 * tw2)));
            }
        } else {
            for (k = 0; k < 6; k++) {                      /* cacapas brilhando */
                float pulse = 0.5f + 0.5f * sinf(mt * 0.1f + k), h = k / 6.0f + mt * 0.006f;
                discN(PX[k], PY[k], PR[k] + 9.0f, hueCol(h, 0x10), 14);
                ring(PX[k], PY[k], PR[k] + 4.5f, hueCol(h, 0x80));
                ring(PX[k], PY[k], PR[k] + 6.0f + pulse * 2.0f, hueCol(h, 0x50));
            }
            line(HEADX, TY0, HEADX, TY1, hueCol(t * 0.3f, 0x50));
        }
    } else if (T->style == 10) {
        tableDecoNight(stage, mt);
    } else if (T->style == 11) {
        tableDecoHalloween(stage, mt);
    } else if (T->style == 12) {
        tableDecoVampire(stage, mt);
    } else if (T->style == 13) {
        tableDecoXmas(stage, mt);
    } else if (T->style == 14) {
        tableDecoHack(stage, mt);
    } else if (T->style == 15) {
        tableDecoChapolin(stage, mt);
    } else if (T->style == 16) {
        tableDecoTime(stage, mt);
    } else if (T->style == 17) {
        tableDecoGrinch(stage, mt);
    } else if (T->style == 18) {
        tableDecoAbyss(stage, mt);
    } else if (T->style == 19) {
        tableDecoGrave(stage, mt);
    } else if (T->style == 20) {
        tableDecoPolice(stage, mt);
    } else if (T->style == 21) {
        tableDecoPool(stage);
    } else if (T->style >= 3) {
        tableDecoFx(stage, T->style, mt);
    }
    if (T->style == 1 && tourney && tRound == tRounds - 1) tableDecoFinal(stage, mt);     /* final do torneio: efeitos extras na PRETA OURO */
}
/* ---------- previa da mesa (tela de configurar partida) ---------- */
static void pvBall(float x, float y, float r, const u8 *c)
{
    discN(x, y, r, shade(c, 0.55f, 0), 8);
    discN(x - r * 0.1f, y - r * 0.1f, r * 0.8f, shade(c, 1.0f, 0), 8);
    rect(x - r * 0.55f, y - r * 0.6f, x - r * 0.2f, y - r * 0.28f, COL(255,255,255));
}

/* efeitos em miniatura das mesas novas (previa da tela de configurar) */
static void previewFx(int style, float x0, float y0, float x1, float y1, float f, int mt)
{
    int i;
    float w = x1 - x0, h = y1 - y0;
    for (i = 0; i < 16; i++) {
        float px = x0 + w * i / 15.0f, s = 0.5f + 0.5f * sinf(mt * 0.2f + i * 1.7f), py;
        switch (style) {
        case 3:                                              /* fogo: chamas em cima e embaixo */
            tri(px - 1.6f, y0 - 2.0f, px + 1.6f, y0 - 2.0f, px, y0 - 4.0f - 3.0f * s, CA(255, 120, 30, 0x78));
            tri(px - 1.6f, y1 + 2.0f, px + 1.6f, y1 + 2.0f, px, y1 + 4.0f + 3.0f * s, CA(255, 120, 30, 0x78));
            break;
        case 4:                                              /* gelo: neve */
            py = y0 + fmodf(mt * 0.35f * (1 + i % 3) + i * 9.0f, h);
            rect(px - 1.0f, py - 1.0f, px + 1.0f, py + 1.0f, CA(255, 255, 255, 0x70));
            break;
        case 5:                                              /* galaxia: estrelas */
            rect(x0 + fmodf(i * 37.3f, w) - 0.7f, y0 + fmodf(i * 23.9f, h) - 0.7f,
                 x0 + fmodf(i * 37.3f, w) + 0.7f, y0 + fmodf(i * 23.9f, h) + 0.7f, CA(255, 255, 255, 0x20 + (int)(0x50 * s)));
            break;
        case 6:                                              /* matrix: gotas de codigo */
            py = y0 + fmodf(mt * 0.8f * (1 + i % 3) + i * 13.0f, h);
            rect(px - 1.0f, py - 4.0f, px + 1.0f, py, CA(60, 255, 100, 0x70));
            break;
        case 7:                                              /* vegas: lampadas */
            rect(px - 1.2f, y0 - f * 0.75f - 1.2f, px + 1.2f, y0 - f * 0.75f + 1.2f,
                 CA(255, 225, 100, (((i + mt / 7) % 3) == 0) ? 0x78 : 0x30));
            rect(px - 1.2f, y1 + f * 0.75f - 1.2f, px + 1.2f, y1 + f * 0.75f + 1.2f,
                 CA(255, 225, 100, (((i + mt / 7) % 3) == 0) ? 0x78 : 0x30));
            break;
        case 10:                                             /* noite lua: lua e estrelas */
            if (i == 0) moonCrescent((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, h * 0.30f, 0x48, 236, 236, 214);
            rect(x0 + fmodf(i * 41.3f, w) - 0.7f, y0 + fmodf(i * 19.9f, h) - 0.7f,
                 x0 + fmodf(i * 41.3f, w) + 0.7f, y0 + fmodf(i * 19.9f, h) + 0.7f, CA(210, 222, 255, 0x20 + (int)(0x50 * s)));
            break;
        case 11:                                             /* halloween: lua, morcegos e luzes */
            if (i == 0) discN((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, h * 0.30f, CA(255, 150, 30, 0x2a), 16);
            if (i < 3) batShape(x0 + fmodf(mt * 0.6f * (1.0f + i * 0.4f) + i * 60.0f, w), y0 + h * (0.22f + 0.26f * i), 0.5f, sinf(mt * 0.4f + i), 0xa0);
            rect(px - 1.2f, y0 - f * 0.75f - 1.2f, px + 1.2f, y0 - f * 0.75f + 1.2f, (i & 1) ? CA(255, 140, 20, 0x78) : CA(120, 255, 60, 0x78));
            rect(px - 1.2f, y1 + f * 0.75f - 1.2f, px + 1.2f, y1 + f * 0.75f + 1.2f, (i & 1) ? CA(120, 255, 60, 0x78) : CA(255, 140, 20, 0x78));
            break;
        case 12:                                             /* vampiro: lua, morcego e sangue */
            if (i == 0) discN((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, h * 0.30f, CA(235, 228, 245, 0x22), 16);
            if (i == 3) batShape(x0 + fmodf(mt * 0.7f, w), y0 + h * 0.3f, 0.5f, sinf(mt * 0.4f), 0xa0);
            if (i % 4 == 1) { float dy2 = y0 + fmodf(mt * 0.4f + i * 7.0f, h); rect(px - 0.8f, y0, px + 0.8f, dy2, CA(190, 10, 30, 0x70)); }
            break;
        case 13:                                             /* natal: neve e luzes coloridas */
            py = y0 + fmodf(mt * 0.35f * (1 + i % 3) + i * 9.0f, h);
            rect(px - 1.0f, py - 1.0f, px + 1.0f, py + 1.0f, CA(255, 255, 255, 0x70));
            { int ph2 = (i + mt / 10) % 3; rect(px - 1.2f, y0 - f * 0.75f - 1.2f, px + 1.2f, y0 - f * 0.75f + 1.2f, ph2 == 0 ? CA(255, 70, 70, 0x80) : (ph2 == 1 ? CA(70, 240, 100, 0x80) : CA(255, 225, 80, 0x80))); }
            break;
        case 15:                                             /* chapolin: coracoes subindo */
            py = y1 - fmodf(mt * 0.4f * (1 + i % 3) + i * 11.0f, h);
            rect(px - 1.2f, py - 1.2f, px + 1.2f, py + 1.2f, CA(255, 214, 40, 0x78));
            if (i == 0) discN((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, h * 0.28f, CA(255, 214, 40, 0x22), 16);
            rect(px - 1.2f, y0 - f * 0.75f - 1.2f, px + 1.2f, y0 - f * 0.75f + 1.2f, (i & 1) ? CA(255, 214, 40, 0x80) : CA(214, 36, 40, 0x80));
            break;
        case 16:                                             /* tempo: relogio e brilhos */
            if (i == 0) { float cx2 = (x0 + x1) * 0.5f, cy2 = (y0 + y1) * 0.5f, a2 = mt * 0.03f; ring(cx2, cy2, h * 0.30f, CA(255, 214, 90, 0x50)); line(cx2, cy2, cx2 + cosf(a2) * h * 0.26f, cy2 + sinf(a2) * h * 0.26f, CA(120, 200, 255, 0x78)); }
            rect(px - 1.2f, y0 - f * 0.75f - 1.2f, px + 1.2f, y0 - f * 0.75f + 1.2f, (i & 1) ? CA(255, 214, 90, 0x80) : CA(120, 200, 255, 0x80));
            break;
        case 17:                                             /* grinch: fumaca verde, luzes verde/vermelho e coracao */
            if (i % 4 == 0) discN(px, y1 - fmodf(mt * 0.4f * (1 + i % 3) + i * 9.0f, h), 2.0f, CA(110, 220, 70, 0x40), 8);
            rect(px - 1.2f, y0 - f * 0.75f - 1.2f, px + 1.2f, y0 - f * 0.75f + 1.2f, (i & 1) ? CA(120, 230, 70, 0x80) : CA(230, 40, 50, 0x80));
            if (i == 0) ring((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, h * (0.12f + 0.05f * s), CA(214, 36, 48, 0x78));
            break;
        case 18:                                             /* abismo: bolhas subindo, ondas e um peixe */
            py = y1 - fmodf(mt * 0.4f * (1 + i % 3) + i * 11.0f, h);
            rect(px - 1.0f, py - 1.0f, px + 1.0f, py + 1.0f, CA(190, 240, 255, 0x70));
            rect(px - 1.2f, y0 - f * 0.75f - 1.2f + 1.5f * sinf(mt * 0.15f + i), px + 1.2f, y0 - f * 0.75f + 1.2f + 1.5f * sinf(mt * 0.15f + i), CA(120, 230, 255, 0x80));
            if (i == 0) { float fx2 = x0 + fmodf(mt * 0.5f, w); discN(fx2, (y0 + y1) * 0.5f, 2.4f, CA(255, 170, 60, 0x80), 8); tri(fx2 - 2.0f, (y0 + y1) * 0.5f, fx2 - 6.0f, (y0 + y1) * 0.5f - 2.4f, fx2 - 6.0f, (y0 + y1) * 0.5f + 2.4f, CA(255, 170, 60, 0x80)); }
            break;
        case 19:                                             /* cemiterio: fogo-fatuo subindo e luzes verdes */
            if (i % 3 == 0) discN(px, y1 - fmodf(mt * 0.3f * (1 + i % 3) + i * 9.0f, h), 2.0f, CA(150, 255, 170, 0x40), 8);
            rect(px - 1.2f, y0 - f * 0.75f - 1.2f, px + 1.2f, y0 - f * 0.75f + 1.2f, (i & 1) ? CA(150, 255, 170, 0x80) : CA(200, 210, 200, 0x60));
            if (i == 0) { float cx2 = (x0 + x1) * 0.5f, cy2 = (y0 + y1) * 0.5f; discN(cx2, cy2, 3.0f, CA(2, 2, 4, 0x90), 10); ring(cx2, cy2, 4.2f, CA(110, 76, 42, 0x90)); }
            break;
        case 20:                                             /* delegacia: luzes vermelhas e azuis piscando */
            rect(px - 1.2f, y0 - f * 0.75f - 1.2f, px + 1.2f, y0 - f * 0.75f + 1.2f, ((i + mt / 10) & 1) ? CA(255, 60, 70, 0x90) : CA(80, 140, 255, 0x90));
            rect(px - 1.2f, y1 + f * 0.75f - 1.2f, px + 1.2f, y1 + f * 0.75f + 1.2f, ((i + mt / 10) & 1) ? CA(80, 140, 255, 0x90) : CA(255, 60, 70, 0x90));
            break;
        case 14:                                             /* hack: bits caindo e varredura */
            py = y0 + fmodf(mt * 0.8f * (1 + i % 3) + i * 13.0f, h);
            rect(px - 0.8f, py - 4.0f, px + 0.8f, py, (i & 1) ? CA(255, 40, 190, 0x70) : CA(0, 255, 220, 0x70));
            if (i == 0) rect(x0, y0 + fmodf(mt * 0.8f, h), x1, y0 + fmodf(mt * 0.8f, h) + 2.0f, CA(0, 255, 220, 0x30));
            break;
        case 9:                                              /* faroeste: bola de mato e poeira */
            if (i == 0) ring(x0 + fmodf(mt * 0.5f, w), y1 - 6.0f - fabsf(sinf(mt * 0.06f)) * 6.0f, 2.6f, CA(112, 76, 38, 0x90));
            if ((i & 3) == 0) { float dx2 = x0 + fmodf(mt * (0.6f + i * 0.05f) + i * 17.0f, w); line(dx2, y0 + h * 0.3f + i * 1.4f, dx2 + 5.0f, y0 + h * 0.3f + i * 1.4f, CA(240, 215, 165, 0x28)); }
            break;
        case 21:                                             /* pool azul: sem efeito animado (antes caia nas faixas de arco-iris) */
            break;
        default:                                             /* arco-iris: faixas */
            if (i < 6) rect(x0, y0 + h * i / 6.0f, x1, y0 + h * (i + 1) / 6.0f, hueCol(mt * 0.003f + i / 6.0f, 0x28));
            break;
        }
    }
}

static void drawTablePreview(float cx, float cy, float w, const TableDef *T)
{
    float k = w / 588.0f, hw = (TX1 - TX0) * 0.5f * k, hh = (TY1 - TY0) * 0.5f * k;
    float x0 = cx - hw, x1 = cx + hw, y0 = cy - hh, y1 = cy + hh;
    float f = 26.0f * k, c = 11.0f * k, pk = 11.0f * k, pr = BALL_R * k;
    float qx[6], qy[6], bx, by;
    int i, j, mt = fxOn ? menuT : 0;
    u64 dia = COL(T->dia[0], T->dia[1], T->dia[2]);

    qx[0] = qx[3] = x0; qx[1] = qx[4] = cx; qx[2] = qx[5] = x1;
    qy[0] = qy[1] = qy[2] = y0; qy[3] = qy[4] = qy[5] = y1;

#if TABLE_3D
    {   /* previa em 3D: corpo/laterais, moldura com bisel e degrade de luz, tabelas com volume e sombra no feltro */
        float d = 5.0f * k, bv = 3.0f * k + 1.0f, sh = 5.0f * k;
        gradV(x0 - f + 1, y1 + f, x1 + f + d, y1 + f + d, shade(T->wood, 0.34f, 0), shade(T->wood, 0.12f, 0));   /* lateral da frente */
        gradH(x1 + f, y0 - f + d, x1 + f + d, y1 + f + d, shade(T->wood, 0.26f, 0), shade(T->wood, 0.08f, 0));   /* lateral da direita */
        rect(x0 - f - 2, y0 - f - 2, x1 + f + 2, y1 + f + 2, shade(T->wood, 0.36f, 0));
        quad(x0 - f - 2, y0 - f - 2, x1 + f + 2, y0 - f - 2, x1 + f, y0 - f, x0 - f, y0 - f, shade(T->wood, 1.22f, 12));   /* chanfros */
        quad(x0 - f - 2, y0 - f - 2, x0 - f, y0 - f, x0 - f, y1 + f, x0 - f - 2, y1 + f + 2, shade(T->wood, 1.02f, 6));
        quad(x0 - f - 2, y1 + f + 2, x0 - f, y1 + f, x1 + f, y1 + f, x1 + f + 2, y1 + f + 2, shade(T->wood, 0.40f, 0));
        quad(x1 + f + 2, y0 - f - 2, x1 + f + 2, y1 + f + 2, x1 + f, y1 + f, x1 + f, y0 - f, shade(T->wood, 0.52f, 0));
        gradQ(x0 - f, y0 - f, x1 + f, y1 + f, shade(T->wood, 1.14f, 8), shade(T->wood, 1.0f, 0), shade(T->wood, 0.90f, 0), shade(T->wood, 0.74f, 0));
        rect(x0 - c - 1, y0 - c - 1, x1 + c + 1, y1 + c + 1, shade(T->wood, 0.45f, 0));
        gradV(x0 - c, y0 - c, x1 + c, y0, shade(T->felt, 0.40f, 0), shade(T->felt, 0.95f, 8));     /* tabelas: encosto escuro -> nariz claro */
        gradV(x0 - c, y1, x1 + c, y1 + c, shade(T->felt, 0.95f, 8), shade(T->felt, 0.40f, 0));
        gradH(x0 - c, y0, x0, y1, shade(T->felt, 0.40f, 0), shade(T->felt, 0.95f, 8));
        gradH(x1, y0, x1 + c, y1, shade(T->felt, 0.95f, 8), shade(T->felt, 0.40f, 0));
        (void)bv;
        rect(x0, y0, x1, y1, shade(T->felt, 1.0f, 0));
        rect(x0 + hw * 0.35f, y0 + hh * 0.35f, x1 - hw * 0.35f, y1 - hh * 0.35f, shade(T->felt, 1.0f, 10));
        gradV(x0, y0, x1, y0 + sh, CA(0, 0, 0, 0x34), CA(0, 0, 0, 0x00));                          /* sombra das tabelas no feltro */
        gradV(x0, y1 - sh, x1, y1, CA(0, 0, 0, 0x00), CA(0, 0, 0, 0x34));
        gradH(x0, y0, x0 + sh, y1, CA(0, 0, 0, 0x34), CA(0, 0, 0, 0x00));
        gradH(x1 - sh, y0, x1, y1, CA(0, 0, 0, 0x00), CA(0, 0, 0, 0x34));
        gradQ(x0, y0, x1, y1, CA(255, 255, 255, 0x0c), CA(255, 255, 255, 0x02), CA(0, 0, 0, 0x04), CA(0, 0, 0, 0x16));   /* luz de cima-esquerda */
    }
#else
    rect(x0 - f - 2, y0 - f - 2, x1 + f + 2, y1 + f + 2, shade(T->wood, 0.36f, 0));
    rect(x0 - f, y0 - f, x1 + f, y1 + f, shade(T->wood, 0.95f, 0));
    rect(x0 - c - 1, y0 - c - 1, x1 + c + 1, y1 + c + 1, shade(T->wood, 0.45f, 0));
    rect(x0 - c, y0 - c, x1 + c, y1 + c, shade(T->felt, 0.5f, 0));
    rect(x0, y0, x1, y1, shade(T->felt, 1.0f, 0));
    rect(x0 + hw * 0.35f, y0 + hh * 0.35f, x1 - hw * 0.35f, y1 - hh * 0.35f, shade(T->felt, 1.0f, 10));
#endif

    for (j = 1; j <= 3; j++) {                         /* diamantes de mira */
        float dxl = (cx - x0) * j / 4.0f, dxr = (x1 - cx) * j / 4.0f, dy = (y1 - y0) * j / 4.0f, o = (c + f) * 0.5f;
        rect(x0 + dxl - 1, y0 - o - 1, x0 + dxl + 1, y0 - o + 1, dia);
        rect(x0 + dxl - 1, y1 + o - 1, x0 + dxl + 1, y1 + o + 1, dia);
        rect(cx + dxr - 1, y0 - o - 1, cx + dxr + 1, y0 - o + 1, dia);
        rect(cx + dxr - 1, y1 + o - 1, cx + dxr + 1, y1 + o + 1, dia);
        rect(x0 - o - 1, y0 + dy - 1, x0 - o + 1, y0 + dy + 1, dia);
        rect(x1 + o - 1, y0 + dy - 1, x1 + o + 1, y0 + dy + 1, dia);
    }
    for (i = 0; i < 6; i++) {                          /* cacapas */
#if TABLE_3D
        discN(qx[i] + 0.5f, qy[i] + 0.6f, pk + 2.0f, CA(0, 0, 0, 0x2c), 12);        /* aro: sombra embaixo-direita */
        discN(qx[i] - 0.5f, qy[i] - 0.6f, pk + 1.8f, CA(255, 255, 255, 0x22), 12);  /* aro: luz em cima-esquerda */
#endif
        discN(qx[i], qy[i], pk + 0.9f, COL(36,38,44), 12);
        discN(qx[i], qy[i], pk, COL(2,2,4), 12);
    }

    if (T->style == 1) {                               /* preta ouro */
        u64 gl = COL(212,175,80);
        outlineRect(x0 - f * 0.62f, y0 - f * 0.62f, x1 + f * 0.62f, y1 + f * 0.62f, gl);
        outlineRect(x0 + 4, y0 + 4, x1 - 4, y1 - 4, CA(212,175,80,0x50));
        for (i = 0; i < 6; i++) ring(qx[i], qy[i], pk + 2.2f, gl);
    } else if (T->style == 2) {                        /* neon animada */
        const int N = 40;
        float g = f * 0.78f, W = (x1 - x0) + 2 * g, H = (y1 - y0) + 2 * g, L = 2 * (W + H);
        for (i = 0; i < N; i++) {
            float s2 = i * L / N, px, py;
            if (s2 < W)             { px = x0 - g + s2;             py = y0 - g; }
            else if (s2 < W + H)    { px = x1 + g;                  py = y0 - g + (s2 - W); }
            else if (s2 < 2*W + H)  { px = x1 + g - (s2 - W - H);   py = y1 + g; }
            else                    { px = x0 - g;                  py = y1 + g - (s2 - 2*W - H); }
            rect(px - 1.2f, py - 1.2f, px + 1.2f, py + 1.2f,
                 hueCol(i / (float)N - mt * 0.006f, 0x50 + (int)(0x2c * (1.0f + sinf(mt * 0.12f - i * 0.4f)))));
        }
        for (i = 0; i < 6; i++) ring(qx[i], qy[i], pk + 2.2f, hueCol(i / 6.0f + mt * 0.006f, 0x80));
        ringN(cx, cy, fmodf(mt * 0.25f, hh), 1.0f, 24, hueCol(mt * 0.006f, 0x50));
    } else if (T->style >= 3) {
        previewFx(T->style, x0, y0, x1, y1, f, mt);
    }

    /* bolas na posicao inicial do modo escolhido */
    if (gmode == GM_BR) {
        const u8 *c0 = BC0[BRC[colSel[0]]], *c1 = BC0[BRC[colSel[1]]];
        for (j = 0; j < 8; j++) {
            brPos(j, &bx, &by);
            pvBall(x0 + (bx - TX0) * k, y0 + (by - TY0) * k, pr, j < 4 ? c0 : c1);
        }
        pvBall(cx, cy, pr, WB_COL[wbSel[0]]);
    } else {
        int n = 0, r2, cc;
        for (r2 = 0; r2 < 5; r2++)
            for (cc = 0; cc <= r2; cc++) {
                bx = FOOTX + r2 * (BALL_R * 1.76f); by = TCY + (cc - r2 * 0.5f) * (2 * BALL_R + 0.4f);
                pvBall(x0 + (bx - TX0) * k, y0 + (by - TY0) * k, pr, THEME[ballTheme][n++ % 8]);
            }
        pvBall(x0 + (HEADX - TX0) * k, cy, pr, WB_COL[wbSel[0]]);
    }
}

static void drawTable(void)
{
    const TableDef *T = &TABLES[(tourney && tTable >= 0) ? tTable : tableSel];
    u64 w0 = shade(T->wood, 0.36f, 0), w1 = shade(T->wood, 0.80f, 0), w2 = shade(T->wood, 1.0f, 0);
    u64 whi = shade(T->wood, 1.28f, 14), wlo = shade(T->wood, 0.48f, 0), wgr = shade(T->wood, 0.42f, 0);
    gFelt[0] = T->felt[0]; gFelt[1] = T->felt[1]; gFelt[2] = T->felt[2];   /* luz refletida das bolas */
    u64 ga = shade(T->wood, 0.90f, 0), gb = shade(T->wood, 1.10f, 5);
    int p, k;
    float x, y;

    tcRail = w2;
    tcCush = shade(T->felt, 1.06f, 8); tcCushHi = shade(T->felt, 1.55f, 36); tcCushLo = shade(T->felt, 0.62f, 0);   /* borracha mais clara que o feltro */
    tcMouth = shade(T->wood, 0.10f, 0);                                                                              /* quase preto: continua o fundo do buraco ate a ponta da tabela */
    tcMouth = shade(T->felt, 0.55f, 0);                                              /* todas as mesas: sombra do feltro (sem o triangulo preto) */
    tcDia = COL(T->dia[0], T->dia[1], T->dia[2]);
    tcDiaHi  = shade(T->dia, 1.25f, 24);                                          /* facetas do diamante (TABLE_3D) */
    tcDiaMid = shade(T->dia, 0.90f, 0);
    tcDiaLo  = shade(T->dia, 0.52f, 0);

    /* sombra da mesa no chao */
    rect(TX0 - 22, TY0 - 20, TX1 + 40, TY1 + 42, GS_SETREG_RGBAQ(0, 0, 0, 0x30, 0x00));

#if TABLE_3D
    /* corpo da mesa: a mesma moldura deslocada para baixo e para a direita (a luz vem de cima-esquerda), escura e em degrade */
    (void)w0; (void)w1; (void)w2; (void)ga; (void)gb;
    if (camOn) {   /* camera 3D: so a frente do corpo aparece (de baixo da moldura), em degrade, com a sombra no chao embaixo */
        gradV(TX0 - 30, TY1 + 30, TX1 + 30, TY1 + 52, shade(T->wood, 0.40f, 0), shade(T->wood, 0.10f, 0));
        gradH(TX0 - 30, TY1 + 30, TX0 - 8, TY1 + 52, CA(0, 0, 0, 0x00), CA(0, 0, 0, 0x00));
        rect(TX0 - 30, TY1 + 30, TX1 + 30, TY1 + 32.0f, CA(0, 0, 0, 0x30));          /* sombra da moldura no corpo */
        rect(TX0 - 30, TY1 + 52, TX1 + 30, TY1 + 56.0f, CA(0, 0, 0, 0x28));
    } else {
        gradV(TX0 - 24, TY1 + 30, TX1 + 36, TY1 + 38, shade(T->wood, 0.34f, 0), shade(T->wood, 0.12f, 0));   /* lateral da frente */
        gradH(TX1 + 30, TY0 - 22, TX1 + 36, TY1 + 38, shade(T->wood, 0.26f, 0), shade(T->wood, 0.08f, 0));   /* lateral da direita */
        rect(TX0 - 24, TY1 + 30, TX1 + 30, TY1 + 31.5f, CA(255, 255, 255, 0x10));     /* quina de cima do corpo (luz) */
    }
    /* topo da moldura: 4 chanfros (esquerda/cima claros, baixo/direita escuros) e a superficie em degrade */
    quad(TX0 - 30, TY0 - 30, TX1 + 30, TY0 - 30, TX1 + 25, TY0 - 25, TX0 - 25, TY0 - 25, shade(T->wood, 1.22f, 12));
    quad(TX0 - 30, TY0 - 30, TX0 - 25, TY0 - 25, TX0 - 25, TY1 + 25, TX0 - 30, TY1 + 30, shade(T->wood, 1.02f, 6));
    quad(TX0 - 30, TY1 + 30, TX0 - 25, TY1 + 25, TX1 + 25, TY1 + 25, TX1 + 30, TY1 + 30, shade(T->wood, 0.40f, 0));
    quad(TX1 + 30, TY0 - 30, TX1 + 30, TY1 + 30, TX1 + 25, TY1 + 25, TX1 + 25, TY0 - 25, shade(T->wood, 0.52f, 0));
    gradQ(TX0 - 25, TY0 - 25, TX1 + 25, TY1 + 25, shade(T->wood, 1.14f, 8), shade(T->wood, 1.00f, 0), shade(T->wood, 0.90f, 0), shade(T->wood, 0.74f, 0));
    line(TX0 - 25, TY0 - 25, TX1 + 25, TY0 - 25, whi);
    line(TX0 - 25, TY0 - 25, TX0 - 25, TY1 + 25, whi);
    line(TX0 - 25, TY1 + 25, TX1 + 25, TY1 + 25, wlo);
    line(TX1 + 25, TY0 - 25, TX1 + 25, TY1 + 25, wlo);
    {   /* incrustacao: friso escuro com filete de luz e linha dourada fina junto da tabela */
        float o1 = 14.0f, o2 = 13.0f, o3 = 5.0f;
        line(TX0 - o1, TY0 - o1, TX1 + o1, TY0 - o1, CA(0, 0, 0, 0x44));  line(TX0 - o1, TY1 + o1, TX1 + o1, TY1 + o1, CA(0, 0, 0, 0x44));
        line(TX0 - o1, TY0 - o1, TX0 - o1, TY1 + o1, CA(0, 0, 0, 0x44));  line(TX1 + o1, TY0 - o1, TX1 + o1, TY1 + o1, CA(0, 0, 0, 0x44));
        line(TX0 - o2, TY0 - o2, TX1 + o2, TY0 - o2, CA(255, 235, 190, 0x1c));  line(TX0 - o2, TY1 + o2, TX1 + o2, TY1 + o2, CA(255, 235, 190, 0x1c));
        line(TX0 - o2, TY0 - o2, TX0 - o2, TY1 + o2, CA(255, 235, 190, 0x1c));  line(TX1 + o2, TY0 - o2, TX1 + o2, TY1 + o2, CA(255, 235, 190, 0x1c));
        line(TX0 - o3, TY0 - o3, TX1 + o3, TY0 - o3, CA(226, 172, 44, 0x38));  line(TX0 - o3, TY1 + o3, TX1 + o3, TY1 + o3, CA(226, 172, 44, 0x38));
        line(TX0 - o3, TY0 - o3, TX0 - o3, TY1 + o3, CA(226, 172, 44, 0x38));  line(TX1 + o3, TY0 - o3, TX1 + o3, TY1 + o3, CA(226, 172, 44, 0x38));
    }
#else
    /* moldura de madeira em camadas (bisel) */
    rect(TX0 - 30, TY0 - 30, TX1 + 30, TY1 + 30, w0);
    rect(TX0 - 28, TY0 - 28, TX1 + 28, TY1 + 28, w1);
    rect(TX0 - 25, TY0 - 25, TX1 + 25, TY1 + 25, w2);
    line(TX0 - 28, TY0 - 28, TX1 + 28, TY0 - 28, whi);
    line(TX0 - 28, TY0 - 28, TX0 - 28, TY1 + 28, whi);
    line(TX0 - 28, TY1 + 28, TX1 + 28, TY1 + 28, wlo);
    line(TX1 + 28, TY0 - 28, TX1 + 28, TY1 + 28, wlo);
#endif

    /* veios da madeira */
    for (k = 0; k < 4; k++) {
#if TABLE_3D
        u64 gc = (k & 1) ? CA(0, 0, 0, 0x16) : CA(255, 255, 255, 0x0e);        /* translucidos: acompanham o degrade da luz */
#else
        u64 gc = (k & 1) ? ga : gb;
#endif
        line(TX0 - 24, TY0 - 23 + k*3.4f, TX1 + 24, TY0 - 23 + k*3.4f, gc);
        line(TX0 - 24, TY1 + 13 + k*3.4f, TX1 + 24, TY1 + 13 + k*3.4f, gc);
        line(TX0 - 23 + k*3.4f, TY0 - 24, TX0 - 23 + k*3.4f, TY1 + 24, gc);
        line(TX1 + 13 + k*3.4f, TY0 - 24, TX1 + 13 + k*3.4f, TY1 + 24, gc);
    }

    /* brilho e sombra na madeira */
    rect(TX0 - 25, TY0 - 25, TX1 + 25, TY0 - 22, CA(255, 255, 255, 0x0c));
    rect(TX0 - 25, TY0 - 25, TX0 - 22, TY1 + 25, CA(255, 255, 255, 0x08));
    rect(TX0 - 25, TY1 + 22, TX1 + 25, TY1 + 25, CA(0, 0, 0, 0x16));
    rect(TX1 + 22, TY0 - 25, TX1 + 25, TY1 + 25, CA(0, 0, 0, 0x12));

    /* sulco entre a madeira e a borracha */
    rect(TX0 - 12, TY0 - 12, TX1 + 12, TY1 + 12, wgr);
#if TABLE_3D
    /* chanfro de dentro da moldura (desce ate a borracha): cima/esquerda de costas para a luz (escuros), baixo/direita iluminados */
    quad(TX0 - 16, TY0 - 16, TX1 + 16, TY0 - 16, TX1 + 12, TY0 - 12, TX0 - 12, TY0 - 12, shade(T->wood, 0.50f, 0));
    quad(TX0 - 16, TY0 - 16, TX0 - 12, TY0 - 12, TX0 - 12, TY1 + 12, TX0 - 16, TY1 + 16, shade(T->wood, 0.58f, 0));
    quad(TX0 - 16, TY1 + 16, TX0 - 12, TY1 + 12, TX1 + 12, TY1 + 12, TX1 + 16, TY1 + 16, shade(T->wood, 1.24f, 12));
    quad(TX1 + 16, TY0 - 16, TX1 + 16, TY1 + 16, TX1 + 12, TY1 + 12, TX1 + 12, TY0 - 12, shade(T->wood, 1.10f, 6));
    line(TX0 - 16, TY0 - 16, TX1 + 16, TY0 - 16, CA(255, 255, 255, 0x14));      /* fio de brilho no verniz */
    line(TX0 - 16, TY0 - 16, TX0 - 16, TY1 + 16, CA(255, 255, 255, 0x10));
#endif
    tableDeco(0, T);

    /* feltro com leve brilho no centro (luz de cima) */
    rect(TX0, TY0, TX1, TY1, shade(T->felt, 1.0f, 0));
    for (k = 1; k < 15; k++)
        rect(TX0 + k*11, TY0 + k*7, TX1 - k*11, TY1 - k*7, shade(T->felt, 1.0f, (k * 3) / 2));
    for (k = 0; k < 6; k++) {                           /* sombra do feltro junto das tabelas (profundidade) */
        int a = 0x24 - k * 4;
        float d = k * 3.0f;
        rect(TX0, TY0 + d, TX1, TY0 + d + 3, CA(0, 0, 0, a));
        rect(TX0, TY1 - d - 3, TX1, TY1 - d, CA(0, 0, 0, a));
        rect(TX0 + d, TY0 + d + 3, TX0 + d + 3, TY1 - d - 3, CA(0, 0, 0, a));
        rect(TX1 - d - 3, TY0 + d + 3, TX1 - d, TY1 - d - 3, CA(0, 0, 0, a));
    }
#if TABLE_3D
    gradQ(TX0, TY0, TX1, TY1, CA(255, 255, 255, 0x0c), CA(255, 255, 255, 0x02), CA(0, 0, 0, 0x04), CA(0, 0, 0, 0x16));   /* luz de cima-esquerda, sombra embaixo-direita */
#endif
    tableDeco(1, T);

    /* tabelas (borrachas) com as pontas inclinadas nas cacapas */
    {   /* a abertura da tabela e a mesma da fisica (PRC), senao a bola bate numa parede invisivel */
        float cm = PRC[1] * tabPock();
        float cev = PK_TIP;                                             /* as pontas das tabelas dos cantos: o desenho e a fisica (quinas, pocketKnuckles) usam o mesmo valor */
        u64 scoop = shade(T->felt, 0.42f, 0);                            /* vao das cacapas do meio: escuro, continua o buraco ate o feltro */
        rect(TCX - cm, TY0 - 11, TCX + cm, TY0, scoop);                  /* meio: o vao entre as pontas mostra o feltro (sombra do buraco) */
        rect(TCX - cm, TY1, TCX + cm, TY1 + 11, scoop);
        cushH(TX0 + cev, TCX - cm, TY0 - 11, TY0, 11.0f, 3.0f);
        cushH(TCX + cm, TX1 - cev, TY0 - 11, TY0, 3.0f, 11.0f);
        cushH(TX0 + cev, TCX - cm, TY1 + 11, TY1, 11.0f, 3.0f);
        cushH(TCX + cm, TX1 - cev, TY1 + 11, TY1, 3.0f, 11.0f);
        cushV(TY0 + cev, TY1 - cev, TX0 - 11, TX0);
        cushV(TY0 + cev, TY1 - cev, TX1 + 11, TX1);
    }

    /* diamantes de mira na madeira */
    for (k = 1; k <= 3; k++) {
        x = TX0 + (TCX - TX0) * k / 4.0f;
        diamond(x, TY0 - 18.5f);  diamond(x, TY1 + 18.5f);
        x = TCX + (TX1 - TCX) * k / 4.0f;
        diamond(x, TY0 - 18.5f);  diamond(x, TY1 + 18.5f);
        y = TY0 + (TY1 - TY0) * k / 4.0f;
        diamond(TX0 - 18.5f, y);  diamond(TX1 + 18.5f, y);
    }

    /* cacapas iguais ao 8 Ball Pool: buraco redondo com degrade vinho->preto e chapa prateada so no lado de fora dos cantos */
    for (p = 0; p < 6; p++) {
        float r0 = PR[p] * tabPock(), px = PX[p], py = PY[p];
        int mid = (p % 3 == 1);
        static const float IA[6] = { 0.7854f, 1.5708f, 2.3562f, 5.4978f, 4.7124f, 3.9270f };
        float ia = IA[p];                                                            /* direcao do buraco para dentro da mesa */
        if (mid) { float cmv = PRC[1] * tabPock() - 3.0f; if (r0 < cmv) r0 = cmv; }   /* so visual: o buraco do meio preenche o vao entre as tabelas (abertura para a bola entrar) */
        if (!mid) {                                                                  /* chapa prateada do canto (nao entra no feltro) */
            float a0 = ia + 0.75f, a1 = ia + 6.283f - 0.75f;
            (void)a0; (void)a1; (void)arcBand;                                         /* sem chapa prateada: buraco direto na madeira, como no 8 Ball Pool */
        }
#if TABLE_3D
        discN(px + 0.8f, py + 1.1f, r0 + 4.0f, CA(0, 0, 0, 0x30), 28);               /* sombra do aro na madeira */
        discN(px, py, r0 + 3.2f, COL(58, 62, 74), 28);                               /* aro cromado: borda escura, metal claro e filete */
        discN(px - 0.4f, py - 0.5f, r0 + 2.6f, COL(170, 176, 192), 28);
        discN(px + 0.4f, py + 0.5f, r0 + 2.0f, COL(86, 90, 104), 28);
        discN(px + 0.9f, py + 1.1f, r0 + 2.2f, CA(0, 0, 0, 0x2c), 28);               /* aro: sombra embaixo-direita */
        discN(px - 0.8f, py - 0.9f, r0 + 2.0f, CA(255, 255, 255, 0x22), 28);         /* aro: luz em cima-esquerda */
#endif
        discN(px, py, r0 + 1.0f, CA(0, 0, 0, 0x30), 28);                             /* contorno escuro */
        discN(px, py, r0, shade(T->wood, 0.34f, 0), 28);                             /* boca: vinho nas bordas */
        discN(px + 0.9f, py + 1.1f, r0 * 0.86f, shade(T->wood, 0.20f, 0), 28);       /* degrade para o fundo */
        discN(px + 1.2f, py + 1.5f, r0 * 0.78f, shade(T->wood, 0.12f, 0), 28);     /* parede interna do buraco */
        discN(px + 1.8f, py + 2.2f, r0 * 0.68f, COL(8,3,4), 28);
        discN(px + 2.6f, py + 3.1f, r0 * 0.48f, COL(0,0,0), 24);                     /* fundo preto */
    }

    /* linha da cabeceira e marcas do feltro */
    line(HEADX, TY0, HEADX, TY1, shade(T->felt, 1.0f, 34));
    disc(HEADX, TCY, 2.2f, shade(T->felt, 0.77f, 0));
    disc(FOOTX, TCY, 2.2f, shade(T->felt, 0.77f, 0));
    tableDeco(2, T);
}

static void __attribute__((unused)) thick(float x1, float y1, float x2, float y2, u64 c)
{
    float dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx*dx + dy*dy), nx, ny;
    if (l < 0.01f) return;
    nx = -dy / l * 0.6f; ny = dx / l * 0.6f;
    line(x1 + nx, y1 + ny, x2 + nx, y2 + ny, c);
    line(x1 - nx, y1 - ny, x2 - nx, y2 - ny, c);
}

/* ---- linha de mira: feixes com brilho (3 camadas), sempre ate a bola ---- */
static u64 CA(int r, int gg, int bb, int a)
{
    if (a < 0) a = 0;
    if (a > 0x80) a = 0x80;
    return GS_SETREG_RGBAQ(r, gg, bb, a, 0x00);
}

static void beam(float x1, float y1, float x2, float y2, float w, u64 c)
{
    float dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx*dx + dy*dy), nx, ny;
    if (l < 0.01f) return;
    nx = -dy / l * w * 0.5f; ny = dx / l * w * 0.5f;
    quad(x1 + nx, y1 + ny, x2 + nx, y2 + ny, x2 - nx, y2 - ny, x1 - nx, y1 - ny, c);
}

static void glow(float x1, float y1, float x2, float y2, int a, int r, int gg, int bb)
{
    if (fxOn) {
        beam(x1, y1, x2, y2, 6.0f, CA(r, gg, bb, a / 8));
        beam(x1, y1, x2, y2, 3.6f, CA(r, gg, bb, a / 4));
    }
    beam(x1, y1, x2, y2, 1.8f, CA(r, gg, bb, a));
}

/* linha que vai sumindo (a0 -> a1) */
static void glowFade(float x1, float y1, float x2, float y2, int a0, int a1, int r, int gg, int bb)
{
    int k;
    for (k = 0; k < 4; k++) {                      /* 4 trechos bastam (era 8): metade das vigas por frame */
        float u0 = k / 4.0f, u1 = (k + 1) / 4.0f;
        glow(x1 + (x2-x1)*u0, y1 + (y2-y1)*u0, x1 + (x2-x1)*u1, y1 + (y2-y1)*u1,
             a0 + (int)((a1 - a0) * (u0 + u1) * 0.5f), r, gg, bb);
    }
}

static void ringN(float cx, float cy, float r, float w, int n, u64 c)
{
    int i;
    const float *t = circ(n);
    for (i = 0; i < n; i++) {
        float c0, s0, c1, s1;
        if (t) { c0 = t[2*i]; s0 = t[2*i+1]; c1 = t[2*i+2]; s1 = t[2*i+3]; }
        else {
            float a0 = i * 6.2831853f / n, a1 = (i + 1) * 6.2831853f / n;
            c0 = cosf(a0); s0 = sinf(a0); c1 = cosf(a1); s1 = sinf(a1);
        }
        beam(cx + c0*r, cy + s0*r, cx + c1*r, cy + s1*r, w, c);
    }
}

/* primeiro obstaculo no caminho do centro da bola: bola (hit>0) ou tabela (wall) */
static float castRay(float cx, float cy, float dx, float dy, int ignore, int *hit, int *wall)
{
    float tmin = 1e9f, t;
    int i;
    *hit = -1; *wall = 0;
    for (i = 1; i < 16; i++) {
        float fx, fy, proj, perp2;
        if (!b[i].in || i == ignore) continue;
        fx = b[i].x - cx; fy = b[i].y - cy;
        proj = fx*dx + fy*dy;
        if (proj < 0) continue;
        perp2 = fx*fx + fy*fy - proj*proj;
        if (perp2 > 4*BALL_R*BALL_R) continue;
        t = proj - sqrtf(4*BALL_R*BALL_R - perp2);
        if (t < tmin) { tmin = t; *hit = i; *wall = 0; }
    }
    if (dx >  0.0001f) { t = (TX1-BALL_R-cx)/dx; if (t < tmin) { tmin = t; *hit = -1; *wall = 1; } }
    if (dx < -0.0001f) { t = (TX0+BALL_R-cx)/dx; if (t < tmin) { tmin = t; *hit = -1; *wall = 1; } }
    if (dy >  0.0001f) { t = (TY1-BALL_R-cy)/dy; if (t < tmin) { tmin = t; *hit = -1; *wall = 2; } }
    if (dy < -0.0001f) { t = (TY0+BALL_R-cy)/dy; if (t < tmin) { tmin = t; *hit = -1; *wall = 2; } }
    if (tmin < 0) tmin = 0;
    return tmin;
}

static int __attribute__((unused)) nearPocket(float x, float y)
{
    int k;
    for (k = 0; k < 6; k++) {
        float ex = x - PX[k], ey = y - PY[k];
        if (ex*ex + ey*ey < PRC[k] * PRC[k] * tabPock() * tabPock()) return k;
    }
    return -1;
}

/* a bola alvo, saindo de (x,y) na direcao (nx,ny), chega numa cacapa sem nada no meio?
   devolve o indice da cacapa (ou -1) e a distancia ate o centro dela em *len */
static int __attribute__((unused)) pocketPath(float x, float y, float nx, float ny, int ignore, float *len)
{
    int k, i, best = -1;
    float bt = 1e9f;
    for (k = 0; k < 6; k++) {
        float fx = PX[k] - x, fy = PY[k] - y;
        float proj = fx*nx + fy*ny, perp = fx*ny - fy*nx, lim = PRC[k] * tabPock() - 1.0f;
        int blocked = 0;
        if (perp < 0) perp = -perp;
        if (proj < BALL_R || perp > lim || proj >= bt) continue;
        for (i = 1; i < 16 && !blocked; i++) {            /* outra bola no caminho? */
            float gx, gy, pp, qq;
            if (!b[i].in || i == ignore) continue;
            gx = b[i].x - x; gy = b[i].y - y;
            pp = gx*nx + gy*ny; qq = gx*ny - gy*nx;
            if (qq < 0) qq = -qq;
            if (pp > 0 && pp < proj && qq < 2.0f * BALL_R) blocked = 1;
        }
        if (!blocked) { bt = proj; best = k; }
    }
    if (best >= 0) *len = bt;
    return best;
}

/* pulo armado: arco e marca de onde a branca deve cair (estimativa sem atrito) */
static void drawJumpMark(void)
{
    float p = charging ? pwr : 0.5f, vz = (150.0f + 90.0f * p) * cueJumpMul(curCue());
    float sp = p * MAXV * cuePowMul(curCue()) * 0.9f * 0.9f, T = 2.0f * vz / JUMP_G, dist = sp * T;
    float apex = vz * vz / (2.0f * JUMP_G), dx = cosf(ang), dy = sinf(ang);
    float lx = b[0].x + dx * dist, ly = b[0].y + dy * dist;
    int k;
    if (lx < TX0 + BALL_R) lx = TX0 + BALL_R;
    if (lx > TX1 - BALL_R) lx = TX1 - BALL_R;
    if (ly < TY0 + BALL_R) ly = TY0 + BALL_R;
    if (ly > TY1 - BALL_R) ly = TY1 - BALL_R;
    for (k = 1; k < 8; k++) {
        float u = k / 8.0f;
        discN(b[0].x + (lx - b[0].x) * u, b[0].y + (ly - b[0].y) * u - 4.0f * apex * u * (1.0f - u) * 0.55f,
              1.5f, CA(130, 255, 160, 0x60), 6);
    }
    ringN(lx, ly, BALL_R + 2.0f + 1.5f * sinf(menuT * 0.2f), 1.8f, 20, CA(120, 255, 150, 0x70));
    ringN(lx, ly, BALL_R * 0.45f, 1.2f, 12, CA(120, 255, 150, 0x50));
}

/* mira estilo 8 Ball Pool: a linha SEMPRE chega ate a bola fantasma (ou ate a
   tabela, sem quicar). Depois do impacto mostra um trecho curto da bola alvo e do
   desvio da branca. O taco (stat "mira") aumenta esses trechos; o MIRA LONGA
   ainda mostra um rebote na tabela. */
static void drawGuide(void)
{
    float dx = cosf(ang), dy = sinf(ang), cx = b[0].x, cy = b[0].y;
    float gs = cueGuideScale(curCue());
    int sn = (curCue() == CUE_SNIPER || hackOn || (curCue() == CUE_SECRETO));
    int lg = sn ? 70 : 255;                                /* sniper: laser vermelho */
    int seg, maxSeg = sn ? 4 : (CUES[curCue()].aim >= 100 ? 2 : 1);   /* MIRA LONGA: 1 rebote | SNIPER: 3 */
    int gr = 255, gg = lg, gb = lg, gsel = gdSel[optWho()];           /* cor escolhida da linha guia */
    if (gsel > 0) {
        if (gsel == NGD - 1) hue3(menuT * 0.008f, &gr, &gg, &gb);
        else { gr = GD_COL[gsel][0]; gg = GD_COL[gsel][1]; gb = GD_COL[gsel][2]; }
    }

    for (seg = 0; seg < maxSeg; seg++) {
        int hit, wall, al = seg == 0 ? 0x7c : (sn ? 0x64 - seg * 0x14 : 0x50);
        float t = castRay(cx, cy, dx, dy, -1, &hit, &wall);
        float gx = cx + dx*t, gy = cy + dy*t;
        float sx = cx + (seg == 0 ? dx*BALL_R : 0), sy = cy + (seg == 0 ? dy*BALL_R : 0);
        float ex = gx - dx*BALL_R, ey = gy - dy*BALL_R;

        if ((ex - sx)*dx + (ey - sy)*dy > 0.5f) glow(sx, sy, ex, ey, al, gr, gg, gb);
        discN(gx, gy, BALL_R, CA(gr, gg, gb, 0x12), 12);
        ringN(gx, gy, BALL_R,        1.8f, 16, CA(gr, gg, gb, al));    /* 1 anel de 16 lados (eram 2 de 28) */

        if (hit > 0 && !tipsOn) return;                  /* dicas desligadas: so a linha ate a bola */
        if (hit > 0) {
            float nx = b[hit].x - gx, ny = b[hit].y - gy, nl = sqrtf(nx*nx + ny*ny);
            float dot, tx, ty, tl, L, tmax;
            int h2, w2, pkp;
            float pl = 0.0f;
            if (nl < 0.01f) return;
            nx /= nl; ny /= nl;
            dot = dx*nx + dy*ny; if (dot < 0) dot = 0;

            /* caminho da bola alvo: ate a tabela/outra bola, destacando cacapa */
            L = (22.0f + 70.0f * dot) * gs;
            if (sn) L = 1.0e6f;                           /* sniper: caminho completo */
            tmax = castRay(b[hit].x, b[hit].y, nx, ny, hit, &h2, &w2);
            pkp = -1; (void)pl;                           /* sem destaque verde da cacapa */
            if (pkp >= 0) {                               /* vai para a cacapa: desenha o caminho ate o buraco */
                float le = pl - PR[pkp] * 0.4f;
                glowFade(b[hit].x + nx*BALL_R, b[hit].y + ny*BALL_R, b[hit].x + nx*le, b[hit].y + ny*le,
                         0x7c, 0x68, 90, 255, 120);
                ringN(PX[pkp], PY[pkp], PR[pkp] + 3.0f, 2.0f, 28, CA(90, 255, 120, 0x78));
                ringN(PX[pkp], PY[pkp], PR[pkp] + 6.0f, 1.2f, 28, CA(90, 255, 120, 0x40));
                L = 0.0f;                                 /* ja desenhado: pula o trecho curto */
            } else if (L >= tmax - 0.5f) {
                L = tmax;
            }
            if (L > BALL_R) glowFade(b[hit].x + nx*BALL_R, b[hit].y + ny*BALL_R,
                                b[hit].x + nx*L,  b[hit].y + ny*L, 0x7c, L >= tmax - 0.5f ? 0x50 : 0x10,
                                gsel > 0 ? gr : 255, gsel > 0 ? gg : 255, gsel > 0 ? gb : 255);

            /* desvio da bola branca */
            tx = dx - dot*nx; ty = dy - dot*ny; tl = sqrtf(tx*tx + ty*ty);
            if (tl > 0.05f) {
                tx /= tl; ty /= tl;
                L = (12.0f + 40.0f * tl) * gs;
                if (sn) L = 1.0e6f;
                tmax = castRay(gx, gy, tx, ty, hit, &h2, &w2);
                if (L > tmax) L = tmax;
                if (L > BALL_R) glowFade(gx + tx*BALL_R, gy + ty*BALL_R, gx + tx*L, gy + ty*L, 0x60, 0x10,
                                gsel > 0 ? gr : 190, gsel > 0 ? gg : 215, gsel > 0 ? gb : 255);
            }
            return;
        }

        /* tabela: cacapa encerra; senao quica e continua */
        {
          int pk = -1, k;
          for (k = 0; k < 6; k++) {                     /* mesma abertura de tabela que a fisica usa */
              float ex2 = gx - PX[k], ey2 = gy - PY[k], prc = PRC[k] * tabPock();
              if (ex2*ex2 + ey2*ey2 < (prc + BALL_R) * (prc + BALL_R) && fabsf(wall == 1 ? ey2 : ex2) < prc) pk = k;
          }
          if (pk >= 0) {
            return;                                   /* sem anel vermelho na cacapa: a linha guia so termina aqui */
          }
        }
        if (wall == 1) dx = -dx; else dy = -dy;
        cx = gx; cy = gy;
    }
}

/* taco realista: afunila da ponta (azul) ate o cabo, com virola,
   emenda, faixa, incrustacao, borracha, sombra e brilho */
static int cueAl;                                   /* (cueDx, cueDy, cueD0, cueBx, cueBy: declarados junto da camera, no comeco do arquivo) */

static float cueW(float u)
{
    if (u < 13.0f)  return 2.2f + 0.3f * u / 13.0f;
    if (u < 166.0f) return 2.6f + 1.4f * (u - 13.0f) / 153.0f;
    return 4.2f + 2.0f * (u - 166.0f) / 124.0f;
}

/* ponto do taco: u = distancia ao longo do taco, s = lado */
static void cuePt(float u, float s, float *ox, float *oy)
{
    float d = cueD0 + u;
    *ox = cueBx - cueDx * d - cueDy * s;
    *oy = cueBy - cueDy * d + cueDx * s;
}

/* TACO EM 3D: cada trecho e um cilindro sombreado. A largura e dividida em CUE_STR faixas com degrade (gouraud); o brilho de cada ponto vem da
   normal do cilindro (luz de cima-esquerda, como no resto do jogo) mais um brilho especular que acompanha o angulo do taco.
   CUE_3D 0 volta ao taco antigo (duas cores chapadas, mais leve). CUE_STR = faixas por trecho (mais = mais liso, gasta mais do PS2) */
#ifndef CUE_3D
#define CUE_3D 1
#endif
#define CUE_STR 4
static void cueSeg(float u1, float u2, const u8 *c)
{
    float w1 = cueW(u1), w2 = cueW(u2);
#if CUE_3D
    static const float LX = -0.42f, LY = -0.52f, LZ = 0.74f;              /* luz (ja normalizada: ~1.0) */
    static const float HX = -0.20f, HY = -0.25f, HZ = 0.95f;              /* meio-vetor luz+olho, para o brilho */
    float lx = -cueDy, ly = cueDx, fk[CUE_STR + 1], ak[CUE_STR + 1];
    float px1[CUE_STR + 1], py1[CUE_STR + 1], px2[CUE_STR + 1], py2[CUE_STR + 1];
    u64 col[CUE_STR + 1];
    int j;
    for (j = 0; j <= CUE_STR; j++) {
        float k = -1.0f + 2.0f * j / CUE_STR, nz = sqrtf(1.0f - k * k), nx = lx * k, ny = ly * k;
        float dif = nx * LX + ny * LY + nz * LZ, sp = nx * HX + ny * HY + nz * HZ;
        if (dif < 0.0f) dif = 0.0f;
        if (sp < 0.0f) sp = 0.0f;
        sp *= sp; sp *= sp; sp *= sp; sp *= sp;                           /* sp^16: brilho estreito */
        fk[j] = 0.42f + 0.78f * dif;                                      /* sombra suave nas bordas, luz no lado da luz */
        ak[j] = sp * 70.0f;
        col[j] = shadeA(c, fk[j], (int)ak[j], cueAl);
        cuePt(u1, k * w1, &px1[j], &py1[j]);
        cuePt(u2, k * w2, &px2[j], &py2[j]);
    }
    for (j = 0; j < CUE_STR; j++) {
        triG(px1[j], py1[j], px2[j], py2[j], px2[j + 1], py2[j + 1], col[j], col[j], col[j + 1]);
        triG(px1[j], py1[j], px2[j + 1], py2[j + 1], px1[j + 1], py1[j + 1], col[j], col[j + 1], col[j + 1]);
    }
#else
    float ax, ay, bx, by, cx, cy, dx, dy, ex, ey, fx, fy;
    cuePt(u1, -w1, &ax, &ay); cuePt(u2, -w2, &bx, &by);
    cuePt(u2, 0, &cx, &cy);   cuePt(u1, 0, &dx, &dy);
    cuePt(u2, w2, &ex, &ey);  cuePt(u1, w1, &fx, &fy);
    quad(ax, ay, bx, by, cx, cy, dx, dy, shadeA(c, 1.2f, 12, cueAl));   /* lado claro */
    quad(dx, dy, cx, cy, ex, ey, fx, fy, shadeA(c, 0.66f, 0, cueAl));   /* lado escuro */
#endif
}

static void shovelTri(float u1, float s1, float u2, float s2, float u3, float s3, u64 c)
{
    float ax, ay, bx, by, cx, cy;
    cuePt(u1, s1, &ax, &ay); cuePt(u2, s2, &bx, &by); cuePt(u3, s3, &cx, &cy);
    tri(ax, ay, bx, by, cx, cy, c);
}

static void drawCueRaw(float px, float py, float d0, int al, float a, int ci)
{
    static const u8 FER[3]   = { 238, 238, 228 };
    static const u8 JOINT[3] = { 188, 188, 196 };
    static const u8 RUB[3]   = { 22, 22, 22 };
    static const u8 CHK[3] = { 70, 130, 230 };
    const CueDef *cd = &CUES[ci];
    float ax, ay, bx, by, cx, cy, ex, ey, cm = cueChalk * 0.75f;
    u8 tipc[3];
    int q;

    for (q = 0; q < 3; q++) tipc[q] = (u8)(cd->tip[q] * (1.0f - cm) + CHK[q] * cm);
    cueDx = cosf(a); cueDy = sinf(a);
    cueBx = px; cueBy = py; cueD0 = d0; cueAl = al;

    /* sombra no feltro */
    cuePt(0, -2.2f, &ax, &ay);   cuePt(290, -6.2f, &bx, &by);
    cuePt(290, 6.2f, &cx, &cy);  cuePt(0, 2.2f, &ex, &ey);
    quad(ax + 4, ay + 5, bx + 6, by + 7, cx + 6, cy + 7, ex + 4, ey + 5,
         GS_SETREG_RGBAQ(0, 12, 5, (al * 30) / 128, 0x00));
    fpCueOn = (camOn && camFP);                              /* 1a pessoa: dai em diante o taco fica inclinado (cabo mais alto que a ponta) */

    if (cd->fx == 17) {                                       /* COVEIRO: o taco e uma pa (lamina na ponta, cabo de madeira e punho em T) */
        static const u8 STL[3] = { 176, 184, 192 };
        u64 lt = shadeA(STL, 1.15f, 10, al), dk = shadeA(STL, 0.62f, 0, al);
        static const float L[5][2] = { {0.0f, 0.0f}, {4.0f, -7.0f}, {16.0f, -9.0f}, {40.0f, -3.0f}, {40.0f, 0.0f} };
        int k2;
        for (k2 = 0; k2 < 3; k2++) {                          /* lamina: metade clara e metade escura */
            shovelTri(L[0][0], L[0][1], L[k2 + 1][0], L[k2 + 1][1], L[k2 + 2][0], L[k2 + 2][1], lt);
            shovelTri(L[0][0], -L[0][1], L[k2 + 1][0], -L[k2 + 1][1], L[k2 + 2][0], -L[k2 + 2][1], dk);
        }
        cuePt(6.0f, 0.0f, &ax, &ay); cuePt(38.0f, 0.0f, &bx, &by);
        line(ax, ay, bx, by, shadeA(STL, 0.8f, 0, al));       /* nervura da lamina */
        cueSeg(40.0f, 50.0f, JOINT);                          /* encaixe */
        cueSeg(50.0f, 262.0f, cd->wood);                      /* cabo */
        cueSeg(262.0f, 284.0f, cd->butt);
        cuePt(280.0f, -11.0f, &ax, &ay); cuePt(290.0f, -11.0f, &bx, &by);
        cuePt(290.0f, 11.0f, &cx, &cy);  cuePt(280.0f, 11.0f, &ex, &ey);
        quad(ax, ay, bx, by, cx, cy, ex, ey, shadeA(cd->butt, 1.0f, 0, al));   /* punho em T */
#if !CUE_3D
        cuePt(50.0f, -1.2f, &ax, &ay); cuePt(258.0f, -3.0f, &bx, &by);
        line(ax, ay, bx, by, shadeA(cd->wood, 1.3f, 40, al));
#endif
    } else {
    cueSeg(0.0f,   3.5f,   tipc);
    cueSeg(3.5f,   13.0f,  FER);
    cueSeg(13.0f,  166.0f, cd->wood);
    cueSeg(166.0f, 172.0f, JOINT);
    cueSeg(172.0f, 200.0f, cd->butt);
    cueSeg(200.0f, 214.0f, cd->wrap);
    cueSeg(214.0f, 232.0f, cd->butt);
    cueSeg(232.0f, 237.0f, cd->inlay);
    cueSeg(237.0f, 284.0f, cd->butt);
    cueSeg(284.0f, 290.0f, RUB);

#if !CUE_3D
    /* brilho ao longo do taco (no taco 3D o brilho ja vem do sombreamento) */
    cuePt(14.0f, -1.2f, &ax, &ay);  cuePt(160.0f, -2.3f, &bx, &by);
    line(ax, ay, bx, by, shadeA(cd->wood, 1.3f, 40, al));
    cuePt(174.0f, -2.4f, &ax, &ay); cuePt(284.0f, -3.9f, &bx, &by);
    line(ax, ay, bx, by, shadeA(cd->butt, 1.7f, 30, al));
#endif
    }

    if (cd->fx) {
        int mt = fxOn ? menuT : 0, k;
        if (cd->fx == 1) {                                        /* brilho pulsando na ponta e no detalhe */
            float p = 0.5f + 0.5f * sinf(mt * 0.12f);
            cuePt(0.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 5.0f + 2.5f * p, CA(cd->tip[0], cd->tip[1], cd->tip[2], (al * (0x18 + (int)(0x18 * p))) / 128), 10);
            cuePt(234.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 4.0f + 2.0f * p, CA(cd->inlay[0], cd->inlay[1], cd->inlay[2], (al * 0x20) / 128), 10);
        } else if (cd->fx == 2) {                                 /* arco-iris: fita e detalhe mudam de cor */
            int r, gg, bb;
            u8 c1[3], c2[3];
            hue3(mt * 0.006f, &r, &gg, &bb);          c1[0] = r; c1[1] = gg; c1[2] = bb;
            hue3(mt * 0.006f + 0.5f, &r, &gg, &bb);   c2[0] = r; c2[1] = gg; c2[2] = bb;
            cueSeg(200.0f, 214.0f, c1);
            cueSeg(232.0f, 237.0f, c2);
        } else if (cd->fx == 9) {                                 /* paises: faixas nas cores da bandeira */
            const u8 *fc[3];
            fc[0] = cd->wood; fc[1] = cd->butt; fc[2] = cd->inlay;
            for (k = 0; k < 6; k++) cueSeg(26.0f + k * 24.0f, 38.0f + k * 24.0f, fc[(k + mt / 45) % 3]);
            for (k = 0; k < 3; k++) {
                float u = fmodf(mt * 1.1f + k * 97.0f, 290.0f), tw2 = 0.5f + 0.5f * sinf(mt * 0.18f + k * 2.1f);
                cuePt(u, (k & 1) ? 1.5f : -1.5f, &ax, &ay);
                disc(ax, ay, 1.0f + tw2, CA(255, 255, 255, (al * (0x28 + (int)(0x40 * tw2))) / 128));
            }
        } else if (cd->fx == 11) {                                /* grinch: ponta verde brilhando e o coracao que cresce */
            float p = 0.5f + 0.5f * sinf(mt * 0.1f), hs = 3.0f + 3.0f * fabsf(sinf(mt * 0.05f));
            cuePt(0.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 4.0f + 3.0f * p, CA(150, 255, 90, (al * (0x18 + (int)(0x20 * p))) / 128), 10);
            cuePt(234.0f, 0.0f, &ax, &ay);
            discN(ax, ay, hs, CA(230, 40, 50, (al * 0x70) / 128), 10);
            discN(ax - 0.9f, ay - 1.0f, hs * 0.3f, CA(255, 255, 255, (al * 0x60) / 128), 6);
            for (k = 0; k < 3; k++) {
                float u = fmodf(mt * 1.1f + k * 97.0f, 290.0f), tw2 = 0.5f + 0.5f * sinf(mt * 0.18f + k * 2.1f);
                cuePt(u, (k & 1) ? 1.4f : -1.4f, &ax, &ay);
                disc(ax, ay, 1.0f + tw2, (k & 1) ? CA(255, 230, 70, (al * (0x30 + (int)(0x40 * tw2))) / 128) : CA(150, 255, 90, (al * (0x30 + (int)(0x40 * tw2))) / 128));
            }
        } else if (cd->fx == 12) {                                /* tridente: ponta turquesa, ondas correndo e detalhe dourado */
            float p = 0.5f + 0.5f * sinf(mt * 0.1f);
            cuePt(0.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 4.0f + 3.0f * p, CA(120, 240, 255, (al * (0x18 + (int)(0x20 * p))) / 128), 10);
            for (k = 0; k < 4; k++) {
                float u = fmodf(mt * 1.2f + k * 72.0f, 290.0f), wv = sinf(u * 0.09f - mt * 0.15f);
                cuePt(u, 2.6f * wv, &ax, &ay);
                disc(ax, ay, 1.4f, CA(170, 240, 255, (al * 0x70) / 128));
            }
            cuePt(234.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 3.6f, CA(255, 214, 90, (al * 0x70) / 128), 10);
        } else if (cd->fx == 13) {                                /* ovni: ponta verde brilhando e luzes de disco voador */
            float p = 0.5f + 0.5f * sinf(mt * 0.11f);
            cuePt(0.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 4.0f + 3.0f * p, CA(120, 255, 150, (al * (0x18 + (int)(0x20 * p))) / 128), 10);
            for (k = 0; k < 4; k++) {
                float u = fmodf(mt * 1.4f + k * 72.0f, 290.0f), tw2 = 0.5f + 0.5f * sinf(mt * 0.2f + k * 1.9f);
                cuePt(u, (k & 1) ? 1.6f : -1.6f, &ax, &ay);
                disc(ax, ay, 1.0f + tw2, (k & 1) ? CA(200, 130, 255, (al * (0x30 + (int)(0x40 * tw2))) / 128) : CA(120, 255, 150, (al * (0x30 + (int)(0x40 * tw2))) / 128));
            }
            cuePt(234.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 3.4f, CA(170, 255, 120, (al * 0x70) / 128), 10);
        } else if (cd->fx == 14) {                                /* robo: luzinhas de LED piscando e ponta amarela */
            float p = 0.5f + 0.5f * sinf(mt * 0.14f);
            cuePt(0.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 4.0f + 2.0f * p, CA(255, 200, 60, (al * (0x18 + (int)(0x20 * p))) / 128), 10);
            for (k = 0; k < 4; k++) {
                int on = (((mt / 18) + k) & 3) == 0;
                cuePt(40.0f + k * 52.0f, 0.0f, &ax, &ay);
                discN(ax, ay, 2.0f, on ? CA(255, 70, 60, (al * 0x78) / 128) : CA(70, 20, 20, (al * 0x60) / 128), 8);
            }
            cuePt(234.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 3.0f, ((mt / 24) & 1) ? CA(110, 255, 140, (al * 0x78) / 128) : CA(255, 200, 60, (al * 0x78) / 128), 8);
        } else if (cd->fx == 15) {                                /* varinha: estrelinhas roxas e douradas e ponta brilhante */
            float p = 0.5f + 0.5f * sinf(mt * 0.13f);
            cuePt(0.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 4.0f + 3.0f * p, CA(255, 240, 150, (al * (0x18 + (int)(0x28 * p))) / 128), 10);
            for (k = 0; k < 4; k++) {
                float u = fmodf(mt * 1.0f + k * 72.0f, 290.0f), tw2 = 0.5f + 0.5f * sinf(mt * 0.22f + k * 1.7f), sz = 1.5f + 2.0f * tw2;
                u64 sc = (k & 1) ? CA(255, 214, 90, (al * (0x38 + (int)(0x48 * tw2))) / 128) : CA(200, 140, 255, (al * (0x38 + (int)(0x48 * tw2))) / 128);
                cuePt(u, (k & 1) ? 3.0f : -3.0f, &ax, &ay);
                line(ax - sz, ay, ax + sz, ay, sc); line(ax, ay - sz, ax, ay + sz, sc);
            }
        } else if (cd->fx == 16) {                                /* gato: ponta rosa pulsando e bolinhas pulando */
            float p = 0.5f + 0.5f * sinf(mt * 0.16f);
            cuePt(0.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 4.0f + 2.5f * p, CA(255, 150, 190, (al * (0x18 + (int)(0x20 * p))) / 128), 10);
            for (k = 0; k < 3; k++) {
                float u = fmodf(mt * 0.9f + k * 100.0f, 290.0f), bn = fabsf(sinf(mt * 0.12f + k * 1.7f));
                cuePt(u, 2.0f + 3.0f * bn, &ax, &ay);
                disc(ax, ay, 1.6f, CA(255, 190, 215, (al * 0x70) / 128));
            }
        } else if (cd->fx == 18) {                                /* policial: sirene vermelha e azul piscando na ponta e luzes correndo */
            int rb2 = (mt / 8) & 1;
            float p = 0.5f + 0.5f * sinf(mt * 0.3f);
            cuePt(0.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 4.0f + 3.0f * p, rb2 ? CA(255, 50, 60, (al * 0x50) / 128) : CA(70, 130, 255, (al * 0x50) / 128), 10);
            for (k = 0; k < 3; k++) {
                float u = fmodf(mt * 0.9f + k * 97.0f, 290.0f);
                cuePt(u, (k & 1) ? 2.0f : -2.0f, &ax, &ay);
                disc(ax, ay, 1.4f, ((k + mt / 8) & 1) ? CA(255, 80, 90, (al * 0x70) / 128) : CA(110, 160, 255, (al * 0x70) / 128));
            }
        } else if (cd->fx == 17) {                                /* coveiro: ectoplasma verde, ponta de osso e cruzinha */
            float p = 0.5f + 0.5f * sinf(mt * 0.12f);
            cuePt(0.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 4.0f + 3.0f * p, CA(150, 255, 170, (al * (0x18 + (int)(0x20 * p))) / 128), 10);
            for (k = 0; k < 3; k++) {
                float u = fmodf(mt * 0.8f + k * 97.0f, 290.0f), tw2 = 0.5f + 0.5f * sinf(mt * 0.15f + k * 2.0f);
                cuePt(u, -2.0f - 2.0f * tw2, &ax, &ay);
                disc(ax, ay, 1.2f + tw2, CA(170, 255, 190, (al * (0x28 + (int)(0x40 * tw2))) / 128));
            }
        } else if (cd->fx == 10) {                                /* chipote: bola amarela pulsando e coracoes */
            float p = 0.5f + 0.5f * sinf(mt * 0.16f);
            cuePt(0.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 5.0f + 2.0f * p, CA(255, 214, 40, (al * 0x60) / 128), 12);
            discN(ax - 1.5f, ay - 1.7f, 1.6f, CA(255, 255, 255, (al * 0x70) / 128), 6);
            for (k = 0; k < 3; k++) {
                float u = fmodf(mt * 0.9f + k * 100.0f, 290.0f), bn = fabsf(sinf(mt * 0.12f + k * 1.7f));
                cuePt(u, 2.0f + 3.0f * bn, &ax, &ay);
                disc(ax, ay, 1.6f, CA(255, 214, 40, (al * 0x70) / 128));
            }
        } else if (cd->fx == 6) {                                 /* vampiro: ponta pulsando e gotas de sangue */
            float p = 0.5f + 0.5f * sinf(mt * 0.1f);
            cuePt(0.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 4.0f + 3.0f * p, CA(255, 30, 60, (al * (0x18 + (int)(0x20 * p))) / 128), 10);
            for (k = 0; k < 3; k++) {
                float dd = fmodf(mt * 0.5f + k * 9.0f, 14.0f);
                cuePt(24.0f + k * 62.0f, 2.8f + dd * 0.5f, &ax, &ay);
                disc(ax, ay, 1.7f - dd * 0.06f, CA(200, 10, 30, (al * 0x70) / 128));
            }
        } else if (cd->fx == 7) {                                 /* noel: listras de bengala e brilhos de neve */
            static const u8 WHT[3] = { 245, 245, 250 };
            for (k = 0; k < 7; k++) cueSeg(24.0f + k * 20.0f, 34.0f + k * 20.0f, WHT);
            for (k = 0; k < 4; k++) {
                float u = fmodf(mt * 1.2f + k * 75.0f, 290.0f), tw2 = 0.5f + 0.5f * sinf(mt * 0.2f + k * 1.9f);
                cuePt(u, (k & 1) ? 1.4f : -1.4f, &ax, &ay);
                disc(ax, ay, 1.0f + tw2, (k & 1) ? CA(255, 214, 80, (al * (0x30 + (int)(0x40 * tw2))) / 128) : CA(255, 255, 255, (al * (0x30 + (int)(0x40 * tw2))) / 128));
            }
        } else if (cd->fx == 8) {                                 /* hack: pacotes de dados ciano/magenta e falha */
            static const u8 HCY[3] = { 0, 255, 210 }, HMG[3] = { 255, 40, 190 };
            cuePt(0.0f, 0.0f, &ax, &ay);
            discN(ax, ay, 5.0f, CA(0, 255, 210, (al * 0x24) / 128), 10);
            for (k = 0; k < 5; k++) {
                float u = fmodf(mt * (2.0f + k * 0.5f) + k * 61.0f, 280.0f);
                cueSeg(u, u + 7.0f, (k & 1) ? HMG : HCY);
            }
            if ((mt / 40) % 5 == 0) cueSeg(60.0f, 72.0f, HMG);
        } else if (cd->fx == 5) {                                 /* brasileiro: faixas verde/amarelo/azul e estrelinhas */
            static const u8 BAZ[3] = {  0,  60, 170 }, BAM[3] = { 255, 223, 0 }, BVE[3] = { 0, 156, 59 }, BBR[3] = { 255, 255, 255 };
            int ph = (mt / 18) % 3;
            cueSeg(200.0f, 214.0f, ph == 0 ? BAM : (ph == 1 ? BVE : BAZ));
            cueSeg(232.0f, 237.0f, ph == 0 ? BBR : (ph == 1 ? BAM : BBR));
            for (k = 0; k < 4; k++) {
                float u = fmodf(mt * 1.5f + k * 72.0f, 290.0f), tw2 = 0.5f + 0.5f * sinf(mt * 0.2f + k * 1.7f);
                cuePt(u, 0.0f, &ax, &ay);
                if (k & 1) disc(ax, ay, 1.2f + tw2, CA(255, 223, 0, (al * (0x30 + (int)(0x40 * tw2))) / 128));
                else       disc(ax, ay, 1.2f + tw2, CA(60, 230, 110, (al * (0x30 + (int)(0x40 * tw2))) / 128));
            }
        } else if (cd->fx == 4) {                                 /* pistoleiro: brilho de bala + estrela de xerife */
            float u = fmodf(mt * 2.2f, 300.0f), p = 0.5f + 0.5f * sinf(mt * 0.15f);
            cuePt(u, 0.0f, &ax, &ay);
            discN(ax, ay, 2.4f, CA(255, 240, 180, (al * 0x60) / 128), 8);
            cuePt(u - 12.0f, 0.0f, &bx, &by);
            line(ax, ay, bx, by, CA(255, 225, 140, (al * 0x40) / 128));
            cuePt(234.0f, 0.0f, &ax, &ay);
            line(ax - 3.0f - 2.0f * p, ay, ax + 3.0f + 2.0f * p, ay, CA(255, 235, 150, (al * 0x70) / 128));
            line(ax, ay - 3.0f - 2.0f * p, ax, ay + 3.0f + 2.0f * p, CA(255, 235, 150, (al * 0x70) / 128));
        } else {                                                  /* faiscas correndo pelo taco */
            for (k = 0; k < 5; k++) {
                float u = fmodf(mt * 1.6f + k * 58.0f, 290.0f), tw2 = sinf(mt * 0.2f + k * 2.1f);
                float side = (k & 1) ? 1.2f : -1.2f;
                if (tw2 < 0) tw2 = -tw2;
                cuePt(u, side, &ax, &ay);
                disc(ax, ay, 1.0f + tw2, CA(255, 255, 255, (al * (0x30 + (int)(0x40 * tw2))) / 128));
            }
        }
    }
}

static void drawCue(float px, float py, float d0, int al, float a, int ci)
{
    drawCueRaw(px, py, d0, al, a, ci);
    if (ci == CUE_SECRETO) {                      /* energia girando em volta do taco */
        int k;
        for (k = 0; k < 14; k++) {
            float d = d0 + 6.0f + k * 13.0f, w = 5.0f * sinf(menuT * 0.2f + k * 0.9f);
            float x = px - cosf(a) * d - sinf(a) * w, y = py - sinf(a) * d + cosf(a) * w;
            discN(x, y, 3.6f, hueCol(menuT * 3.0f + k * 25.0f, 0x38), 8);
            discN(x, y, 1.4f, CA(255, 255, 255, 0x70), 6);
        }
    }
    fpCueOn = 0;
}

/* largura aproximada do texto da fonte (medida no emulador): ~24.5 px por letra em escala 1 */
#define FADV 24.5f
static float tw(float s, const char *t) { return strlen(t) * FADV * s; }

/* moldura fina (4 retangulos): nao tinge o interior da caixa */
static void frameR(float x1, float y1, float x2, float y2, float t, u64 c)
{
    rect(x1, y1, x2, y1 + t, c); rect(x1, y2 - t, x2, y2, c);
    rect(x1, y1 + t, x1 + t, y2 - t, c); rect(x2 - t, y1 + t, x2, y2 - t, c);
}

/* retangulo com os cantos cortados (3 faixas sem sobreposicao, para o alfa nao somar) */
static void cham(float x1, float y1, float x2, float y2, float c, u64 col)
{
    rect(x1 + c, y1, x2 - c, y1 + c, col);
    rect(x1, y1 + c, x2, y2 - c, col);
    rect(x1 + c, y2 - c, x2 - c, y2, col);
#if GFX_ROUND
    {   /* cantos arredondados: 2 triangulos por canto (arco de 90 graus em 2 passos) */
        const float k = 0.7071f;
        float cx[4] = { x1 + c, x2 - c, x1 + c, x2 - c }, cy[4] = { y1 + c, y1 + c, y2 - c, y2 - c };
        float sx[4] = { -1, 1, -1, 1 }, sy[4] = { -1, -1, 1, 1 };
        int i;
        for (i = 0; i < 4; i++) {
            float ax = cx[i] + sx[i] * c, ay = cy[i];
            float bx = cx[i] + sx[i] * c * k, by = cy[i] + sy[i] * c * k;
            float ex = cx[i], ey = cy[i] + sy[i] * c;
            tri(cx[i], cy[i], ax, ay, bx, by, col);
            tri(cx[i], cy[i], bx, by, ex, ey, col);
        }
    }
#endif
}

/* caixa do HUD: sombra, borda, vidro escuro em degrade, brilho no topo e cantos chanfrados */
static void hbox(float x1, float y1, float x2, float y2, u64 border, u64 fill)
{
    float c = 4.0f;
    int k;
    cham(x1 - 1.0f, y1 - 1.0f, x2 + 3.0f, y2 + 3.0f, c + 1.0f, GS_SETREG_RGBAQ(0, 0, 0, 0x14, 0x00));
    cham(x1 - 1.5f, y1 - 1.5f, x2 + 1.5f, y2 + 1.5f, c + 1.5f, border);
    cham(x1, y1, x2, y2, c, fill);
#if GFX_ROUND
    (void)k; gradV(x1, y1 + c, x2, y2 - c, CA(255, 255, 255, 0x0c), CA(0, 0, 0, 0x1c));   /* degrade suave */
#else
    for (k = 0; k < 4; k++) {                            /* degrade: mais claro em cima, escuro embaixo */
        float ya = y1 + c + (h - 2 * c) * k / 4.0f, yb = y1 + c + (h - 2 * c) * (k + 1) / 4.0f;
        rect(x1, ya, x2, yb, k < 2 ? CA(255, 255, 255, 0x08 - k * 3) : CA(0, 0, 0, 0x06 + (k - 2) * 8));
    }
#endif
    cham(x1, y1, x2, y2, c, CA(40, 70, 130, 0x1c));       /* verniz roxo (combina com os menus) */
    rect(x1 + c, y1, x2 - c, y1 + 1.0f, CA(255, 255, 255, 0x2c));
    rect(x1 + c, y2 - 1.0f, x2 - c, y2, CA(0, 0, 0, 0x30));
}

/* tecla + descricao; devolve a largura usada */
static float keycap(float x, float y, const char *k, const char *d, u64 kc, u64 dc)
{
    const float s = 0.36f;
    float kw = tw(s, k) + 12.0f;
    hbox(x, y, x + kw, y + 17, CA(120, 128, 146, 0x70), CA(38, 42, 56, 0x7c));
    text(x + 6, y + 4, s, kc, k);
    text(x + kw + 6, y + 4, s, dc, d);
    return kw + 6 + tw(s, d);
}

/* barra de forca (nova): medidor vertical em BLOCOS, como um marcador de LEDs. 20 blocos: verde (fraca) > amarelo > laranja > vermelho (maxima).
   Os blocos acendem de baixo para cima conforme a forca; o bloco do topo acende por partes (fica suave). Uma linha branca com setinhas marca a
   forca exata, tracinhos mostram 25/50/75% e o % aparece num mostrador embaixo, na cor da zona. Embaixo = 0%, em cima = 100%.
   Ao apertar X ela sobe e desce sozinha; X de novo dispara, O cancela. Depois da tacada volta a zero. */
static void pbZone(float t, int *r, int *g, int *b)
{
    if      (t < 0.40f) { *r = 70;  *g = 220; *b = 100; }       /* verde: tacada leve */
    else if (t < 0.70f) { *r = 250; *g = 226; *b = 60;  }       /* amarelo: media */
    else if (t < 0.88f) { *r = 255; *g = 146; *b = 30;  }       /* laranja: forte */
    else                { *r = 240; *g = 52;  *b = 52;  }       /* vermelho: maxima */
}

static void drawPowerBar(void)
{
    const float bx = 9.0f, bw = 20.0f, by0 = TY0, by1 = TY1, H = TY1 - TY0, gap = 2.0f;
    const int   NB = 20;
    const float bh = (H - gap * (NB - 1)) / NB;
    float lv = barLevel < 0.0f ? 0.0f : (barLevel > 1.0f ? 1.0f : barLevel);
    float ly = by1 - lv * H;
    int k, r, gg, b;
    char buf[16];

    hbox(bx - 5.0f, by0 - 5.0f, bx + bw + 5.0f, by1 + 5.0f, CA(226, 172, 44, 0xc0), CA(6, 8, 16, 0xa4));      /* caixa do medidor */
    for (k = 0; k < NB; k++) {                                        /* blocos (k = 0 e o de baixo) */
        float yb = by1 - k * (bh + gap), yt = yb - bh;
        float frac = (lv - (float)k / NB) * NB;                        /* quanto deste bloco esta aceso (0 a 1) */
        pbZone(((float)k + 0.5f) / NB, &r, &gg, &b);
        rect(bx, yt, bx + bw, yb, COL(28, 24, 36));                    /* bloco apagado */
        rect(bx, yt, bx + bw, yb, CA(r, gg, b, 0x26));                 /* com um toque da cor da zona */
        if (frac > 0.0f) {
            float lt = yb - bh * (frac > 1.0f ? 1.0f : frac);
            rect(bx, lt, bx + bw, yb, COL(r, gg, b));                  /* aceso */
            rect(bx, lt, bx + bw, lt + 1.5f, CA(255, 255, 255, 0x60)); /* brilho no gume */
            rect(bx + 2.0f, lt, bx + 4.0f, yb, CA(255, 255, 255, 0x2a));
            rect(bx + bw - 2.0f, lt, bx + bw, yb, CA(0, 0, 0, 0x28));
        }
    }
    for (k = 1; k <= 3; k++) {                                        /* tracinhos de 25 / 50 / 75% */
        float ty = by1 - H * k * 0.25f;
        rect(bx - 4.0f, ty - 0.5f, bx - 1.0f, ty + 0.5f, COL(226, 172, 44));
        rect(bx + bw + 1.0f, ty - 0.5f, bx + bw + 4.0f, ty + 0.5f, COL(226, 172, 44));
    }
    if (lv > 0.0f) {                                                  /* marcador da forca: linha branca + setinhas */
        rect(bx - 2.0f, ly - 2.0f, bx + bw + 2.0f, ly + 2.0f, CA(0, 0, 0, 0x70));
        rect(bx - 1.0f, ly - 1.0f, bx + bw + 1.0f, ly + 1.0f, COL(255, 255, 255));
        tri(bx - 1.0f, ly - 4.0f, bx - 1.0f, ly + 4.0f, bx + 4.0f, ly, COL(255, 236, 130));
        tri(bx + bw + 1.0f, ly - 4.0f, bx + bw + 1.0f, ly + 4.0f, bx + bw - 4.0f, ly, COL(255, 236, 130));
    }
    if (hackOn && state == S_AIM) {                                   /* HACK: marca a forca ideal */
        float hy = by1 - hackPow * H;
        rect(bx - 6, hy - 1.5f, bx + bw + 6, hy + 1.5f, COL(0, 255, 220));
        rect(bx + bw + 7, hy - 8, bx + bw + 11 + tw(0.26f, "IDEAL"), hy + 7, CA(0, 0, 0, 0xa0));
        text(bx + bw + 9, hy - 6, 0.26f, COL(0, 255, 220), "IDEAL");
    }
    pbZone(lv, &r, &gg, &b);
    hbox(2, 58, 40, 76, CA(226, 172, 44, 0x90), CA(8, 12, 22, 0x78));
    text(21.0f - tw(0.3f, "FORCA") * 0.5f, 63, 0.3f, COL(255, 235, 150), "FORCA");
    sprintf(buf, "%d%%", (int)(lv * 100 + 0.5f));
    hbox(4, by1 + 8, 38, by1 + 24, CA(r, gg, b, 0xa0), CA(8, 12, 22, 0x78));
    text(21.0f - tw(0.34f, buf) * 0.5f, by1 + 12, 0.34f, COL(r, gg, b), buf);
}

/* indicador de efeito (estilo 8 Ball Pool): bola branca com aro metalico; o ponto vermelho mostra o lado (L2/R2)
   e o rola/puxa (CIMA/BAIXO); PULO acende com TRIANGULO */
static void drawSpinIndicator(void)
{
    const float cx = 36.0f, cy = 406.0f, r = 13.0f;
    float px = cx + spinSel * (r - 5.0f), py = cy - spinV * (r - 5.0f);
    hbox(6, 387, 64, 445, CA(226, 172, 44, 0xa0), CA(6, 9, 18, 0x80));          /* painel do efeito / pulo (moldura dourada) */
    discN(cx, cy, r + 2.8f, COL(22,26,38), 20);                       /* aro: escuro, filete claro, escuro */
    discN(cx, cy, r + 1.8f, COL(232,184,64), 20);
    discN(cx, cy, r + 0.9f, COL(30,34,46), 20);
    discN(cx, cy, r, COL(176,178,184), 20);                           /* bola: base, corpo e brilho */
    discN(cx - r * 0.10f, cy - r * 0.10f, r * 0.90f, COL(228,228,226), 20);
    discN(cx - r * 0.18f, cy - r * 0.20f, r * 0.62f, COL(248,248,246), 16);
    discN(cx - r * 0.38f, cy - r * 0.42f, r * 0.20f, COL(255,255,255), 8);
    line(cx, cy - r + 1.5f, cx, cy + r - 1.5f, CA(190,60,60,0x78));  /* mira fina */
    line(cx - r + 1.5f, cy, cx + r - 1.5f, cy, CA(190,60,60,0x78));
    discN(cx, cy, r * 0.42f, CA(190,60,60,0x24), 14);              /* miolo da mira */
    discN(px, py, 4.0f, COL(255,255,255), 10);                        /* ponto: contorno branco + vermelho */
    discN(px, py, 3.0f, COL(214,34,40), 10);
    discN(px - 0.8f, py - 0.9f, 1.0f, COL(255,150,150), 6);
    text(8, 424, 0.3f, COL(255,226,150), "EFEITO");
    text(8, 435, 0.3f, jumpArm ? (((menuT / 10) & 1) ? COL(120,255,150) : COL(60,200,100)) : COL(95,100,112), "PULO");
}

/* giz do jogador da vez (canto inferior direito) */
static void drawChalkIndicator(void)
{
    const float x = 604.0f, y = 399.0f;
    float lv = chalk[cur];
    u64 fc;
    if (isBot()) return;
    hbox(601, 391, 636, 445, CA(70, 78, 96, 0x60), CA(8, 12, 22, 0x70));       /* painel do giz */
    fc = lv > 0.5f ? COL(110,230,130) : (lv > 0.25f ? COL(245,215,70) : COL(240,80,70));
    rect(x + 2, y + 2, x + 26, y + 18, COL(20,40,90));                /* cubo de giz */
    rect(x, y, x + 24, y + 16, COL(60,120,225));
    rect(x + 3, y + 3, x + 21, y + 8, COL(120,175,250));
    rect(x + 8, y + 10, x + 16, y + 14, COL(30,70,160));
    rect(x, y + 22, x + 24, y + 27, COL(40,42,52));
    rect(x, y + 22, x + 24 * lv, y + 27, fc);
    if (lv >= 0.25f || ((menuT / 15) & 1)) text(x + 1, y + 29, 0.3f, COL(200,200,205), "GIZ");
}

static float tipKey(float x, float y, const char *k, const char *l, u64 c1, u64 c2)
{ return tipsOn ? keycap(x, y, k, l, c1, c2) : 0.0f; }

static void drawChar(int id, float cx, float cy, float s, int mood, int t, int full);

/* HUD do topo (estilo novo): barra de vidro azul-marinho com 3 blocos: [retrato | nome, grupo e bolas] [placar e premio] [nome, grupo e bolas | retrato].
   Poucos primitivos de proposito (o HUD e redesenhado todo quadro): paineis em degrade, bolinhas leves e texto com a fonte do jogo.
   Quem joga fica com a borda mais clara e a setinha dourada do lado do placar acesa. */
static void hudText(float x, float y, float sc, u64 c, const char *t, float maxw);
#define HUD_Y1 3.0f
#define HUD_Y2 37.0f

/* painel de vidro escuro: borda de aco, degrade azul-marinho (mais claro em cima) e filete de luz no topo */
static void hudGlass(float x1, float y1, float x2, float y2, int lit)
{
    cham(x1 - 1.0f, y1 - 1.0f, x2 + 1.0f, y2 + 1.0f, 5.0f, lit ? COL(120, 150, 205) : COL(62, 82, 124));
    cham(x1, y1, x2, y2, 4.0f, COL(10, 16, 34));
    gradV(x1 + 3.0f, y1 + 1.0f, x2 - 3.0f, y2 - 1.0f, lit ? COL(30, 48, 88) : COL(24, 38, 72), COL(8, 13, 30));
    rect(x1 + 5.0f, y1 + 1.0f, x2 - 5.0f, y1 + 2.0f, CA(170, 200, 255, lit ? 0x40 : 0x24));
}

/* setinha dourada da borda de dentro (aponta para o placar) */
static void hudArrow(float x, float y, int dir, int lit)
{
    u64 c = lit ? COL(255, 205, 60) : COL(120, 98, 44);
    tri(x, y - 4.0f, x, y + 4.0f, x + dir * 4.5f, y, c);
}

/* IMAGENS DAS BOLAS DO HUD: cada bola (1 a 15) e desenhada uma vez em memoria (24x24, 16 amostras por pixel: borda lisa, numero nitido,
   brilho e sombra) e depois vira UM sprite por bola no HUD (antes eram ~10 primitivos). Refeita sozinha quando as cores/tema das bolas mudam. */
#define HB_T 24
#define HB_AW 128
static u32 hudAtlas[HB_AW * HB_AW] __attribute__((aligned(64)));
static GSTEXTURE hudTex;
static int useHud, hudKeyOk;
static unsigned hudKey;

static void hudBallRender(int id, int ox, int oy)
{
    const u8 *bc = BC[skinCol[id]];
    int stripe = skinStripe[id], num = skinNum[id], px, py, sx, sy;
    float R = num ? (id >= 10 ? 0.82f : (stripe ? 0.62f : 0.66f)) : 0.0f;
    for (py = 0; py < HB_T; py++)
        for (px = 0; px < HB_T; px++) {
            float ar = 0.0f, ag = 0.0f, ab = 0.0f;
            int n = 0;
            for (sy = 0; sy < 4; sy++)
                for (sx = 0; sx < 4; sx++) {
                    float u = ((px + (sx + 0.5f) * 0.25f) / HB_T) * 2.0f - 1.0f, v = ((py + (sy + 0.5f) * 0.25f) / HB_T) * 2.0f - 1.0f;
                    float nu = u / 0.94f, nv = v / 0.94f, d2 = nu * nu + nv * nv, nz, dif, wr, sh, cr, cg, cb, gl, rim;
                    if (d2 >= 1.0f) continue;
                    nz = sqrtf(1.0f - d2);
                    cr = bc[0]; cg = bc[1]; cb = bc[2];
                    if (stripe && fabsf(nv) > 0.52f) { cr = 246.0f; cg = 246.0f; cb = 240.0f; }
                    else if (stripe && fabsf(nv) > 0.47f) { cr *= 0.70f; cg *= 0.70f; cb *= 0.70f; }
                    if (num && d2 < R * R) {
                        float ik = digitInk(id, nu / (R * 0.97f), nv / (R * 0.97f));
                        cr = cg = cb = 250.0f - 236.0f * ik;
                    }
                    dif = nu * -0.42f + nv * -0.50f + nz * 0.76f;
                    wr = 0.5f + 0.5f * dif;
                    sh = 0.58f + 0.62f * wr * wr;
                    rim = (d2 - 0.78f) / 0.22f; if (rim < 0.0f) rim = 0.0f;
                    sh *= 1.0f - 0.42f * rim;
                    cr *= sh; cg *= sh; cb *= sh;
                    gl = 1.0f - sqrtf((nu + 0.40f) * (nu + 0.40f) + (nv + 0.44f) * (nv + 0.44f)) / 0.26f;
                    if (gl > 0.0f) { gl = gl * gl * 0.85f; cr += (255.0f - cr) * gl; cg += (255.0f - cg) * gl; cb += (255.0f - cb) * gl; }
                    ar += cr > 255.0f ? 255.0f : cr; ag += cg > 255.0f ? 255.0f : cg; ab += cb > 255.0f ? 255.0f : cb;
                    n++;
                }
            if (n > 0) hudAtlas[(oy + py) * HB_AW + ox + px] = (u32)(ar / n) | ((u32)(ag / n) << 8) | ((u32)(ab / n) << 16) | ((u32)(n * 8) << 24);   /* alfa: 16 amostras = 128 (opaco) */
            else hudAtlas[(oy + py) * HB_AW + ox + px] = (u32)(bc[0] / 3) | ((u32)(bc[1] / 3) << 8) | ((u32)(bc[2] / 3) << 16);   /* fora da bola: transparente, cor escura (sem franja clara) */
        }
}

static void initHudTex(void)
{
    memset(&hudTex, 0, sizeof(hudTex));
    hudTex.Width = HB_AW; hudTex.Height = HB_AW;
    hudTex.PSM = GS_PSM_CT32;
    hudTex.Mem = (void *)hudAtlas;
    hudTex.Filter = GS_FILTER_LINEAR;
    hudTex.Vram = gsKit_vram_alloc(g, gsKit_texture_size(HB_AW, HB_AW, GS_PSM_CT32), GSKIT_ALLOC_USERBUFFER);
    if (hudTex.Vram == GSKIT_ALLOC_ERROR) return;   /* sem VRAM: o HUD usa as bolinhas vetoriais */
    hudKeyOk = 0;
    useHud = 1;
}

static void hudTexSync(void)                          /* refaz as imagens so quando as cores/numeros das bolas mudaram */
{
    unsigned key = 2166136261u;
    int i;
    if (!useHud) return;
    for (i = 1; i < 16; i++) {
        const u8 *c = BC[skinCol[i]];
        key = (key ^ (unsigned)(skinCol[i] | (skinStripe[i] << 8) | (skinNum[i] << 9))) * 16777619u;
        key = (key ^ (unsigned)(c[0] | (c[1] << 8) | (c[2] << 16))) * 16777619u;
    }
    if (hudKeyOk && key == hudKey) return;
    for (i = 1; i < 16; i++) hudBallRender(i, (i % 4) * HB_T, (i / 4) * HB_T);
    gsKit_texture_upload(g, &hudTex);
    hudKey = key; hudKeyOk = 1;
}

/* bolinha do HUD: um sprite com a imagem pronta; sem VRAM cai no desenho vetorial (2 discos, listra em retangulo, numero com a fonte do jogo) */
static void hudBall(int id, float x, float y, float r)
{
    static const u8 WHT[3] = { 244, 244, 240 };
    int stripe = skinStripe[id], sv = aaLvl;
    const u8 *c = BC[skinCol[id]];
    if (useHud && id > 0 && id < 16) {
        float h = r / 0.94f, u0 = (float)((id % 4) * HB_T) + 0.5f, v0 = (float)((id / 4) * HB_T) + 0.5f;
        gsKit_prim_sprite_texture(g, &hudTex, x - h + OX, y - h + OY, u0, v0, x + h + OX, y + h + OY, u0 + HB_T - 1.0f, v0 + HB_T - 1.0f, 2, GS_SETREG_RGBAQ(128, 128, 128, 0x80, 0x00));
        return;
    }
    aaLvl = 0;                                              /* sem contorno AA: o HUD e pequeno e vive na tela o tempo todo */
    if (stripe) {
        discN(x, y, r, shade(WHT, 0.70f, 0), 12);
        discN(x, y, r * 0.92f, shade(WHT, 1.0f, 0), 12);
        rect(x - r * 0.80f, y - r * 0.42f, x + r * 0.80f, y + r * 0.42f, shade(c, 1.0f, 0));
    } else {
        discN(x, y, r, shade(c, 0.50f, 0), 12);
        discN(x, y, r * 0.90f, shade(c, 1.0f, 0), 12);
    }
    if (skinNum[id]) {
        char nb[4];
        float s = (id >= 10 ? 0.21f : 0.28f) * r / 6.0f;
        sprintf(nb, "%d", id);
        discN(x, y, r * (id >= 10 ? 0.90f : 0.64f), COL(248, 248, 244), 10);
        text(x - tw(s, nb) * 0.5f + 0.3f, y - 12.25f * legH(s), s, COL(20, 20, 26), nb);
    }
    discN(x - r * 0.38f, y - r * 0.40f, r * 0.18f, CA(255, 255, 255, 0x70), 6);   /* brilho */
    aaLvl = sv;
}

static void drawPlayerPanel(int pl)
{
    float x1 = pl == 0 ? 6.0f : 412.0f, x2 = x1 + 222.0f, y1 = HUD_Y1, y2 = HUD_Y2;
    float ax1 = pl == 0 ? x1 + 4.0f : x2 - 30.0f, ax2 = ax1 + 26.0f, ay1 = y1 + 4.0f, ay2 = y2 - 4.0f, acx = (ax1 + ax2) * 0.5f;
    float c0 = pl == 0 ? ax2 + 7.0f : x1 + 9.0f, c1 = pl == 0 ? x2 - 9.0f : ax1 - 7.0f;
    int act = (pl == cur), k, slots = gmode == GM_BR ? 4 : (gmode == GM_PARIMPAR ? 7 : 8);
    const char *nm = pname(pl);
    const char *gn = gmode == GM_BR ? BRC_NAME[colSel[pl]] :
                     gmode == GM_PARIMPAR ? (grp[pl] == 0 ? "PARES" : "IMPARES") :
                     (grp[pl] < 0 ? (gmode == GM_RACE ? raceTxt(pl) : "MESA ABERTA") : (grp[pl] == 0 ? "LISAS" : "LISTRADAS"));
    u64 side = pl == 0 ? COL(80,140,225) : COL(225,90,92);
    float rb = 6.4f, by = y1 + 25.0f, bx0 = c0 + 58.0f + rb, sp = (c1 - bx0 - rb) / (float)(slots - 1);
    int sv = aaLvl;
    if (sp > 15.0f) sp = 15.0f;

    hudGlass(x1, y1, x2, y2, act);
    if (pl == 0) shopFrameDraw(shEq[SC_MOLDURA], x1, y1, x2, y2);          /* LOJA: moldura */
    hudArrow(pl == 0 ? x2 - 6.0f : x1 + 2.0f, y1 + 17.0f, pl == 0 ? 1 : -1, act);

    /* retrato: moldura fina dourada, fundo na cor do jogador e o personagem */
    cham(ax1 - 1.5f, ay1 - 1.5f, ax2 + 1.5f, ay2 + 1.5f, 4.0f, act ? COL(214, 166, 52) : COL(120, 96, 44));
    cham(ax1, ay1, ax2, ay2, 3.0f, pl == 0 ? COL(26, 54, 104) : COL(78, 22, 28));
    aaLvl = 0;                                                              /* o personagem do HUD e desenhado sem contorno AA (muitos discos) */
    drawChar(charSel[pl], acx, ay1 + 17.0f, 0.24f, 0, menuT, 0);
    aaLvl = sv;
    rect(ax1 + 3.0f, ay2 - 2.0f, ax2 - 3.0f, ay2, side);
    if (curse[pl]) frameR(ax1 - 3.0f, ay1 - 3.0f, ax2 + 3.0f, ay2 + 3.0f, 2.0f, ((menuT / 10) & 1) ? CA(215, 150, 255, 0x90) : CA(150, 70, 230, 0x90));   /* MALDICAO */

    /* nome (grande, branco) e grupo (menor) */
    hudText(c0, y1 + 3.0f, 0.38f, act ? COL(255,255,255) : COL(190,198,214), nm, c1 - c0 - 34.0f);
    if (gmode == GM_BR) {
        const u8 *bc = BC0[BRC[colSel[pl]]];
        discN(c1 - 3.0f, y1 + 8.0f, 3.2f, shade(bc, 0.55f, 0), 10);
        discN(c1 - 3.0f, y1 + 8.0f, 2.6f, shade(bc, 1.0f, 0), 10);
    }
    hudText(c0, y1 + 20.0f, 0.24f, act ? COL(235,240,250) : COL(140,150,170), gn, 56.0f);
    if (pl == 0 && shEq[SC_TITULO] > 0 && !(act && turnSecs())) {                /* LOJA: titulo do jogador */
        const char *tt = SH_IT[SC_TITULO][shEq[SC_TITULO]].name;
        float room = 70.0f, w = tw(0.22f, tt);
        if (w > room) w = room;
        hudText(c1 - w, y1 + 5.0f, 0.22f, COL(255,215,70), tt, room);
    }

    if (act && turnSecs() && (mode == 1 || tourney || lgOn) && !isBot() && turnT >= 0 && state != S_ROLL && state != S_STRIKE) {
        int sec = (turnT + 59) / 60;
        float fr = (float)turnT / (float)(turnSecs() * 60);
        char tb[8];
        u64 tcol = sec <= 5 ? ((menuT / 8) & 1 ? COL(255,90,80) : COL(255,160,140)) : COL(255,255,255);
        if (fr < 0) fr = 0;
        if (fr > 1) fr = 1;
        sprintf(tb, "%dS", sec);
        text(c1 - tw(0.32f, tb), y1 + 4, 0.32f, tcol, tb);
        rect(x1 + 5, y2 - 3, x2 - 5, y2 - 1, CA(40, 44, 56, 0x90));
        rect(x1 + 5, y2 - 3, x1 + 5 + (x2 - x1 - 10) * fr, y2 - 1, sec <= 5 ? COL(255,90,80) : (fr < 0.5f ? COL(255,200,60) : COL(110,230,130)));
    } else {                                                                      /* barra verde: progresso do grupo (bolas ja encacapadas) */
        int tot = 0, left = 0, kk;
        if (grp[pl] >= 0 && gmode != GM_BR)
            for (kk = 0; kk < 7; kk++) {
                int id2 = gmode == GM_PARIMPAR ? (grp[pl] == 0 ? 2 + 2 * kk : 3 + 2 * kk) : (grp[pl] == 0 ? kk + 1 : kk + 9);
                if ((gmode == GM_MINI || gmode == GM_DUEL) && (id2 < 8 ? id2 : id2 - 8) > (gmode == GM_DUEL ? 2 : 3)) continue;
                tot++; if (b[id2].in) left++;
            }
        rect(x1 + 5, y2 - 3, x2 - 5, y2 - 1, CA(30, 36, 48, 0x90));
        if (tot > 0) rect(x1 + 5, y2 - 3, x1 + 5 + (x2 - x1 - 10) * (float)(tot - left) / (float)tot, y2 - 1, act ? COL(70, 215, 92) : COL(50, 150, 70));
        else if (act) rect(x1 + 5, y2 - 3, x2 - 5, y2 - 1, side);
    }

    if (vampOn(pl)) {                                    /* VAMPIRO: barra de sangue (3 gomos) logo abaixo do bloco */
        int full = blood[pl] >= BLOOD_MAX, q;
        float gw = (x2 - x1 - 8.0f) / 3.0f, pul = full ? (0.5f + 0.5f * sinf(menuT * 0.25f)) : 0.0f;
        for (q = 0; q < 3; q++) {
            float gx = x1 + 4.0f + q * gw;
            rect(gx, y2 + 4.0f, gx + gw - 2.0f, y2 + 9.0f, CA(30, 8, 14, 0xa0));
            if (q < blood[pl]) rect(gx, y2 + 4.0f, gx + gw - 2.0f, y2 + 9.0f, full ? COL(255, (int)(40 + 90 * pul), (int)(50 + 60 * pul)) : COL(200, 20, 44));
            if (q < blood[pl]) rect(gx, y2 + 4.0f, gx + gw - 2.0f, y2 + 5.5f, CA(255, 160, 170, 0x50));
        }
        if (full) text(x1 + 4.0f, y2 + 11.0f, 0.24f, COL(255, 110, 120), "SEDE DE SANGUE!");
    }

    /* bolas: fileira de bolinhas lisas e brilhantes */
    if (grp[pl] < 0) {                                   /* mesa aberta: casinhas vazias */
        for (k = 0; k < slots - 1; k++) {
            float bx = bx0 + k * sp;
            discN(bx, by, rb, CA(14, 22, 44, 0x90), 12);
            ring(bx, by, rb, CA(70, 86, 120, 0x70));
        }
        return;
    }
    for (k = 0; k < slots - (gmode == GM_BR || gmode == GM_PARIMPAR ? 0 : 1); k++) {
        int id = gmode == GM_PARIMPAR ? (grp[pl] == 0 ? 2 + 2 * k : 3 + 2 * k) : (grp[pl] == 0 ? k + 1 : k + 9);
        float bx = bx0 + k * sp;
        if ((gmode == GM_MINI || gmode == GM_DUEL) && (id < 8 ? id : id - 8) > (gmode == GM_DUEL ? 2 : 3)) continue;
        if (b[id].in) hudBall(id, bx, by, rb);
        else discN(bx, by, 1.8f, CA(90, 104, 134, 0x60), 8);
    }
    if (gmode != GM_BR && gmode != GM_PARIMPAR && countGroup(grp[pl]) == 0) {   /* so falta a bola 8 */
        float bx = bx0 + 7 * sp;
        if (act) ring(bx, by, rb + 1.5f, COL(255,215,60));
        hudBall(8, bx, by, rb);
    }
}

/* pilha de moedas douradas (como o pote do 8 Ball Pool) */
static void coinStack(float cx, float cy)
{
    static const float ox[3] = { -3.5f, 3.5f, 0.0f }, oy[3] = { 3.0f, 3.0f, -2.0f };
    int k;
    for (k = 0; k < 3; k++) {
        float x = cx + ox[k], y = cy + oy[k];
        cham(x - 4.5f, y - 2.5f, x + 4.5f, y + 3.5f, 1.8f, COL(116,74,8));        /* lateral */
        cham(x - 4.5f, y - 3.5f, x + 4.5f, y + 1.5f, 1.8f, COL(236,184,48));      /* face */
        rect(x - 2.5f, y - 2.5f, x + 2.5f, y - 1.5f, COL(255,238,160));           /* brilho */
    }
}

/* placar (centro do topo): bloco de vidro com "A : B" grande e, embaixo, a pilha de moedas com o premio de quem vencer */
static void drawScoreBoard(void)
{
    int *w = mode == 0 ? winsBot : winsVs;
    char buf[16];
    float s, x1 = 262.0f, x2 = 378.0f, y1 = HUD_Y1, y2 = HUD_Y2;
    hudGlass(x1, y1, x2, y2, tourney);
    if (tourney) {                                       /* torneio: mostra a fase em vez do placar */
        int left = tRounds - tRound;
        const char *rn = left >= 4 ? "OITAVAS" : (left == 3 ? "QUARTAS" : (left == 2 ? "SEMI" : "FINAL"));
        text(320 - tw(0.24f, "TORNEIO") * 0.5f, y1 + 4, 0.24f, COL(255,215,70), "TORNEIO");
        text(320 - tw(0.42f, rn) * 0.5f, y1 + 16, 0.42f, COL(255,255,255), rn);
        return;
    }
    if (training) {                                      /* treino: mostra quantas bolas faltam na mesa */
        int i, n = 0;
        for (i = 1; i < 16; i++) if (b[i].in) n++;
        sprintf(buf, "%d", n);
        text(320 - tw(0.22f, "TREINO") * 0.5f, y1 + 3, 0.22f, COL(255,215,70), "TREINO");
        text(320 - tw(0.5f, buf) * 0.5f, y1 + 11, 0.5f, COL(255,255,255), buf);
        text(320 - tw(0.2f, "BOLAS") * 0.5f, y1 + 26, 0.2f, COL(175,185,195), "BOLAS");
        return;
    }
    s = (w[0] > 9 || w[1] > 9) ? 0.4f : 0.58f;
    sprintf(buf, "%d : %d", w[0] > 99 ? 99 : w[0], w[1] > 99 ? 99 : w[1]);
    text(320 - tw(s, buf) * 0.5f, y1 + 3.0f + (s < 0.5f ? 3.0f : 0.0f), s, COL(255,255,255), buf);
    sprintf(buf, "+%d", prizeWin());
    {
        float tot = 18.0f + tw(0.28f, buf), x0 = 320.0f - tot * 0.5f;
        coinStack(x0 + 6.0f, y1 + 26.0f);
        text(x0 + 18.0f, y1 + 21.0f, 0.28f, COL(255,215,70), buf);          /* premio de quem vencer */
    }
}

/* texto que encolhe para caber em maxw pixels */
static void hudText(float x, float y, float sc, u64 c, const char *t, float maxw)
{
    float w = tw(sc, t);
    if (w > maxw && w > 0.0f) sc *= maxw / w;
    text(x, y, sc, c, t);
}

static void drawHUD(void)
{
    float x;
    int pl;
    hudTexSync();
    for (pl = 0; pl < (training ? 1 : 2); pl++) drawPlayerPanel(pl);
    drawScoreBoard();

    drawPowerBar();
    drawSpinIndicator();
    drawChalkIndicator();

    /* barra inferior: mensagem + teclas + taco equipado */
    hbox(70, 396, 598, 443, CA(226, 172, 44, 0x90), CA(6, 9, 18, 0x80));
    rect(76, 397, 596, 398.5f, CA(255, 236, 150, 0x30));                         /* filete de luz no topo */
    rect(70, 396, 74, 443, cur == 0 ? COL(80,140,225) : COL(225,90,92));          /* faixa na cor de quem joga */
    rect(74, 396, 598, 398, CA(255, 215, 60, 0x60));
    rect(74, 398, 448, 410, cur == 0 ? CA(80, 140, 225, 0x14) : CA(225, 90, 92, 0x14));
    rect(448, 401, 449, 438, CA(120, 130, 150, 0x40));                           /* divisoria: dicas | taco e poder */
    if (msgTimer > 0) {                                                          /* linha de cima: mensagem numa capsula dourada com icone */
        float msc = 0.38f, mw = tw(msc, msg), lx, cyc = 405.5f;
        msgTimer--;
        if (mw > 330.0f) msc *= 330.0f / mw;
        mw = tw(msc, msg); lx = 259.0f - (mw + 32.0f) * 0.5f;
        hbox(lx, 399, lx + mw + 32.0f, 412, CA(255, 200, 60, 0xb0), CA(34, 22, 4, 0x90));
        rect(lx + 2, 400, lx + mw + 30.0f, 401.5f, CA(255, 240, 170, 0x28));
        discN(lx + 10.0f, cyc, 4.8f, COL(30,22,6), 14);                           /* icone: bola dourada */
        discN(lx + 10.0f, cyc, 4.0f, COL(255,205,60), 14);
        discN(lx + 10.0f, cyc, 1.7f, COL(30,22,6), 8);
        discN(lx + 8.6f, cyc - 1.4f, 1.0f, COL(255,250,210), 6);
        text(lx + 20.0f, 401, msc, COL(255,238,120), msg);
    } else if (state == S_AIM && curse[cur]) {                                   /* MALDICAO sobre quem esta mirando */
        const char *ct = "AMALDICOADO: MIRA INVERTIDA!";
        text(259.0f - tw(0.34f, ct) * 0.5f, 402, 0.34f, ((menuT / 10) & 1) ? COL(215,150,255) : COL(150,70,230), ct);
    } else {
        char vt[40];
        float vw, vx0;
        u64 vc = (training || cur == 0) ? COL(80,140,225) : COL(225,90,92);
        if (training) strcpy(vt, "TREINO LIVRE"); else sprintf(vt, "VEZ: %s", pname(cur));
        vw = tw(0.26f, vt); vx0 = 259.0f - (vw + 24.0f) * 0.5f;                 /* ficha pequena com ponto pulsante na cor de quem joga */
        hbox(vx0, 400, vx0 + vw + 24.0f, 412, CA(80, 90, 110, 0x80), CA(10, 14, 26, 0x78));
        discN(vx0 + 9.0f, 406.0f, ((menuT / 24) & 1) ? 3.6f : 3.0f, vc, 12);
        discN(vx0 + 8.2f, 405.0f, 1.0f, COL(255,255,255), 6);
        text(vx0 + 17.0f, 402, 0.26f, COL(205,212,226), vt);
    }

    x = 80.0f;
    if (state == S_AIM && !isBot()) {
        if (charging) {
            x += tipKey(x, 421, "X", "DISPARAR", COL(255,230,60), COL(235,235,240)) + 16;
            tipKey(x, 421, "O", "CANCELAR", COL(255,230,60), COL(235,235,240));
        } else {
            if (tipsOn && ((menuT / 360) & 1)) {                    /* 2a pagina de dicas */
                x += tipKey(x, 421, "CIMA/BAIXO", "ROLA/PUXA", COL(255,230,60), COL(235,235,240)) + 14;
                x += tipKey(x, 421, "TRI", jumpArm ? "PULO LIGADO" : "PULO", COL(255,230,60), COL(235,235,240)) + 14;
                if (curAb() != AB_NONE) tipKey(x, 421, "O", "HABILIDADE", COL(0,255,200), COL(235,235,240));
            } else {
            x += tipKey(x, 421, "X", "FORCA", COL(255,230,60), COL(235,235,240)) + 14;
            if (chalk[cur] < 0.5f) {
                x += tipKey(x, 421, "QUAD", "GIZ", COL(110,200,255), COL(235,235,240)) + 14;
                tipKey(x, 421, "L2/R2", "EFEITO", COL(255,230,60), COL(235,235,240));
            } else {
                x += tipKey(x, 421, "L2/R2", "EFEITO", COL(255,230,60), COL(235,235,240)) + 14;
                tipKey(x, 421, "SELECT", "TACOS", COL(255,230,60), COL(235,235,240));
            }
            }
        }
    } else if (state == S_PLACE && !isBot()) {
        x += tipKey(x, 421, "SETAS", "MOVER", COL(255,230,60), COL(235,235,240)) + 14;
        tipKey(x, 421, "X", "CONFIRMAR", COL(255,230,60), COL(235,235,240));
    } else if (state == S_TAKE && !isBot()) {
        if (!takeBlind && !takeLow) x += tipKey(x, 421, "SETAS", "ESCOLHER BOLA", COL(255,230,60), COL(235,235,240)) + 14;
        tipKey(x, 421, "X", takeBlind ? "TIRAR A MENOR (SIRENE)" : (takeLow ? "TIRAR A MENOR BOLA" : "TIRAR DA MESA"), COL(255,230,60), COL(235,235,240));
    } else if (state == S_TAKE) {
        text(x, 425, 0.4f, COL(170,176,190), "RIVAL ESCOLHENDO UMA BOLA...");
    } else if (state == S_AIM || state == S_PLACE) {
        text(x, 425, 0.4f, COL(170,176,190), "VEZ DO RIVAL...");
    } else if (state == S_ROLL || state == S_STRIKE) {
        text(x, 425, 0.4f, COL(170,176,190), "AGUARDE AS BOLAS PARAREM...");
    }

    /* coluna da direita: poder (em cima) e taco equipado (embaixo) */
    if (state == S_AIM && !isBot() && curAb() == AB_COVEIRO && abilCD[cur] == 0) {   /* mini seletor do Coveiro */
        static const char *SH[3] = { "ENTERRO", "COVA", "RESSUSC." };
        int k;
        for (k = 0; k < 3; k++) {
            float x1 = 454.0f + k * 47.0f, y1 = 400.0f;
            int ok = graveWhy(k) == NULL, sel = graveOpen && graveSel == k;
            rect(x1, y1, x1 + 45.0f, y1 + 15.0f, sel ? CA(20, 50, 32, 0x80) : CA(14, 20, 34, 0x70));
            outlineRect(x1, y1, x1 + 45.0f, y1 + 15.0f, sel ? (ok ? COL(110,255,140) : COL(255,110,100)) : COL(80,88,100));
            text(x1 + 22.5f - tw(0.2f, SH[k]) * 0.5f, y1 + 4.0f, 0.2f, ok ? (sel ? COL(255,255,255) : COL(200,210,220)) : COL(100,106,118), SH[k]);
        }
    } else if (state == S_AIM && !isBot() && curAb() == AB_MARRETA && abilCD[cur] == 0) {   /* mini seletor do Chapolin */
        static const char *SH3[3] = { "CORNETA", "CHIQUI.", "BIONICA" };
        int k;
        for (k = 0; k < 3; k++) {
            float x1 = 454.0f + k * 47.0f, y1 = 400.0f;
            int ok = chWhy(k) == NULL, sel = chOpen && chSel == k;
            rect(x1, y1, x1 + 45.0f, y1 + 15.0f, sel ? CA(60, 44, 10, 0x80) : CA(14, 20, 34, 0x70));
            outlineRect(x1, y1, x1 + 45.0f, y1 + 15.0f, sel ? (ok ? COL(255,214,70) : COL(255,110,100)) : COL(80,88,100));
            text(x1 + 22.5f - tw(0.2f, SH3[k]) * 0.5f, y1 + 4.0f, 0.2f, ok ? (sel ? COL(255,255,255) : COL(200,210,220)) : COL(100,106,118), SH3[k]);
        }
        if (chOpen && chSel == 0 && abilArm) {
            char tb3[48];
            sprintf(tb3, "BOLA %d - QUADRADO TROCA O ALVO", copTgt);
            hudText(454.0f, 388.0f, 0.24f, COL(255,230,60), tb3, 150.0f);
        }
    } else if (state == S_AIM && !isBot() && curAb() == AB_POLICIAL && abilCD[cur] == 0) {   /* mini seletor do Policial */
        static const char *SH2[2] = { "ALGEMAS", "SIRENE" };
        int k;
        for (k = 0; k < 2; k++) {
            float x1 = 454.0f + k * 71.0f, y1 = 400.0f;
            int ok = copWhy(k) == NULL, sel = copOpen && copSel == k;
            rect(x1, y1, x1 + 69.0f, y1 + 15.0f, sel ? CA(20, 34, 70, 0x80) : CA(14, 20, 34, 0x70));
            outlineRect(x1, y1, x1 + 69.0f, y1 + 15.0f, sel ? (ok ? COL(110,160,255) : COL(255,110,100)) : COL(80,88,100));
            text(x1 + 34.5f - tw(0.2f, SH2[k]) * 0.5f, y1 + 4.0f, 0.2f, ok ? (sel ? COL(255,255,255) : COL(200,210,220)) : COL(100,106,118), SH2[k]);
        }
        if (copOpen && copSel == 0 && abilArm) {
            char tb3[48];
            sprintf(tb3, "BOLA %d - QUADRADO TROCA O ALVO", copTgt);
            hudText(454.0f, 388.0f, 0.24f, COL(255,230,60), tb3, 150.0f);
        }
    } else if (state == S_AIM && !isBot() && curAb() == AB_ILUSIONISTA && abilCD[cur] == 0) {   /* mini seletor do Ilusionista */
        int k;
        for (k = 0; k < 3; k++) {
            float x1 = 454.0f + k * 47.0f, y1 = 400.0f;
            int ok = ilWhy(k) == NULL, sel = ilOpen && ilSel == k;
            rect(x1, y1, x1 + 45.0f, y1 + 15.0f, sel ? CA(50, 20, 70, 0x80) : CA(14, 20, 34, 0x70));
            outlineRect(x1, y1, x1 + 45.0f, y1 + 15.0f, sel ? (ok ? COL(200,110,255) : COL(255,110,100)) : COL(80,88,100));
            text(x1 + 22.5f - tw(0.2f, IL_NAME[k]) * 0.5f, y1 + 4.0f, 0.2f, ok ? (sel ? COL(255,255,255) : COL(200,210,220)) : COL(100,106,118), IL_NAME[k]);
        }
        if (ilOpen && ilSel <= 1 && abilArm) {
            char tb3[56];
            if (ilSel == 0) sprintf(tb3, "BOLA %d - QUADRADO TROCA, X TELEPORTA", ilTgt);
            else            sprintf(tb3, "BOLA %d - QUADRADO TROCA O ALVO", copTgt);
            hudText(454.0f, 388.0f, 0.24f, COL(210,140,255), tb3, 150.0f);
        }
    } else if (state == S_AIM && !isBot() && curAb() == AB_CONSTRUTOR && abilCD[cur] == 0) {   /* mini seletor do Construtor */
        static const char *SH4[2] = { "PAREDE", "ENTULHO" };
        int k;
        for (k = 0; k < 2; k++) {
            float x1 = 454.0f + k * 71.0f, y1 = 400.0f;
            int ok = conWhy(k) == NULL, sel = conOpen && conSel == k;
            rect(x1, y1, x1 + 69.0f, y1 + 15.0f, sel ? CA(70, 40, 10, 0x80) : CA(14, 20, 34, 0x70));
            outlineRect(x1, y1, x1 + 69.0f, y1 + 15.0f, sel ? (ok ? COL(255,170,50) : COL(255,110,100)) : COL(80,88,100));
            text(x1 + 34.5f - tw(0.2f, SH4[k]) * 0.5f, y1 + 4.0f, 0.2f, ok ? (sel ? COL(255,255,255) : COL(200,210,220)) : COL(100,106,118), SH4[k]);
        }
        if (conOpen && conSel == 0 && abilArm) {
            char tb3[48];
            sprintf(tb3, "BOLA %d - QUADRADO TROCA O ALVO", copTgt);
            hudText(454.0f, 388.0f, 0.24f, COL(255,170,50), tb3, 150.0f);
        }
    } else if (state == S_AIM && !isBot() && curAb() != AB_NONE) {                  /* indicador do poder */
        char ab[40];
        u64 ac;
        if (hackOn)                 { sprintf(ab, "HACK %d/%d  O: OUTRA", hCandI + 1, hCandN); ac = COL(0,255,220); }
        else if (curAb() == AB_COVEIRO && graveOpen && !abilArm) { sprintf(ab, "%s INDISPONIVEL", GV_NAME[graveSel]); ac = COL(255,120,110); }
        else if (abilArm)           { sprintf(ab, "%s ARMADO!", abLabel(curAb())); ac = COL(110,255,140); }
        else if (abilCD[cur] > 0)   { sprintf(ab, "%s: %d", AB_NAME[curAb()], abilCD[cur]); ac = COL(150,155,170); }
        else                        { sprintf(ab, "O: %s", abLabel(curAb())); ac = COL(255,230,60); }
        rect(454, 400, 594, 415, CA(14, 20, 34, 0x70));
        outlineRect(454, 400, 594, 415, ac);
        hudText(458.0f, 403.0f, 0.28f, ac, ab, 132.0f);
    }
    if (state == S_AIM || state == S_CUES) {                                      /* taco equipado */
        const CueDef *cd = &CUES[curCue()];
        rect(454, 420, 594, 438, CA(14, 20, 34, 0x70));
        outlineRect(454, 420, 594, 438, COL(80,88,100));
        rect(458, 423, 464, 435, COL(cd->tip[0], cd->tip[1], cd->tip[2]));
        hudText(470.0f, 425.0f, 0.34f, COL(215,220,230), cd->name, 120.0f);
    }
}

static void tri(float x1, float y1, float x2, float y2, float x3, float y3, u64 c)
{
#if CAM_3D
    if (camOn) {
        float s;
        if (camFP) { FPV v[3] = { {x1, y1, c}, {x2, y2, c}, {x3, y3, c} }; fpPoly(v, 3, 0); return; }
        pj(x1, y1, &x1, &y1, &s); pj(x2, y2, &x2, &y2, &s); pj(x3, y3, &x3, &y3, &s);
    }
#endif
    gsKit_prim_triangle(g, x1+OX, y1+OY, x2+OX, y2+OY, x3+OX, y3+OY, 1, c);
}
/* ---------- caricaturas (10 personagens, desenhadas com formas) ---------- */
#define NCHARS 21
#define CH_MEU 18                    /* personagem criado pelo jogador */
#define CPI 3.14159265f
static const char *CHAR_NAME[NCHARS] = { "PINGUIM", "ROBO", "PIRATA", "NINJA", "ALIEN",
                                         "COWBOY", "VAMPIRO", "MAGO", "VIKING", "GATO", "CHAPOLIN", "HACKER", "PAPAI NOEL", "MESTRE DO TEMPO", "GRINCH", "POSEIDON", "COVEIRO", "POLICIAL", "MEU PERSONAGEM", "CONSTRUTOR", "ILUSIONISTA" };

/* kit de cada personagem (para o modo historia e para o catalogo): taco e mesa. -1 = nao tem */
static const int CHAR_CUE[NCHARS] = {  7, 27, 11, 10, 26, 12, 14, 28,  6, 29, 17, 16, 15, 18, 24, 25, 30, 31, -1, 33, 34 };
static const int CHAR_TAB[NCHARS] = {  8,  6,  2,  5,  9, 15, 18, 16,  7, 13, 21, 20, 19, 22, 23, 24, 25, 26, -1, -1, -1 };
static int cueChar(int c) { int i; for (i = 0; i < NCHARS; i++) if (CHAR_CUE[i] == c) return i; return -1; }
static int effTable(void) { if (tableAuto && CHAR_TAB[charSel[0]] >= 0) return CHAR_TAB[charSel[0]]; return tableRandom ? (menuT / 150) % NTABLES : tableSel; }

static void ell(float cx, float cy, float rx, float ry, u64 c)
{
    int i, n = 16;
    const float *t;
#if GFX_HQ
    {   /* mais lados nas elipses grandes (rosto e corpo dos personagens): sem facetas */
        float mx = fabsf(rx) > fabsf(ry) ? fabsf(rx) : fabsf(ry);
        n = (int)(3.4f * sqrtf(mx) + 6.0f);
        if (n < 12) n = 12;
        if (n > 40) n = 40;
    }
#endif
    t = circ(n);
    for (i = 0; i < n; i++)
        tri(cx, cy, cx + t[2*i] * rx, cy + t[2*i+1] * ry, cx + t[2*i+2] * rx, cy + t[2*i+3] * ry, c);
#if GFX_AA
    if (aaLvl >= 2 && ALPHA_OF(c) == 0x80 && (fabsf(rx) > 2.4f || fabsf(ry) > 2.4f))
        for (i = 0; i < n; i++)
            line(cx + t[2*i] * rx, cy + t[2*i+1] * ry, cx + t[2*i+2] * rx, cy + t[2*i+3] * ry, c);
#endif
}

/* fatia de elipse (a0..a1 em rad; y cresce para baixo: 0..PI = metade de baixo, PI..2PI = metade de cima) */
static void slice(float cx, float cy, float rx, float ry, float a0, float a1, u64 c)
{
    int i, n = 10;
#if GFX_HQ
    {   float mx = fabsf(rx) > fabsf(ry) ? fabsf(rx) : fabsf(ry); n = (int)(2.2f * sqrtf(mx) + 4.0f); if (n < 10) n = 10; if (n > 28) n = 28; }
#endif
    for (i = 0; i < n; i++) {
        float p0 = a0 + (a1 - a0) * i / n, p1 = a0 + (a1 - a0) * (i + 1) / n;
        tri(cx, cy, cx + cosf(p0) * rx, cy + sinf(p0) * ry, cx + cosf(p1) * rx, cy + sinf(p1) * ry, c);
    }
}

static void arcL(float cx, float cy, float rx, float ry, float a0, float a1, float w, u64 c)
{
    int i, n = 8;
    for (i = 0; i < n; i++) {
        float p0 = a0 + (a1 - a0) * i / n, p1 = a0 + (a1 - a0) * (i + 1) / n;
        beam(cx + cosf(p0) * rx, cy + sinf(p0) * ry, cx + cosf(p1) * rx, cy + sinf(p1) * ry, w, c);
    }
}

static void star4(float x, float y, float r, u64 c)
{
    quad(x, y - r, x + r * 0.32f, y, x, y + r, x - r * 0.32f, y, c);
    quad(x - r, y, x, y - r * 0.32f, x + r, y, x, y + r * 0.32f, c);
}

/* ====================== PERSONAGENS (estilo adulto: proporcoes reais, cores sobrias, movimento sutil) ====================== */

typedef struct { float r, g, b; int a; } PRgb;
static PRgb PRGBA(float r, float g, float b, int a) { PRgb c; c.r = r; c.g = g; c.b = b; c.a = a; return c; }
static PRgb PRGB(float r, float g, float b) { return PRGBA(r, g, b, 0x80); }
static PRgb rmix(PRgb a, PRgb b, float t) { return PRGBA(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a); }
static PRgb rdk(PRgb a, float f) { return PRGBA(a.r * f, a.g * f, a.b * f, a.a); }
static PRgb ral(PRgb a, int al) { a.a = al; return a; }
static int cOln;                                                 /* 1 = passada de CONTORNO: so as formas grandes, em cor escura (silhueta do personagem) */
static int charOln;                                              /* menus ligam: desenha o contorno escuro em volta do personagem (visual de jogo) */
static u64 RCOL(PRgb c)
{
    if (cOln) return c.a >= 0x60 ? CA(10, 8, 18, 0x80) : CA(0, 0, 0, 0);
    int r = c.r < 0 ? 0 : (c.r > 255 ? 255 : (int)c.r), g = c.g < 0 ? 0 : (c.g > 255 ? 255 : (int)c.g), b = c.b < 0 ? 0 : (c.b > 255 ? 255 : (int)c.b);
    return CA(r, g, b, c.a);
}

/* contexto do personagem sendo desenhado: origem (centro da cabeca), escala, humor, relogio */
static float cX0, cY0, cX, cY, cS, cHX, cHY, cBr, cSh, cYMax;
static float bustYMax = 25.0f;                                   /* busto: ate que altura (unidades do personagem) o corpo e desenhado; a carta do menu usa mais, para mostrar os bracos */
#define CUT_V (cFull ? 22.0f : cYMax - 3.0f)                      /* busto (avatar): ate onde o corpo aparece abaixo da cabeca (22 com o corte padrao de 25; no corpo inteiro continua 22) */
static int cMood, cT, cFull, cBlink;
#define LX(v) (cX + (v) * cS)
#define LY(v) (cY + (v) * cS)
#define LZ(v) ((v) * cS)
static void setHead(int on) { cX = cX0 + (on ? cHX * cS : 0.0f); cY = cY0 + (on ? cHY * cS : 0.0f); }

static void lE(float x, float y, float rx, float ry, PRgb c)
{
    int i, n = (rx * cS > 7.0f || ry * cS > 7.0f) ? 14 : 8;
    const float *t = circ(n);
    u64 col = RCOL(c);
    if (cOln && (c.a < 0x60 || (rx < ry ? ry : rx) * cS < 4.0f)) return;      /* contorno: so formas grandes */
#if GFX_ROUND
    if (!cOln && (rx * cS > 2.5f || ry * cS > 2.5f)) {      /* esfera: luz vindo de cima-esquerda, centro claro e borda escura */
        u64 cc = RCOL(rdk(c, 1.10f)), cv[17];
        for (i = 0; i <= n; i++) cv[i] = RCOL(rdk(c, 0.94f + 0.12f * (-0.55f * t[2*i] - 0.85f * t[2*i+1])));
        for (i = 0; i < n; i++)
            triG(LX(x), LY(y), LX(x + t[2*i] * rx), LY(y + t[2*i+1] * ry), LX(x + t[2*i+2] * rx), LY(y + t[2*i+3] * ry), cc, cv[i], cv[i+1]);
        return;
    }
#endif
    for (i = 0; i < n; i++)
        tri(LX(x), LY(y), LX(x + t[2*i] * rx), LY(y + t[2*i+1] * ry), LX(x + t[2*i+2] * rx), LY(y + t[2*i+3] * ry), col);
}
static void lD(float x, float y, float r, PRgb c) { lE(x, y, r, r, c); }
static void lB(float x1, float y1, float x2, float y2, float w, PRgb c) { if (cOln && (c.a < 0x60 || LZ(w) < 3.2f)) return; beam(LX(x1), LY(y1), LX(x2), LY(y2), LZ(w), RCOL(c)); }
static void lR(float x1, float y1, float x2, float y2, PRgb c) { if (cOln) return; rect(LX(x1), LY(y1), LX(x2), LY(y2), RCOL(c)); }
static void lQ(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, PRgb c)
{ if (cOln) return; quad(LX(x1), LY(y1), LX(x2), LY(y2), LX(x3), LY(y3), LX(x4), LY(y4), RCOL(c)); }
static void lT(float x1, float y1, float x2, float y2, float x3, float y3, PRgb c)
{ if (cOln) return; tri(LX(x1), LY(y1), LX(x2), LY(y2), LX(x3), LY(y3), RCOL(c)); }
/* poligono (convexo ou em estrela) a partir do centro; mir = 1 desenha tambem o espelho (x -> -x) */
static void lP(const float *p, int n, PRgb c, int mir)
{
    float mx = 0.0f, my = 0.0f;
    int i, m;
    u64 col = RCOL(c);
    float y0 = 1e9f, y1 = -1e9f;
    for (i = 0; i < n; i++) { mx += p[2*i]; my += p[2*i+1]; if (p[2*i+1] < y0) y0 = p[2*i+1]; if (p[2*i+1] > y1) y1 = p[2*i+1]; }
    mx /= n; my /= n;
    if (cOln) {                                                  /* contorno: poligono liso, so se for grande */
        float xr = 0.0f;
        if (c.a < 0x60) return;
        if ((y1 - y0) * cS < 5.0f) { for (i = 0; i < n; i++) if (fabsf(p[2*i]) > xr) xr = fabsf(p[2*i]); if (xr * cS < 5.0f) return; }
    }
    for (m = 0; m <= mir; m++) {
        float sg = m ? -1.0f : 1.0f;
        for (i = 0; i < n; i++) {
            int j = (i + 1) % n;
            float yi = p[2*i+1] > cYMax ? cYMax : p[2*i+1], yj = p[2*j+1] > cYMax ? cYMax : p[2*j+1];      /* busto: barbas e mantos cortam em cYMax */
#if GFX_ROUND
            if (cOln) tri(LX(sg * mx), LY(my > cYMax ? cYMax : my), LX(sg * p[2*i]), LY(yi), LX(sg * p[2*j]), LY(yj), col);
            else {   /* volume: claro em cima, escuro embaixo, centro um pouco mais claro */
                float hh = (y1 - y0) > 0.01f ? (y1 - y0) : 1.0f;
                u64 cm = RCOL(rdk(c, 1.06f));
                u64 ci = RCOL(rdk(c, 1.08f - 0.24f * (p[2*i+1] - y0) / hh));
                u64 cj = RCOL(rdk(c, 1.08f - 0.24f * (p[2*j+1] - y0) / hh));
                triG(LX(sg * mx), LY(my > cYMax ? cYMax : my), LX(sg * p[2*i]), LY(yi), LX(sg * p[2*j]), LY(yj), cm, ci, cj);
            }
#else
            tri(LX(sg * mx), LY(my > cYMax ? cYMax : my), LX(sg * p[2*i]), LY(yi), LX(sg * p[2*j]), LY(yj), col);
#endif
        }
    }
    (void)col;
}
#define POLY(c, mir, ...) do { const float _p[] = { __VA_ARGS__ }; lP(_p, (int)(sizeof(_p) / sizeof(_p[0]) / 2), c, mir); } while (0)

/* ---- cabeca humana: cranio, mandibula, orelhas, sombra lateral ---- */
static void headR(PRgb sk, float jaw)
{
    PRgb d = rdk(sk, 0.78f), l = rmix(sk, PRGB(255, 245, 230), 0.25f);
    lE(-9.4f, 0.8f, 1.9f, 3.0f, d); lE(9.4f, 0.8f, 1.9f, 3.0f, d);                     /* orelhas */
    {
        float j = jaw;
        float p[] = { 0.0f, -11.2f, 6.0f, -10.2f, 9.0f, -5.5f, 9.4f, 0.0f, 8.2f * 1, 5.5f, 5.2f * j, 9.8f, 0.0f, 11.4f,
                      -5.2f * j, 9.8f, -8.2f, 5.5f, -9.4f, 0.0f, -9.0f, -5.5f, -6.0f, -10.2f };
#if GFX_ROUND
        {   /* contorno escuro suave (cabeca ligeiramente maior atras) */
            float q[24]; int i;
            for (i = 0; i < 12; i++) { q[2*i] = p[2*i] * 1.07f; q[2*i+1] = p[2*i+1] * 1.06f; }
            lP(q, 12, ral(rdk(sk, 0.32f), 0x70), 0);
        }
#endif
        lP(p, 12, sk, 0);
    }
    POLY(ral(d, 0x58), 0, 3.0f, -10.4f, 9.0f, -5.5f, 9.4f, 0.0f, 8.2f, 5.5f, 5.0f, 9.8f, 1.8f, 11.2f, 3.4f, 4.0f, 2.4f, -3.0f);   /* lado da sombra */
    lE(-3.5f, -6.5f, 3.4f, 1.8f, ral(l, 0x40));                                          /* brilho da testa */
#if GFX_ROUND
    lE(-5.6f, 4.2f, 2.5f, 1.6f, PRGBA(235, 105, 105, 0x1c)); lE(5.6f, 4.2f, 2.5f, 1.6f, PRGBA(235, 105, 105, 0x1c));   /* bochechas */
#endif
}

static void eyesR(float ey, float dx, float w, PRgb iris, PRgb lid)
{
    int k;
    float sq = cMood == 1 ? 0.78f : 1.0f, lk = cMood == 2 ? 0.9f : 0.0f;
    for (k = -1; k <= 1; k += 2) {
        float ex = k * dx;
        if (cBlink) { lB(ex - w, ey + 0.4f, ex + w, ey + 0.4f, 1.0f, lid); continue; }
        lE(ex, ey, w, w * 0.46f * sq, PRGB(238, 236, 232));
        lD(ex + k * -0.2f, ey + lk * 0.3f, w * 0.48f * sq + 0.2f, iris);
        lD(ex + k * -0.2f, ey + lk * 0.3f, w * 0.22f, PRGB(10, 8, 8));
#if GFX_ROUND
        lD(ex + k * -0.2f + w * 0.16f, ey + lk * 0.3f - w * 0.14f, w * 0.12f, PRGBA(255, 255, 255, 0x78));   /* brilho no olho */
#endif
        lB(ex - w * 1.05f, ey - w * 0.42f * sq, ex + w * 1.05f, ey - w * 0.5f * sq, 1.0f, lid);       /* palpebra superior */
        lB(ex - w * 0.8f, ey + w * 0.5f * sq, ex + w * 0.8f, ey + w * 0.5f * sq, 0.5f, ral(rdk(lid, 0.9f), 0x50));
    }
}
static void browsR(float by, float dx, float th, PRgb c)
{
    int k;
    for (k = -1; k <= 1; k += 2) {
        float x1 = k * (dx - 3.3f), x2 = k * (dx + 3.3f), y1 = by, y2 = by - 0.6f;
        if (cMood == 2) { y1 = by - 1.8f; y2 = by + 0.2f; }               /* triste: ponta interna sobe */
        else if (cMood == 1 && k > 0) { y1 = by + 0.2f; y2 = by - 1.6f; }  /* confiante: uma sobrancelha mais alta */
        lB(x1, y1, x2, y2, th, c);
    }
}
static void noseR(PRgb sk)
{
    PRgb d = rdk(sk, 0.72f);
    lB(0.4f, -1.5f, 1.0f, 3.2f, 1.0f, ral(d, 0x70));
    lE(0.2f, 3.6f, 2.0f, 1.0f, ral(d, 0x70));
    lD(-0.9f, 3.7f, 0.45f, ral(rdk(sk, 0.4f), 0x90)); lD(1.4f, 3.7f, 0.45f, ral(rdk(sk, 0.4f), 0x90));
}
static void mouthR(float my, float w, PRgb lip)
{
    float yl = my, yr = my, ym = my + 0.3f;
    if (cMood == 1) { yl = my + 0.2f; yr = my - 1.0f; }
    else if (cMood == 2) { yl = my + 0.9f; yr = my + 0.9f; ym = my - 0.2f; }
    lB(-w, yl, 0.0f, ym, 0.9f, lip);
    lB(0.0f, ym, w, yr, 0.9f, lip);
    lB(-w * 0.55f, my + 1.6f, w * 0.55f, my + 1.6f, 0.8f, ral(rdk(lip, 0.8f), 0x40));           /* labio inferior */
}
static void stubble(PRgb sk, int a)                                                                  /* barba por fazer */
{
    POLY(ral(rdk(sk, 0.42f), a), 0, -8.4f, 2.0f, -7.8f, 6.0f, -4.8f, 9.8f, 0.0f, 11.3f, 4.8f, 9.8f, 7.8f, 6.0f, 8.4f, 2.0f, 4.5f, 5.0f, 0.0f, 3.8f, -4.5f, 5.0f);
}

static PRgb bArm; static int bArmOn;                                               /* bracos de outra cor (ex.: bracos nus) */
/* ---- bracos (corpo inteiro). rolled=1: manga arregacada (antebraco de pele). Com CHAR_DETAIL: punho, dobra do cotovelo, brilho e dedos ---- */
#ifndef CHAR_DETAIL
#define CHAR_DETAIL 1                                                              /* 1 = mais detalhes nos personagens; 0 = visual mais leve */
#endif
static void armsR(PRgb top, PRgb topD, PRgb skin, float bb, int rolled)
{
    int k;
    float shy = 17.0f + cSh;
    if (!cFull) return;
    for (k = -1; k <= 1; k += 2) {
        float sx = k * 17.6f * bb, sy = shy + 3.0f, ex, ey, hx, hh;
        PRgb ac = bArmOn ? bArm : top, fc = rolled ? rdk(skin, 0.94f) : (bArmOn ? ac : rmix(top, topD, 0.35f));
        if (cMood == 1) { ex = k * 19.5f * bb; ey = 37.0f; hx = -k * 6.0f; hh = 33.0f + (k > 0 ? 3.0f : 0.0f); }
        else if (cMood == 2) { ex = k * 19.0f * bb; ey = 38.0f; hx = k * 16.0f * bb; hh = 57.0f; }
        else { ex = k * 20.0f * bb; ey = 38.0f; hx = k * 18.0f * bb; hh = 55.0f; }
        lB(sx, sy, ex, ey, 7.6f, ac); lD(ex, ey, 3.8f, rolled ? ac : fc);
        lB(ex, ey, hx, hh, 6.6f, fc);
#if CHAR_DETAIL
        {   float dx = hx - ex, dy = hh - ey, L = sqrtf(dx * dx + dy * dy) + 0.001f, ux = dx / L, uy = dy / L;
            lB(sx - ux * 0.0f + 0.8f * k, sy + 1.0f, ex + 0.8f * k, ey - 1.0f, 1.4f, ral(rmix(ac, PRGB(255, 255, 255), 0.30f), 0x50));      /* luz na manga */
            lB(ex - ux * 1.5f + 0.6f, ey - uy * 1.5f, ex + ux * 1.5f - 0.6f, ey + uy * 1.5f, 0.7f, ral(rdk(ac, 0.45f), 0x80));               /* dobra do cotovelo */
            lB(ex + dx * 0.78f - uy * 3.1f, ey + dy * 0.78f + ux * 3.1f, ex + dx * 0.78f + uy * 3.1f, ey + dy * 0.78f - ux * 3.1f, 1.7f, rdk(rolled ? ac : fc, 0.62f));   /* punho */
            if (rolled) lB(ex + uy * 3.2f, ey - ux * 3.2f, ex - uy * 3.2f, ey + ux * 3.2f, 1.6f, rdk(ac, 0.7f));                              /* barra da manga arregacada */
        }
#endif
        lE(hx, hh + (cMood == 1 ? 0.0f : 2.4f), 2.7f, cMood == 1 ? 2.7f : 3.7f, skin);
#if CHAR_DETAIL
        { float hy2 = hh + (cMood == 1 ? 0.0f : 2.4f);
          lB(hx - 0.9f, hy2 + 0.4f, hx - 0.9f, hy2 + 3.0f, 0.4f, ral(rdk(skin, 0.6f), 0x90));
          lB(hx + 0.9f, hy2 + 0.4f, hx + 0.9f, hy2 + 3.0f, 0.4f, ral(rdk(skin, 0.6f), 0x90));
          lE(hx - 0.8f, hy2 - 1.2f, 1.0f, 0.8f, ral(rmix(skin, PRGB(255, 255, 255), 0.4f), 0x70)); }
#endif
    }
}

/* ---- corpo: pescoco, tronco, bracos e pernas, com respiracao e postura (0 normal, 1 confiante: bracos cruzados, 2 cabisbaixo) ---- */
/* (bArm/bArmOn declarados antes de armsR) */
static void bodyR(PRgb top, PRgb topD, PRgb pants, PRgb shoe, PRgb skin, float bulk, int longTop)
{
    int k;
    float shy = 17.0f + cSh, bb = bulk, hy = cFull ? 58.0f : CUT_V;
    PRgb pd = rdk(pants, 0.72f);
    setHead(0);
    if (cFull) {                                                                  /* pernas */
        for (k = -1; k <= 1; k += 2) {
            lB(k * 6.5f, 57.0f, k * 8.2f, 87.0f, 10.0f, pants); lB(k * 8.2f, 86.0f, k * 9.6f, 112.0f, 8.0f, pants);
            lB(k * 10.4f, 60.0f, k * 11.2f, 86.0f, 2.5f, ral(pd, 0x60));
            lE(k * 10.8f, 115.0f, 7.0f, 3.2f, shoe); lE(k * 10.8f, 114.2f, 5.2f, 1.4f, rmix(shoe, PRGB(255, 255, 255), 0.18f));
        }
    }
    lR(-4.2f, 8.0f, 4.2f, shy + 1.0f, rdk(skin, 0.86f));                          /* pescoco */
    if (!cFull) {                                                                 /* busto: ombros arredondados e bracos (mangas) caindo dos lados */
        float bb = bulk * (cYMax > 25.5f ? 1.0f : 0.86f);                            /* quadros pequenos/quadrados (painel, VS) mantem os ombros mais estreitos de antes */
        float p[] = { -9.0f, shy - 2.0f, -15.0f * bb, shy - 0.8f, -20.5f * bb, shy + 2.6f, -23.0f * bb, shy + 8.0f, -23.5f * bb, hy + 2.0f,
                      23.5f * bb, hy + 2.0f, 23.0f * bb, shy + 8.0f, 20.5f * bb, shy + 2.6f, 15.0f * bb, shy - 0.8f, 9.0f, shy - 2.0f };
        float q[] = { 4.0f, shy - 1.5f, 15.0f * bb, shy - 0.8f, 20.5f * bb, shy + 2.6f, 23.0f * bb, shy + 8.0f, 23.5f * bb, hy + 2.0f, 5.0f, hy + 2.0f };
#if GFX_ROUND
        {   float o[20]; int i; for (i = 0; i < 10; i++) { o[2*i] = p[2*i] * 1.05f; o[2*i+1] = p[2*i+1] - 1.0f; }
            lP(o, 10, ral(rdk(top, 0.3f), 0x70), 0); }
#endif
        lP(p, 10, top, 0); lP(q, 6, ral(topD, 0x60), 0);
        for (k = -1; k <= 1; k += 2) {                                            /* manga: faixa do braco mais escura + costura entre braco e peito */
            float a[] = { k * 15.8f * bb, shy + 0.6f, k * 20.5f * bb, shy + 2.6f, k * 23.0f * bb, shy + 8.0f, k * 23.5f * bb, hy + 2.0f, k * 16.6f * bb, hy + 2.0f };
            lP(a, 5, ral(rdk(top, 0.78f), 0x70), 0);
            lB(k * 15.8f * bb, shy + 1.0f, k * 16.6f * bb, hy + 2.0f, 0.55f, ral(rdk(top, 0.5f), 0x78));
            lE(k * 18.2f * bb, shy + 1.2f, 2.8f, 1.1f, ral(rmix(top, PRGB(255, 255, 255), 0.35f), 0x40));      /* luz no ombro */
        }
        return;
    }
    {
        float p[] = { -17.5f * bb, shy + 1.0f, -9.0f, shy - 2.0f, 9.0f, shy - 2.0f, 17.5f * bb, shy + 1.0f, 13.0f * bb, hy, -13.0f * bb, hy };
#if GFX_ROUND
        {   float o[12]; int i; for (i = 0; i < 6; i++) { o[2*i] = p[2*i] * 1.07f; o[2*i+1] = p[2*i+1] + (i < 2 || i > 3 ? -1.0f : 1.2f); }
            lP(o, 6, ral(rdk(top, 0.3f), 0x70), 0); }
#endif
        lP(p, 6, top, 0);
        {   float q[] = { 4.0f, shy - 1.5f, 17.5f * bb, shy + 1.0f, 13.0f * bb, hy, 5.0f, hy };
            lP(q, 4, ral(topD, 0x60), 0); }
        lD(-17.2f * bb, shy + 3.0f, 4.6f, top); lD(17.2f * bb, shy + 3.0f, 4.6f, top);
        (void)longTop;
    }
    armsR(top, topD, skin, bb, 0);
}

static void personBegin(int full, float cx, float cy, float s, int mood, int t)
{
    float br = sinf(t * 0.05f) * 0.55f;
    cFull = full; cMood = mood; cT = t; cYMax = full ? 1000.0f : bustYMax;
    cS = s * (full ? 1.0f : 2.1f);
    cX0 = cx; cY0 = full ? cy - 14.0f : cy;
    cBr = br;
    cSh = mood == 2 ? 2.2f : (mood == 1 ? -0.8f : 0.0f) + br * 0.35f;
    cHX = sinf(t * 0.021f) * 0.5f + (mood == 2 ? 0.0f : 0.0f);
    cHY = (mood == 2 ? 2.6f : (mood == 1 ? -0.8f : 0.0f)) + br * 0.25f;
    cBlink = (t % 230) > 223;
    setHead(0);
#if GFX_ROUND
    if (full) { lE(0.0f, 115.0f, 17.0f, 4.0f, PRGBA(0, 0, 0, 0x16)); lE(0.0f, 115.0f, 11.0f, 2.6f, PRGBA(0, 0, 0, 0x16)); }   /* sombra no chao */
#endif
}

/* rosto padrao: cranio, olhos, sobrancelhas, nariz e boca */
static void faceR(PRgb sk, PRgb iris, PRgb brow, PRgb lip, float jaw)
{
    headR(sk, jaw);
    eyesR(-2.6f, 3.7f, 2.2f, iris, rdk(sk, 0.35f));
    browsR(-6.0f, 3.9f, 1.15f, brow);
    noseR(sk);
    mouthR(6.8f, 2.7f, lip);
}

/* ---------- PERSONALIZACAO (MEU PERSONAGEM) ---------- */
static const u8 MCOR[NCOR][3] = { {30,28,34}, {200,48,48}, {50,100,200}, {50,150,80}, {235,190,50}, {70,80,110}, {232,232,228}, {130,70,170}, {235,120,40}, {230,110,160} };
static const u8 MPELE[5][3] = { {245,208,178}, {224,170,128}, {184,128,88}, {136,88,60}, {90,58,42} };
static PRgb mcor(int i) { return PRGB(MCOR[i][0], MCOR[i][1], MCOR[i][2]); }

static void drawMeu(void)
{
    int k;
    PRgb sk = PRGB(MPELE[meu[P_PELE]][0], MPELE[meu[P_PELE]][1], MPELE[meu[P_PELE]][2]);
    PRgb hr = mcor(meu[P_CORCAB]), hc = mcor(meu[P_CORCHAP]), top = mcor(meu[P_CORROUPA]), pc = mcor(meu[P_CORCALCA]);
    PRgb WH = PRGB(236, 234, 228), K = PRGB(18, 18, 22), GOLD = PRGB(214, 176, 70);
    PRgb sh = mcor(meu[P_SAPATO] == 1 ? 6 : (meu[P_SAPATO] == 2 ? 1 : 0));
    int calcao = meu[P_CALCA] == 1;
    if (meu[P_ROUPA] == 3) top = GOLD;
    if (meu[P_ACESS] == 5) POLY(mcor(1), 1, 0.0f, 14.0f, -23.0f, 20.0f, -28.0f, cFull ? 90.0f : CUT_V, 0.0f, cFull ? 80.0f : CUT_V);   /* capa */
    bodyR(top, rdk(top, 0.65f), calcao ? sk : pc, sh, sk, 1.0f, 0);
    if (cFull && calcao) for (k = -1; k <= 1; k += 2) lB(k * 6.5f, 56.0f, k * 8.0f, 82.0f, 11.5f, pc);
    if (cFull && meu[P_SAPATO] == 2) for (k = -1; k <= 1; k += 2) lB(k * 9.2f, 100.0f, k * 10.2f, 113.0f, 9.0f, sh);   /* botas */
    if (meu[P_ROUPA] == 1) for (k = 0; k < 3; k++) lR(-12.0f, 20.0f + k * 8.0f, 12.0f, 23.0f + k * 8.0f, WH);          /* listrada */
    if (meu[P_ROUPA] == 2) {                                                                                           /* terno */
        POLY(WH, 0, -5.0f, 15.5f, 5.0f, 15.5f, 0.0f, 32.0f);
        lT(-1.8f, 17.0f, 1.8f, 17.0f, 0.0f, 29.0f, PRGB(160, 30, 40));
    }
    if (meu[P_ACESS] == 3) { lB(-6.0f, 14.0f, 0.0f, 23.0f, 1.3f, GOLD); lB(6.0f, 14.0f, 0.0f, 23.0f, 1.3f, GOLD); lD(0.0f, 24.0f, 2.4f, GOLD); }   /* corrente */
    setHead(1);
    if (meu[P_CABELO] == 2) { lE(-9.4f, 5.0f, 3.2f, 10.0f, hr); lE(9.4f, 5.0f, 3.2f, 10.0f, hr); }                     /* comprido */
    faceR(sk, PRGB(70, 44, 24), meu[P_CABELO] ? hr : rdk(sk, 0.5f), PRGB(160, 86, 80), 1.0f);
    if (meu[P_CABELO] == 1 || meu[P_CABELO] == 2) POLY(hr, 0, -10.0f, -3.0f, -8.0f, -11.0f, 0.0f, -13.5f, 8.0f, -11.0f, 10.0f, -3.0f, 6.0f, -8.0f, 0.0f, -7.0f, -6.0f, -8.0f);
    if (meu[P_CABELO] == 3) POLY(hr, 0, -3.0f, -9.0f, -2.0f, -18.0f, 0.0f, -21.0f, 2.0f, -18.0f, 3.0f, -9.0f);          /* moicano */
    if (meu[P_CABELO] == 4) for (k = -2; k <= 2; k++) lD(k * 4.4f, -10.5f + (k < 0 ? -k : k) * 1.4f, 4.0f, hr);        /* black power */
    if (meu[P_ACESS] == 1) { for (k = -1; k <= 1; k += 2) lE(k * 3.7f, -2.6f, 3.2f, 2.4f, K); lB(-9.4f, -3.2f, 9.4f, -3.2f, 0.9f, K); }          /* oculos escuros */
    if (meu[P_ACESS] == 2) POLY(hr, 1, 0.0f, 4.8f, 3.6f, 4.0f, 7.0f, 6.0f, 5.6f, 7.6f, 3.0f, 6.6f, 0.0f, 6.8f);        /* bigode */
    if (meu[P_ACESS] == 4) { lD(-9.6f, 4.4f, 1.5f, GOLD); lD(9.6f, 4.4f, 1.5f, GOLD); }                                 /* brincos */
    switch (meu[P_CHAPEU]) {
    case 6: POLY(mcor(2), 0, -11.5f, 0.0f, -11.0f, -10.0f, -6.0f, -15.0f, 0.0f, -16.0f, 6.0f, -15.0f, 11.0f, -10.0f, 11.5f, 0.0f, 8.0f, -7.0f, -8.0f, -7.0f);  /* capacete */
            lB(0.0f, -16.0f, 0.0f, -7.0f, 2.0f, WH); break;
    case 7: for (k = -4; k < 4; k++) lB(k * 2.5f, -18.0f - 0.18f * (16 - k * k), (k + 1) * 2.5f, -18.0f - 0.18f * (16 - (k + 1) * (k + 1)), 1.6f, GOLD);       /* aureola */
            for (k = -4; k < 4; k++) lB(k * 2.5f, -18.0f + 0.18f * (16 - k * k), (k + 1) * 2.5f, -18.0f + 0.18f * (16 - (k + 1) * (k + 1)), 1.6f, GOLD);
            break;
    case 1: POLY(hc, 0, -10.0f, -6.0f, -8.0f, -13.0f, 0.0f, -15.5f, 8.0f, -13.0f, 10.0f, -6.0f);                        /* bone */
            lE(6.0f, -6.4f, 9.0f, 1.8f, rdk(hc, 0.75f)); break;
    case 2: lE(0.0f, -8.0f, 13.0f, 2.2f, hc); POLY(hc, 0, -8.0f, -8.5f, -8.0f, -23.0f, 8.0f, -23.0f, 8.0f, -8.5f);      /* cartola */
            lR(-8.0f, -12.5f, 8.0f, -10.0f, GOLD); break;
    case 3: lE(0.0f, -7.0f, 19.0f, 3.0f, hc); POLY(hc, 0, -9.0f, -7.5f, -7.0f, -17.0f, 7.0f, -17.0f, 9.0f, -7.5f); break; /* cowboy */
    case 4: POLY(GOLD, 0, -8.5f, -8.0f, -9.5f, -18.0f, -4.5f, -13.0f, 0.0f, -20.0f, 4.5f, -13.0f, 9.5f, -18.0f, 8.5f, -8.0f); /* coroa */
            lD(0.0f, -11.0f, 1.6f, mcor(1)); break;
    case 5: POLY(hc, 0, -10.0f, -5.0f, -8.5f, -13.0f, 0.0f, -16.0f, 8.5f, -13.0f, 10.0f, -5.0f);                        /* gorro */
            lR(-10.0f, -8.0f, 10.0f, -5.0f, WH); lD(0.0f, -17.0f, 3.0f, WH); break;
    }
}

static void drawCharRaw(int id, float cx, float cy, float s, int mood, int t, int full);
static void drawChar(int id, float cx, float cy, float s, int mood, int t, int full)
{
    static const float DX[4] = { 1.0f, -1.0f, 1.0f, -1.0f }, DY[4] = { 1.0f, 1.0f, -1.0f, -1.0f };
    if (charOln) {                                                /* contorno escuro: so as formas grandes, deslocadas nas 4 diagonais antes do personagem */
        float th = 0.7f + s * 0.7f;
        int k;
        cOln = 1;
        for (k = 0; k < 4; k++) drawCharRaw(id, cx + DX[k] * th, cy + DY[k] * th, s, mood, t, full);
        cOln = 0;
    }
    drawCharRaw(id, cx, cy, s, mood, t, full);
}

static void drawCharRaw(int id, float cx, float cy, float s, int mood, int t, int full)
{
    int k, q;
    PRgb K = PRGB(18, 18, 22), WH = PRGB(236, 234, 228), GOLD = PRGB(206, 168, 66), LEA = PRGB(78, 52, 34);
    personBegin(full, cx, cy, s, mood, t);
    switch (((id % NCHARS) + NCHARS) % NCHARS) {
    case CH_MEU: drawMeu(); break;
    case 2: {   /* PIRATA */
        PRgb sk = PRGB(204, 152, 112), coat = PRGB(112, 40, 42), coatD = PRGB(70, 24, 28), hat = PRGB(30, 27, 32), hr = PRGB(52, 36, 28);
        if (full) lB(-19.0f, 52.0f, -27.0f, 74.0f, 2.4f, PRGB(150, 150, 158));     /* espada */
        bodyR(coat, coatD, PRGB(66, 54, 46), PRGB(26, 22, 22), sk, 1.0f, 0);
        POLY(WH, 0, -6.5f, 15.5f, 6.5f, 15.5f, 3.4f, cFull ? 52.0f : CUT_V, -3.4f, cFull ? 52.0f : CUT_V);
        lR(-1.0f, 17.0f, 1.0f, cFull ? 52.0f : CUT_V, ral(PRGB(150, 140, 126), 0x70));
        lT(-6.5f, 15.5f, -2.0f, 15.5f, -4.5f, 22.0f, rdk(WH, 0.85f)); lT(6.5f, 15.5f, 2.0f, 15.5f, 4.5f, 22.0f, rdk(WH, 0.85f));
        if (full) { lR(-13.5f, 54.0f, 13.5f, 58.0f, LEA); lR(-2.4f, 53.6f, 2.4f, 58.4f, GOLD); }
        setHead(1);
        lE(-9.6f, 5.0f, 2.8f, 7.5f, hr); lE(9.6f, 5.0f, 2.8f, 7.5f, hr);                  /* cabelo comprido atras */
        faceR(sk, PRGB(70, 44, 24), hr, PRGB(120, 70, 64), 1.0f);
        stubble(sk, 0xa8);
        POLY(hr, 1, 0.0f, 4.8f, 3.6f, 4.0f, 7.0f, 6.0f, 5.6f, 7.6f, 3.0f, 6.6f, 0.0f, 6.8f);           /* bigode */
        POLY(rdk(hr, 0.9f), 0, -3.2f, 9.2f, 3.2f, 9.2f, 2.0f, 15.0f, 0.0f, 16.5f, -2.0f, 15.0f);        /* cavanhaque */
        lB(-5.8f, -8.2f, -2.6f, -1.6f, 0.7f, PRGB(176, 102, 98));                              /* cicatriz */
        lE(3.7f, -2.6f, 3.1f, 2.8f, PRGB(14, 12, 14));                                         /* tapa-olho */
        lB(0.8f, -4.6f, -9.3f, -7.8f, 0.9f, PRGB(14, 12, 14)); lB(6.6f, -3.6f, 9.4f, -2.2f, 0.9f, PRGB(14, 12, 14));
        POLY(hat, 0, -18.5f, -5.0f, -13.0f, -12.5f, -4.5f, -14.0f, 0.0f, -18.0f, 4.5f, -14.0f, 13.0f, -12.5f, 18.5f, -5.0f, 8.0f, -8.8f, 0.0f, -7.6f, -8.0f, -8.8f);
        POLY(rdk(hat, 1.5f), 0, -9.0f, -8.6f, -8.0f, -15.5f, 0.0f, -17.2f, 8.0f, -15.5f, 9.0f, -8.6f, 0.0f, -7.8f);
        lB(-9.0f, -9.4f, 9.0f, -9.4f, 1.2f, GOLD);
        lD(0.0f, -13.0f, 1.9f, WH); lR(-1.0f, -11.8f, 1.0f, -10.2f, WH); lD(-0.8f, -13.2f, 0.45f, K); lD(0.8f, -13.2f, 0.45f, K);
        break; }
    case 5: {   /* COWBOY */
        PRgb sk = PRGB(214, 164, 124), vest = PRGB(124, 86, 52), vestD = PRGB(84, 56, 34), shirt = PRGB(176, 160, 138), hat = PRGB(150, 102, 62), mus = PRGB(104, 74, 46);
        bodyR(shirt, rdk(shirt, 0.7f), PRGB(70, 84, 112), PRGB(92, 60, 36), sk, 1.0f, 0);
        for (k = 0; k < 4 && cFull; k++) { lB(-12.0f, 24.0f + k * 8.0f, 12.0f, 24.0f + k * 8.0f, 0.6f, ral(PRGB(120, 60, 50), 0x50)); }
        POLY(vest, 1, -17.0f, 18.0f, -8.0f, 15.0f, -3.0f, 16.0f, -3.5f, cFull ? 56.0f : CUT_V, -13.5f, cFull ? 56.0f : CUT_V);
        POLY(ral(vestD, 0x70), 1, -17.0f, 18.0f, -8.0f, 15.0f, -4.5f, 17.0f, -7.0f, CUT_V);
        if (cFull) {   /* bracos por cima do colete: mangas arregacadas, antebraco de pele, luva de couro no punho */
            armsR(shirt, rdk(shirt, 0.7f), sk, 1.0f, 1);
            for (k = -1; k <= 1; k += 2) {
                float cx2 = cMood == 1 ? -k * 6.0f : (cMood == 2 ? k * 16.0f : k * 18.0f), cy2 = cMood == 1 ? 33.0f + (k > 0 ? 3.0f : 0.0f) : (cMood == 2 ? 57.0f : 55.0f);
                lB(cx2 - k * 0.0f, cy2 - 6.0f, cx2, cy2 - 3.0f, 2.2f, PRGB(88, 58, 34));      /* pulseira de couro */
            }
        }
        if (cFull) star4(LX(-10.0f), LY(26.0f), LZ(3.2f), RCOL(GOLD));
        if (full) { lR(-13.5f, 54.0f, 13.5f, 57.5f, LEA); lR(-3.4f, 53.4f, 3.4f, 58.2f, GOLD); lR(14.0f, 56.0f, 21.0f, 71.0f, PRGB(88, 58, 34)); lR(16.0f, 52.0f, 19.5f, 57.0f, PRGB(50, 40, 34)); }
        POLY(PRGB(156, 44, 44), 0, -8.5f, 12.0f, 8.5f, 12.0f, 3.0f, 21.0f, 0.0f, 23.0f, -3.0f, 21.0f);       /* lenco no pescoco */
        setHead(1);
        faceR(sk, PRGB(74, 54, 34), PRGB(86, 60, 38), PRGB(150, 84, 76), 1.05f);
        stubble(sk, 0x80);
        POLY(mus, 1, 0.0f, 4.8f, 3.8f, 4.2f, 7.6f, 6.4f, 6.2f, 7.8f, 3.2f, 6.6f, 0.0f, 6.9f);
        POLY(hat, 0, -19.5f, -6.5f, -13.0f, -10.5f, 0.0f, -9.2f, 13.0f, -10.5f, 19.5f, -6.5f, 14.0f, -3.6f, 0.0f, -5.4f, -14.0f, -3.6f);
        POLY(hat, 0, -8.8f, -8.0f, -7.6f, -17.0f, -3.0f, -19.0f, 0.0f, -16.2f, 3.0f, -19.0f, 7.6f, -17.0f, 8.8f, -8.0f);
        POLY(ral(rdk(hat, 0.7f), 0x70), 0, 1.0f, -8.0f, 3.0f, -19.0f, 7.6f, -17.0f, 8.8f, -8.0f);
        lR(-8.8f, -10.2f, 8.8f, -8.2f, PRGB(70, 44, 28));
        break; }
    case 6: {   /* VAMPIRO */
        PRgb sk = PRGB(222, 218, 228), suit = PRGB(26, 24, 32), cape = PRGB(110, 24, 38), hair = PRGB(14, 12, 18);
        if (full) POLY(cape, 1, -12.0f, 14.0f, -23.0f, 22.0f, -29.0f, 66.0f, -22.0f, 96.0f, -9.0f, 70.0f);
        bodyR(suit, PRGB(8, 8, 12), PRGB(22, 20, 28), PRGB(10, 10, 12), sk, 1.0f, 0);
        POLY(WH, 0, -5.0f, 15.5f, 5.0f, 15.5f, 2.6f, cFull ? 52.0f : CUT_V, -2.6f, cFull ? 52.0f : CUT_V);
        POLY(PRGB(150, 24, 38), 0, -3.0f, 16.0f, 3.0f, 16.0f, 1.6f, 22.0f, 0.0f, 24.0f, -1.6f, 22.0f);        /* gravata */
        lT(-8.5f, 13.5f, -17.0f, -3.0f, -17.0f, 17.0f, PRGB(14, 12, 18)); lT(8.5f, 13.5f, 17.0f, -3.0f, 17.0f, 17.0f, PRGB(14, 12, 18));
        lT(-9.0f, 13.5f, -15.5f, 0.0f, -16.0f, 15.0f, cape); lT(9.0f, 13.5f, 15.5f, 0.0f, 16.0f, 15.0f, cape);
        setHead(1);
        faceR(sk, PRGB(168, 30, 44), hair, PRGB(168, 110, 118), 0.95f);
        POLY(hair, 0, -9.8f, -2.0f, -9.4f, -8.4f, -5.5f, -12.0f, 0.0f, -12.6f, 5.5f, -12.0f, 9.4f, -8.4f, 9.8f, -2.0f, 6.6f, -8.2f, 3.0f, -8.8f, 0.0f, -5.4f, -3.0f, -8.8f, -6.6f, -8.2f);
        lT(-2.2f, 7.0f, -0.8f, 7.0f, -1.5f, 9.4f, WH); lT(2.2f, 7.0f, 0.8f, 7.0f, 1.5f, 9.4f, WH);
        break; }
    case 7: {   /* MAGO */
        PRgb sk = PRGB(228, 192, 164), robe = PRGB(50, 58, 122), robeD = PRGB(30, 36, 84), beard = PRGB(226, 226, 230), hat = PRGB(44, 50, 112);
        if (full) {
            POLY(robe, 0, -15.0f, 56.0f, 15.0f, 56.0f, 21.0f, 112.0f, -21.0f, 112.0f);
            lB(26.0f, 22.0f, 26.0f, 118.0f, 2.2f, PRGB(110, 76, 44)); lD(26.0f, 20.0f, 4.2f, PRGB(150, 200, 255)); lD(26.0f, 20.0f, 2.0f, PRGB(240, 250, 255));
        }
        bodyR(robe, robeD, robe, PRGB(60, 44, 34), sk, 1.05f, 1);
        if (full) { lR(-14.0f, 54.0f, 14.0f, 57.0f, GOLD); lB(0.0f, 16.0f, 0.0f, 112.0f, 1.4f, ral(GOLD, 0x90)); }
        setHead(1);
        faceR(sk, PRGB(90, 130, 170), PRGB(232, 232, 236), PRGB(160, 100, 96), 1.0f);
        for (k = 0; k < 3; k++) lB(-4.0f, -8.6f + k * 1.1f, 4.0f, -8.6f + k * 1.1f, 0.4f, ral(rdk(sk, 0.62f), 0x70));
        POLY(beard, 0, -8.0f, 1.5f, -9.4f, 9.0f, -6.5f, 22.0f, -2.5f, 33.0f, 0.0f, 37.0f, 2.5f, 33.0f, 6.5f, 22.0f, 9.4f, 9.0f, 8.0f, 1.5f, 4.0f, 5.6f, 0.0f, 4.2f, -4.0f, 5.6f);
        POLY(ral(PRGB(170, 170, 182), 0x70), 0, 2.0f, 8.0f, 8.4f, 6.0f, 6.0f, 22.0f, 2.4f, 33.0f);
        POLY(beard, 1, 0.0f, 4.4f, 4.4f, 3.6f, 8.2f, 6.4f, 6.0f, 8.0f, 3.0f, 6.0f, 0.0f, 6.4f);
        POLY(PRGB(232, 232, 236), 1, -9.4f, -3.4f, -9.4f, -7.0f, -3.0f, -6.6f, -3.2f, -4.6f);
        lE(0.0f, -9.0f, 17.5f, 3.0f, rdk(hat, 0.8f));
        POLY(hat, 0, -10.5f, -9.0f, -7.0f, -20.0f, -1.0f, -31.0f, 5.0f, -36.0f, 6.5f, -30.0f, 5.0f, -20.0f, 10.5f, -9.0f);
        POLY(ral(rdk(hat, 0.6f), 0x80), 0, 2.0f, -9.0f, 4.0f, -22.0f, 6.5f, -30.0f, 5.0f, -36.0f, 10.5f, -9.0f);
        lR(-10.4f, -12.2f, 10.4f, -10.0f, GOLD);
        star4(LX(-2.0f), LY(-20.0f), LZ(2.4f), RCOL(GOLD)); star4(LX(3.0f), LY(-28.0f), LZ(1.6f), RCOL(GOLD));
        break; }
    case 8: {   /* VIKING */
        PRgb sk = PRGB(226, 176, 140), hair = PRGB(166, 84, 40), arm = PRGB(98, 72, 52), fur = PRGB(120, 98, 76), iron = PRGB(124, 130, 138);
        bodyR(arm, PRGB(60, 42, 30), PRGB(74, 62, 52), PRGB(52, 38, 28), sk, 1.22f, 0);
        if (full) { lR(-16.0f, 54.0f, 16.0f, 58.0f, LEA); lR(-2.6f, 53.6f, 2.6f, 58.4f, iron); lB(19.0f, 52.0f, 25.0f, 72.0f, 2.2f, PRGB(100, 72, 46)); lT(22.0f, 70.0f, 31.0f, 66.0f, 28.0f, 80.0f, iron); }
        lE(-16.0f, 21.0f, 9.0f, 5.5f, fur); lE(16.0f, 21.0f, 9.0f, 5.5f, fur); lE(0.0f, 16.5f, 13.0f, 3.4f, rdk(fur, 0.9f));
        for (k = -4; k <= 4; k++) lT(k * 4.0f - 2.0f, 19.0f, k * 4.0f + 2.0f, 19.0f, k * 4.0f, 24.5f, rdk(fur, 0.85f));
        setHead(1);
        POLY(hair, 1, -9.0f, 0.0f, -10.4f, 8.0f, -9.0f, 18.0f, -5.0f, 21.0f, -3.0f, 12.0f);               /* madeixas laterais */
        faceR(sk, PRGB(80, 120, 150), hair, PRGB(160, 90, 80), 1.0f);
        POLY(hair, 0, -9.2f, 3.0f, -10.0f, 13.0f, -6.0f, 22.0f, -2.0f, 29.0f, 0.0f, 33.0f, 2.0f, 29.0f, 6.0f, 22.0f, 10.0f, 13.0f, 9.2f, 3.0f, 5.0f, 6.4f, 0.0f, 5.0f, -5.0f, 6.4f);
        POLY(ral(rdk(hair, 0.62f), 0x90), 0, 2.0f, 8.0f, 9.0f, 8.0f, 6.0f, 22.0f, 1.0f, 30.0f);
        for (k = 0; k < 3; k++) lB(-2.0f + k * 2.0f, 12.0f, -1.6f + k * 2.0f, 28.0f, 0.5f, ral(rdk(hair, 0.55f), 0x90));
        lD(0.0f, 28.5f, 1.4f, PRGB(210, 170, 70));
        POLY(hair, 1, 0.0f, 4.6f, 4.2f, 3.8f, 8.0f, 6.6f, 6.2f, 8.2f, 3.0f, 6.2f, 0.0f, 6.6f);
        POLY(iron, 0, -10.4f, -6.0f, -9.6f, -13.0f, -4.5f, -17.0f, 4.5f, -17.0f, 9.6f, -13.0f, 10.4f, -6.0f, 7.0f, -5.5f, 0.0f, -8.0f, -7.0f, -5.5f);
        POLY(ral(PRGB(60, 64, 72), 0x80), 0, 1.0f, -16.5f, 4.5f, -17.0f, 9.6f, -13.0f, 10.4f, -6.0f, 7.0f, -5.5f, 3.0f, -7.0f);
        lR(-10.4f, -8.4f, 10.4f, -6.6f, rdk(iron, 0.7f)); lR(-0.9f, -8.0f, 0.9f, 0.2f, iron);
        for (k = -1; k <= 1; k += 2) {
            lB(k * 10.0f, -11.0f, k * 15.5f, -13.5f, 3.0f, PRGB(232, 224, 202)); lB(k * 15.5f, -13.5f, k * 18.5f, -20.0f, 2.2f, PRGB(232, 224, 202)); lB(k * 18.5f, -20.0f, k * 18.0f, -25.0f, 1.2f, PRGB(238, 232, 214));
        }
        break; }
    case 19: {  /* CONSTRUTOR */
        PRgb sk = PRGB(214, 160, 120), vest = PRGB(238, 124, 24), vestD = PRGB(176, 84, 14), jeans = PRGB(54, 74, 118);
        PRgb hat = PRGB(250, 206, 40), hatD = PRGB(206, 160, 20), steel = PRGB(170, 176, 186), wood = PRGB(150, 104, 62), refl = PRGB(226, 232, 120);
        bodyR(vest, vestD, jeans, PRGB(60, 44, 30), sk, 1.0f, 0);
        lR(-8.0f, 17.0f, -5.0f, cFull ? 40.0f : CUT_V, refl);                      /* faixas refletivas do colete */
        lR(5.0f, 17.0f, 8.0f, cFull ? 40.0f : CUT_V, refl);
        if (full) {
            lR(-13.5f, 54.0f, 13.5f, 58.0f, LEA); lR(-2.6f, 53.6f, 2.6f, 58.4f, GOLD);   /* cinto de ferramentas */
            lB(17.0f, 58.0f, 20.0f, 84.0f, 2.2f, wood); lR(12.0f, 52.0f, 27.0f, 60.0f, steel);   /* martelo */
        }
        setHead(1);
        faceR(sk, PRGB(70, 50, 34), PRGB(52, 38, 30), PRGB(150, 90, 84), 1.0f);
        POLY(hatD, 0, -12.0f, -5.0f, -11.0f, -12.0f, -6.0f, -16.5f, 0.0f, -17.5f, 6.0f, -16.5f, 11.0f, -12.0f, 12.0f, -5.0f, 0.0f, -7.0f);   /* capacete */
        POLY(hat, 0, -11.0f, -6.0f, -10.0f, -12.0f, -5.5f, -15.5f, 0.0f, -16.5f, 5.5f, -15.5f, 10.0f, -12.0f, 11.0f, -6.0f, 0.0f, -8.0f);
        lR(-1.8f, -17.0f, 1.8f, -8.5f, hatD);
        POLY(hat, 0, -13.5f, -6.4f, 13.5f, -6.4f, 15.0f, -3.4f, 0.0f, -2.8f, -15.0f, -3.4f);                                                 /* aba */
        break; }
    case 20: {  /* ILUSIONISTA */
        PRgb sk = PRGB(226, 176, 140), suit = PRGB(36, 28, 66), suitD = PRGB(20, 14, 42), pants = PRGB(28, 22, 50), wh = PRGB(240, 240, 246);
        PRgb hat = PRGB(26, 22, 38), red = PRGB(196, 34, 62), gold = PRGB(236, 200, 90), mus = PRGB(48, 36, 30);
        bodyR(suit, suitD, pants, PRGB(14, 12, 20), sk, 1.0f, 0);
        POLY(wh, 0, -5.4f, 15.5f, 5.4f, 15.5f, 2.4f, cFull ? 40.0f : CUT_V, -2.4f, cFull ? 40.0f : CUT_V);                         /* camisa */
        POLY(red, 0, -5.0f, 18.0f, 0.0f, 20.6f, -5.0f, 23.2f);  POLY(red, 0, 5.0f, 18.0f, 0.0f, 20.6f, 5.0f, 23.2f);               /* gravata borboleta */
        lD(0.0f, 20.6f, 1.5f, gold);
        if (full) {
            lB(16.0f, 60.0f, 24.0f, 84.0f, 1.8f, PRGB(24, 22, 30)); lB(21.6f, 74.0f, 24.0f, 84.0f, 2.0f, wh);                  /* varinha */
            lD(24.6f, 86.0f, 1.6f, gold);
        }
        setHead(1);
        faceR(sk, PRGB(70, 50, 34), mus, PRGB(150, 90, 84), 1.0f);
        POLY(mus, 1, 0.0f, 4.8f, 3.6f, 4.2f, 7.2f, 6.2f, 5.8f, 7.6f, 3.0f, 6.4f, 0.0f, 6.8f);                                    /* bigode */
        lR(-15.0f, -7.2f, 15.0f, -3.4f, hat);                                                                                      /* aba da cartola */
        lR(-9.5f, -29.0f, 9.5f, -7.2f, hat);                                                                                       /* copa */
        lR(-9.5f, -12.4f, 9.5f, -8.4f, red);                                                                                       /* fita */
        lR(-7.0f, -28.0f, -4.6f, -9.0f, ral(PRGB(120, 110, 160), 0x70));                                                           /* brilho */
        break; }
    case 17: {  /* POLICIAL */
        PRgb sk = PRGB(222, 170, 134), uni = PRGB(38, 56, 112), uniD = PRGB(22, 32, 72), cap = PRGB(28, 40, 86), mus = PRGB(62, 44, 36);
        bodyR(uni, uniD, PRGB(26, 34, 70), PRGB(14, 14, 18), sk, 1.0f, 0);
        POLY(PRGB(150, 176, 214), 0, -6.0f, 15.5f, 6.0f, 15.5f, 2.6f, 24.0f, -2.6f, 24.0f);
        POLY(K, 0, -1.6f, 17.0f, 1.6f, 17.0f, 1.2f, cFull ? 40.0f : CUT_V, 0.0f, cFull ? 43.0f : CUT_V, -1.2f, cFull ? 40.0f : CUT_V);
        if (cFull) { lD(-8.0f, 28.0f, 2.8f, GOLD); lD(-8.0f, 28.0f, 1.5f, PRGB(236, 206, 110)); }
        lB(-17.0f, 19.0f, -12.0f, 21.0f, 2.4f, GOLD); lB(17.0f, 19.0f, 12.0f, 21.0f, 2.4f, GOLD);
        if (full) { lR(-13.5f, 54.0f, 13.5f, 58.0f, K); lR(-2.6f, 53.6f, 2.6f, 58.4f, GOLD); lR(13.0f, 56.0f, 19.0f, 70.0f, PRGB(34, 32, 36)); ring(LX(-12.0f), LY(61.0f), LZ(2.6f), RCOL(PRGB(190, 192, 200))); }
        setHead(1);
        faceR(sk, PRGB(70, 50, 34), PRGB(60, 44, 36), PRGB(150, 90, 84), 1.0f);
        POLY(mus, 1, 0.0f, 4.8f, 3.6f, 4.2f, 7.2f, 6.2f, 5.8f, 7.6f, 3.0f, 6.4f, 0.0f, 6.8f);
        POLY(cap, 0, -10.0f, -6.0f, -9.6f, -12.5f, -5.0f, -15.5f, 0.0f, -16.4f, 5.0f, -15.5f, 9.6f, -12.5f, 10.0f, -6.0f, 0.0f, -7.6f);
        lR(-10.0f, -9.0f, 10.0f, -6.4f, PRGB(14, 18, 34));
        POLY(PRGB(10, 10, 14), 0, -9.0f, -6.4f, 9.0f, -6.4f, 11.5f, -3.4f, 0.0f, -2.8f, -11.5f, -3.4f);
        lD(0.0f, -11.5f, 2.2f, GOLD); lD(0.0f, -11.5f, 1.1f, PRGB(236, 206, 110));
        break; }
    case 0: {   /* PINGUIM (imperador) */
        PRgb blk = PRGB(26, 30, 40), blkL = PRGB(54, 60, 76), wh = PRGB(232, 232, 226), org = PRGB(226, 150, 48), yel = PRGB(238, 200, 84);
        float fl = cMood == 1 ? 4.0f : (cMood == 2 ? -3.0f : 0.0f);
        setHead(0);
        if (cFull) {
            for (k = -1; k <= 1; k += 2) { lE(k * 8.0f, 114.0f, 8.0f, 3.2f, PRGB(66, 58, 54)); lE(k * 8.0f, 113.4f, 6.0f, 1.5f, PRGB(98, 86, 78)); }
            lE(0.0f, 58.0f, 22.0f, 52.0f, blk); lE(-9.0f, 40.0f, 5.0f, 26.0f, ral(blkL, 0x58));
            lE(0.0f, 62.0f, 14.5f, 44.0f, wh); lE(5.0f, 64.0f, 9.0f, 40.0f, ral(rdk(wh, 0.78f), 0x70));
            lE(0.0f, 25.0f, 10.5f, 8.0f, ral(yel, 0xb0));
            POLY(blk, 1, 19.0f, 22.0f, 24.0f, 24.0f, 29.0f + fl, 60.0f, 26.0f + fl, 64.0f, 21.0f, 44.0f);
        } else {
            lE(0.0f, 15.0f, 21.0f, 9.0f, blk); lE(0.0f, 17.0f, 13.5f, 6.5f, wh); lE(4.0f, 18.0f, 8.0f, 5.5f, ral(rdk(wh, 0.78f), 0x70));
            lE(0.0f, 17.0f, 9.0f, 3.6f, ral(yel, 0xb0));
            POLY(blk, 1, 19.0f, 14.0f, 22.0f, 15.0f, 25.0f + fl * 0.5f, 22.0f, 21.0f, 23.0f);
        }
        setHead(1);
        lE(0.0f, 0.0f, 9.8f, 11.0f, blk); lE(-3.5f, -4.5f, 4.0f, 5.0f, ral(blkL, 0x50));
        for (k = -1; k <= 1; k += 2) { lE(k * 7.6f, 5.2f, 2.2f, 3.8f, org); lE(k * 7.4f, 4.8f, 1.2f, 2.4f, yel); }
        lE(0.0f, 9.4f, 6.4f, 2.6f, PRGB(236, 232, 224));                                          /* garganta clara */
        POLY(PRGB(150, 128, 112), 0, -2.6f, 2.0f, 2.6f, 2.0f, 1.2f, 9.0f, 0.0f, 12.2f, -1.2f, 9.0f);
        lB(-2.0f, 2.6f, -0.8f, 10.0f, 0.9f, PRGB(226, 140, 70)); lB(2.0f, 2.6f, 0.8f, 10.0f, 0.9f, PRGB(226, 140, 70));
        for (k = -1; k <= 1; k += 2) {
            if (cBlink) lB(k * 4.4f - 1.4f, -2.4f, k * 4.4f + 1.4f, -2.4f, 0.8f, PRGB(150, 150, 160));
            else { lD(k * 4.4f, -2.4f, 1.9f, PRGB(236, 232, 224)); lD(k * 4.4f, -2.4f, 1.3f, PRGB(8, 8, 10)); lD(k * 4.4f - 0.4f, -2.9f, 0.45f, WH); }
        }
        break; }
    case 1: {   /* ROBO (androide industrial) */
        PRgb st = PRGB(122, 132, 146), stL = PRGB(172, 184, 200), stD = PRGB(70, 78, 92), dk = PRGB(28, 32, 40), amb = PRGB(255, 176, 64);
        float sc = sinf(t * 0.04f) * 4.5f, pu = 0.5f + 0.5f * sinf(t * 0.12f);
        bodyR(st, stD, rdk(st, 0.72f), dk, dk, 1.0f, 0);
        lR(-8.0f, 21.0f, 8.0f, cFull ? 44.0f : CUT_V, dk); lR(-7.0f, 22.0f, 7.0f, 24.0f, ral(stL, 0x60));
        if (cFull) { lD(-4.0f, 28.5f, 1.5f, amb); lD(0.0f, 28.5f, 1.5f, PRGB(96, 204, 124)); lD(4.0f, 28.5f, 1.5f, PRGB(206, 76, 76)); }
        for (k = 0; k < 3 && cFull; k++) lR(-6.0f, 34.0f + k * 3.4f, 6.0f, 35.2f + k * 3.4f, ral(stL, 0x50));
        for (k = -1; k <= 1; k += 2) { lD(k * 17.4f, 20.0f, 3.2f, stD); lD(k * 17.4f, 20.0f, 1.4f, stL); }
        if (cFull) { lR(-13.0f, 52.0f, 13.0f, 57.0f, dk); lD(0.0f, 54.5f, 2.2f, amb); for (k = -1; k <= 1; k += 2) { lD(k * 8.2f, 87.0f, 4.0f, stD); lD(k * 8.2f, 87.0f, 1.8f, stL); } }
        setHead(1);
        lR(-11.6f, -3.0f, -9.4f, 4.0f, stD); lR(9.4f, -3.0f, 11.6f, 4.0f, stD);
        POLY(st, 0, -9.6f, -9.0f, -7.6f, -11.6f, 7.6f, -11.6f, 9.6f, -9.0f, 9.6f, 7.0f, 7.6f, 10.8f, -7.6f, 10.8f, -9.6f, 7.0f);
        POLY(ral(stD, 0x70), 0, 3.0f, -11.6f, 7.6f, -11.6f, 9.6f, -9.0f, 9.6f, 7.0f, 7.6f, 10.8f, 3.0f, 10.8f);
        lR(-9.2f, -9.0f, -7.8f, 7.0f, ral(stL, 0x70)); lR(-7.0f, -10.6f, 7.0f, -9.6f, ral(stL, 0x50));
        lR(-7.8f, -5.2f, 7.8f, 1.2f, dk); lR(-7.2f, -3.4f, 7.2f, -0.8f, ral(amb, 0x38 + (int)(0x28 * pu)));
        if (!cBlink) { lE(sc, -2.1f, 2.0f, 1.2f, amb); lE(sc, -2.1f, 0.9f, 0.6f, WH); }
        for (k = 0; k < 5; k++) lR(-4.4f + k * 2.2f, 4.6f, -3.4f + k * 2.2f, 8.2f, dk);
        lD(-8.2f, -8.4f, 0.6f, stL); lD(8.2f, -8.4f, 0.6f, stL); lD(-8.2f, 9.2f, 0.6f, stL); lD(8.2f, 9.2f, 0.6f, stL);
        break; }
    case 3: {   /* NINJA */
        PRgb blk = PRGB(32, 34, 46), blkD = PRGB(16, 18, 26), red = PRGB(150, 34, 40), sk = PRGB(214, 170, 136);
        if (full) { lB(-12.0f, 62.0f, 14.0f, 14.0f, 3.0f, PRGB(40, 30, 30)); lB(14.0f, 14.0f, 17.5f, 7.0f, 2.2f, PRGB(70, 50, 40)); lB(13.0f, 13.5f, 16.0f, 15.0f, 3.4f, GOLD); }
        bodyR(blk, blkD, rdk(blk, 0.9f), blkD, sk, 0.96f, 0);
        lB(-12.0f, 19.0f, 11.0f, cFull ? 46.0f : CUT_V, 1.8f, ral(blkD, 0xa0)); lB(12.0f, 19.0f, -11.0f, cFull ? 46.0f : CUT_V, 1.8f, ral(blkD, 0xa0));
        if (full) { lR(-13.0f, 50.0f, 13.0f, 55.0f, red); lB(10.0f, 53.0f, 14.0f, 66.0f, 2.2f, red); }
        for (k = -1; k <= 1; k += 2) if (cFull) lB(k * 18.0f * 0.96f, 49.0f, k * 18.5f * 0.96f, 53.0f, 5.0f, rdk(blk, 0.7f));      /* munhequeiras */
        setHead(1);
        headR(sk, 1.0f);
        eyesR(-2.7f, 3.7f, 2.1f, PRGB(40, 26, 20), PRGB(20, 14, 12));
        lB(-6.2f, -5.6f, -1.6f, -4.4f, 1.1f, blkD); lB(6.2f, -5.6f, 1.6f, -4.4f, 1.1f, blkD);
        POLY(blk, 0, -9.6f, -0.4f, -9.4f, 6.0f, -5.0f, 10.4f, 0.0f, 11.6f, 5.0f, 10.4f, 9.4f, 6.0f, 9.6f, -0.4f, 6.0f, 0.6f, 0.0f, 0.0f, -6.0f, 0.6f);
        POLY(ral(blkD, 0x70), 0, 2.0f, 1.0f, 9.6f, -0.4f, 9.4f, 6.0f, 5.0f, 10.4f, 1.0f, 11.4f);
        POLY(blkD, 0, -10.0f, -3.0f, -9.6f, -9.4f, -5.6f, -12.8f, 0.0f, -13.6f, 5.6f, -12.8f, 9.6f, -9.4f, 10.0f, -3.0f, 6.0f, -5.8f, 0.0f, -6.4f, -6.0f, -5.8f);
        lR(-10.0f, -8.8f, 10.0f, -6.6f, red);
        lB(9.6f, -7.4f, 16.0f + sinf(t * 0.08f) * 1.5f, -4.0f, 1.8f, red); lB(9.6f, -7.4f, 15.0f + sinf(t * 0.08f + 1.0f) * 1.5f, -9.4f, 1.6f, rdk(red, 0.8f));
        break; }
    case 4: {   /* ALIEN (cinza) */
        PRgb sk = PRGB(150, 164, 152), skD = rdk(sk, 0.74f), suit = PRGB(64, 68, 88);
        bodyR(suit, rdk(suit, 0.62f), rdk(suit, 0.8f), K, sk, 0.78f, 0);
        lR(-1.2f, 19.0f, 1.2f, cFull ? 54.0f : CUT_V, ral(PRGB(120, 220, 200), 0x60));
        setHead(1);
        lR(-2.8f, 8.0f, 2.8f, 14.0f, skD);
        POLY(sk, 0, 0.0f, -13.8f, 7.6f, -12.6f, 11.4f, -6.8f, 11.2f, 0.0f, 8.6f, 6.8f, 5.0f, 11.4f, 0.0f, 13.2f, -5.0f, 11.4f, -8.6f, 6.8f, -11.2f, 0.0f, -11.4f, -6.8f, -7.6f, -12.6f);
        POLY(ral(skD, 0x70), 0, 3.0f, -13.0f, 7.6f, -12.6f, 11.4f, -6.8f, 11.2f, 0.0f, 8.6f, 6.8f, 5.0f, 11.4f, 2.0f, 12.6f, 3.0f, 2.0f);
        lE(-4.0f, -9.0f, 4.6f, 2.4f, ral(PRGB(230, 240, 232), 0x34));
        if (cBlink) { lB(-8.0f, -1.5f, -2.0f, -0.5f, 1.0f, K); lB(8.0f, -1.5f, 2.0f, -0.5f, 1.0f, K); }
        else {
            POLY(K, 1, 1.2f, -1.6f, 3.4f, -4.4f, 7.2f, -3.6f, 9.0f, 0.2f, 6.4f, 3.6f, 3.0f, 3.8f);
            lD(-6.2f, -1.0f, 0.8f, ral(WH, 0x90)); lD(6.2f, -1.0f, 0.8f, ral(WH, 0x90));
        }
        lD(-0.7f, 5.6f, 0.4f, skD); lD(0.7f, 5.6f, 0.4f, skD);
        lB(-1.8f, 8.6f, 1.8f, 8.6f + (cMood == 2 ? 0.6f : 0.0f), 0.6f, rdk(sk, 0.5f));
        break; }
    case 9: {   /* GATO (jaqueta de couro) */
        PRgb fur = PRGB(212, 132, 58), furD = PRGB(150, 84, 34), furL = PRGB(238, 196, 140), jac = PRGB(40, 42, 54), pink = PRGB(222, 148, 148);
        if (full) { lB(11.0f, 60.0f, 26.0f, 66.0f, 3.6f, fur); lB(26.0f, 66.0f, 31.0f, 50.0f, 3.2f, fur); lB(31.0f, 50.0f, 27.0f, 38.0f, 2.8f, furD); }
        bodyR(jac, rdk(jac, 0.55f), PRGB(34, 36, 46), K, fur, 1.0f, 0);
        POLY(PRGB(214, 210, 204), 0, -5.0f, 15.5f, 5.0f, 15.5f, 2.2f, cFull ? 30.0f : CUT_V, -2.2f, cFull ? 30.0f : CUT_V);
        lB(-17.0f, 19.0f, -8.0f, 15.0f, 2.2f, rdk(jac, 1.5f)); lB(17.0f, 19.0f, 8.0f, 15.0f, 2.2f, rdk(jac, 1.5f));
        setHead(1);
        for (k = -1; k <= 1; k += 2) { lT(k * 4.2f, -8.6f, k * 8.6f, -19.0f, k * 10.4f, -6.0f, fur); lT(k * 5.6f, -9.0f, k * 8.2f, -15.6f, k * 9.4f, -7.2f, pink); }
        POLY(fur, 0, 0.0f, -10.6f, 6.4f, -9.8f, 10.0f, -5.4f, 10.8f, 0.0f, 9.2f, 6.0f, 5.0f, 10.6f, 0.0f, 11.2f, -5.0f, 10.6f, -9.2f, 6.0f, -10.8f, 0.0f, -10.0f, -5.4f, -6.4f, -9.8f);
        POLY(ral(furD, 0x60), 0, 3.0f, -10.0f, 10.0f, -5.4f, 10.8f, 0.0f, 9.2f, 6.0f, 5.0f, 10.6f, 2.0f, 11.0f, 3.0f, 2.0f);
        lB(0.0f, -10.4f, 0.0f, -6.4f, 1.0f, furD); lB(-2.8f, -10.0f, -2.2f, -6.8f, 0.8f, furD); lB(2.8f, -10.0f, 2.2f, -6.8f, 0.8f, furD);
        lE(0.0f, 5.4f, 5.0f, 3.6f, furL);
        for (k = -1; k <= 1; k += 2) {
            if (cBlink) lB(k * 4.2f - 2.0f, -2.2f, k * 4.2f + 2.0f, -2.2f, 0.8f, furD);
            else { lE(k * 4.2f, -2.4f, 2.6f, 1.8f, PRGB(150, 204, 92)); lE(k * 4.2f, -2.4f, 0.55f, 1.7f, K); }
            lB(k * 1.6f, 6.0f, k * 12.5f, 4.2f, 0.4f, ral(WH, 0xa0)); lB(k * 1.8f, 7.2f, k * 12.0f, 8.0f, 0.4f, ral(WH, 0xa0));
        }
        lT(-1.6f, 2.8f, 1.6f, 2.8f, 0.0f, 4.8f, PRGB(214, 120, 124));
        lB(0.0f, 4.8f, 0.0f, 6.4f, 0.6f, K); lB(0.0f, 6.4f, -2.0f, 7.6f, 0.6f, K); lB(0.0f, 6.4f, 2.0f, 7.6f, 0.6f, K);
        break; }
    case 10: {  /* CHAPOLIN COLORADO */
        PRgb red = PRGB(176, 40, 44), redD = PRGB(110, 24, 30), yel = PRGB(224, 178, 62), sk = PRGB(226, 184, 150);
        setHead(1);
        for (k = -1; k <= 1; k += 2) { lB(k * 3.6f, -10.5f, k * 6.4f, -24.0f, 0.8f, redD); lD(k * 6.4f, -24.4f, 1.7f, yel); }
        bodyR(red, redD, red, yel, red, 1.0f, 0);
        if (cFull) { lE(-2.7f, 28.5f, 3.0f, 3.0f, yel); lE(2.7f, 28.5f, 3.0f, 3.0f, yel); lT(-5.5f, 29.6f, 5.5f, 29.6f, 0.0f, 37.0f, yel); }
        if (full) { lR(-13.0f, 52.0f, 13.0f, 56.0f, yel); lR(-13.0f, 57.0f, 13.0f, 72.0f, rdk(red, 0.92f)); }
        setHead(1);
        lE(0.0f, -0.5f, 11.8f, 13.0f, red); lE(4.0f, 1.0f, 8.0f, 11.0f, ral(redD, 0x60));
        POLY(sk, 0, 0.0f, -8.6f, 6.0f, -7.6f, 8.4f, -3.0f, 8.8f, 1.5f, 7.4f, 6.4f, 4.6f, 9.4f, 0.0f, 10.6f, -4.6f, 9.4f, -7.4f, 6.4f, -8.8f, 1.5f, -8.4f, -3.0f, -6.0f, -7.6f);
        POLY(ral(rdk(sk, 0.78f), 0x58), 0, 3.0f, -8.0f, 8.4f, -3.0f, 8.8f, 1.5f, 7.4f, 6.4f, 4.6f, 9.4f, 2.0f, 10.2f, 3.0f, 1.0f);
        eyesR(-2.4f, 3.4f, 2.1f, PRGB(70, 44, 28), rdk(sk, 0.35f));
        browsR(-5.4f, 3.6f, 1.2f, PRGB(60, 36, 28)); noseR(sk); mouthR(6.2f, 2.5f, PRGB(150, 84, 78));
        lB(-8.4f, -5.8f, 8.4f, -5.8f, 1.2f, redD);
        break; }
    case 11: {  /* HACKER */
        PRgb hood = PRGB(46, 50, 62), hoodD = PRGB(22, 24, 32), sk = PRGB(204, 168, 140), cy = PRGB(96, 232, 232);
        if (full) { lR(-29.0f, 40.0f, -16.0f, 52.0f, PRGB(62, 66, 78)); lR(-28.0f, 41.0f, -17.0f, 51.0f, ral(cy, 0x50)); }
        bodyR(hood, hoodD, PRGB(34, 36, 44), PRGB(210, 212, 220), sk, 1.0f, 0);
        if (full) { lR(-9.0f, 40.0f, 9.0f, 50.0f, ral(hoodD, 0x90)); lB(-3.0f, 19.0f, -3.4f, 31.0f, 0.7f, rdk(WH, 0.8f)); lB(3.0f, 19.0f, 3.4f, 29.0f, 0.7f, rdk(WH, 0.8f)); lR(-10.0f, 107.0f, 10.0f, 110.0f, ral(cy, 0x60)); }
        setHead(1);
        lE(0.0f, -1.0f, 12.2f, 13.6f, hood);
        faceR(rmix(sk, hood, 0.22f), PRGB(60, 44, 30), rdk(hood, 0.7f), PRGB(140, 90, 84), 1.0f);
        stubble(sk, 0x80);
        lR(-8.4f, -4.6f, 8.4f, 0.6f, ral(cy, 0x40)); lE(-3.9f, -2.1f, 3.6f, 2.4f, ral(cy, 0x90)); lE(3.9f, -2.1f, 3.6f, 2.4f, ral(cy, 0x90));
        lB(-5.7f, -3.5f, -3.0f, -3.5f, 0.7f, ral(WH, 0xb0)); lB(2.2f, -3.5f, 4.9f, -3.5f, 0.7f, ral(WH, 0xb0));
        lE(0.0f, -9.8f, 11.6f, 4.8f, hood); lE(0.0f, -6.4f, 9.0f, 2.4f, ral(K, 0x70));
        for (k = -1; k <= 1; k += 2) { lE(k * 11.0f, 1.0f, 2.8f, 4.6f, PRGB(30, 40, 48)); lE(k * 11.0f, 1.0f, 1.2f, 3.0f, ral(cy, 0xa0)); }
        arcL(LX(0.0f), LY(-2.0f), LZ(11.0f), LZ(11.4f), 1.02f * CPI, 1.98f * CPI, LZ(1.3f), RCOL(PRGB(30, 40, 48)));
        break; }
    case 12: {  /* PAPAI NOEL */
        PRgb red = PRGB(176, 34, 40), redD = PRGB(112, 20, 28), fur = PRGB(240, 238, 232), sk = PRGB(236, 188, 160);
        bodyR(red, redD, red, K, sk, 1.15f, 0);
        if (full) lE(0.0f, 40.0f, 17.0f, 16.0f, red);
        lR(-3.0f, 17.0f, 3.0f, cFull ? 58.0f : CUT_V, fur);
        if (full) {
            for (k = -1; k <= 1; k += 2) lE(k * 19.5f, 51.0f, 4.6f, 2.6f, fur);
            lR(-17.0f, 50.0f, 17.0f, 56.0f, K); lR(-3.6f, 49.6f, 3.6f, 56.4f, GOLD); lR(-2.2f, 51.0f, 2.2f, 55.0f, K);
            lR(-17.0f, 57.0f, 17.0f, 59.5f, fur);
        }
        setHead(1);
        faceR(sk, PRGB(76, 110, 150), fur, PRGB(190, 100, 100), 1.0f);
        lE(-6.4f, 3.4f, 2.6f, 1.8f, PRGBA(230, 120, 120, 0x50)); lE(6.4f, 3.4f, 2.6f, 1.8f, PRGBA(230, 120, 120, 0x50));
        POLY(fur, 0, -9.2f, 1.0f, -10.6f, 10.0f, -7.0f, 20.0f, -3.0f, 27.0f, 0.0f, 29.0f, 3.0f, 27.0f, 7.0f, 20.0f, 10.6f, 10.0f, 9.2f, 1.0f, 4.6f, 5.8f, 0.0f, 4.4f, -4.6f, 5.8f);
        POLY(ral(PRGB(170, 170, 184), 0x70), 0, 2.0f, 8.0f, 9.6f, 8.0f, 6.4f, 20.0f, 1.6f, 27.0f);
        POLY(fur, 1, 0.0f, 4.2f, 4.8f, 3.2f, 9.4f, 6.0f, 8.0f, 8.6f, 3.6f, 6.4f, 0.0f, 6.8f);
        POLY(red, 0, -10.4f, -5.8f, -9.6f, -12.0f, -4.0f, -16.5f, 3.0f, -19.0f, 10.0f, -17.0f, 14.0f, -11.0f, 12.4f, -7.0f, 10.4f, -5.8f);
        POLY(ral(redD, 0x70), 0, 3.0f, -17.5f, 10.0f, -17.0f, 14.0f, -11.0f, 12.4f, -7.0f, 10.4f, -5.8f, 4.0f, -6.0f);
        lE(0.0f, -6.4f, 11.2f, 2.8f, fur); lD(14.0f, -10.6f, 3.0f, fur);
        for (k = -1; k <= 1; k += 2) ring(LX(k * 3.7f), LY(-2.5f), LZ(3.0f), RCOL(GOLD));
        lB(-0.7f, -2.5f, 0.7f, -2.5f, 0.4f, GOLD);
        break; }
    case 13: {  /* MESTRE DO TEMPO */
        PRgb robe = PRGB(36, 54, 114), robeD = PRGB(20, 32, 76), sk = PRGB(214, 176, 144), hair = PRGB(178, 178, 190);
        if (full) POLY(robe, 0, -15.0f, 56.0f, 15.0f, 56.0f, 20.0f, 112.0f, -20.0f, 112.0f);
        bodyR(robe, robeD, robe, PRGB(44, 34, 28), sk, 1.05f, 1);
        if (full) { lR(-14.0f, 52.0f, 14.0f, 56.5f, GOLD); lB(-8.0f, 58.0f, -11.0f, 112.0f, 1.2f, ral(GOLD, 0x90)); lB(8.0f, 58.0f, 11.0f, 112.0f, 1.2f, ral(GOLD, 0x90)); }
        lB(-9.0f, 15.0f, -9.0f, cFull ? 52.0f : CUT_V, 1.4f, ral(GOLD, 0xa0)); lB(9.0f, 15.0f, 9.0f, cFull ? 52.0f : CUT_V, 1.4f, ral(GOLD, 0xa0));
        if (cFull) { lD(0.0f, 30.0f, 6.4f, GOLD); lD(0.0f, 30.0f, 5.2f, PRGB(236, 232, 218)); lB(0.0f, 30.0f, 0.0f, 25.6f, 0.8f, K); lB(0.0f, 30.0f, 3.2f, 31.4f, 0.8f, K); }
        setHead(1);
        lE(0.0f, -1.0f, 12.6f, 14.0f, robe); lE(0.0f, 0.5f, 10.6f, 11.8f, rdk(robe, 0.4f));
        faceR(sk, PRGB(60, 98, 142), hair, PRGB(150, 96, 90), 1.0f);
        lE(0.0f, -9.6f, 11.8f, 4.8f, robe); lB(-10.0f, -8.0f, 10.0f, -8.0f, 1.0f, GOLD);
        POLY(hair, 0, -3.0f, 9.0f, 3.0f, 9.0f, 1.8f, 14.8f, 0.0f, 16.4f, -1.8f, 14.8f);
        POLY(hair, 1, 0.0f, 4.6f, 3.8f, 3.8f, 7.0f, 6.0f, 5.4f, 7.4f, 3.0f, 6.2f, 0.0f, 6.6f);
        ring(LX(3.7f), LY(-2.5f), LZ(3.2f), RCOL(GOLD)); lE(3.7f, -2.5f, 3.0f, 3.0f, PRGBA(180, 220, 255, 0x28)); lB(6.6f, -0.2f, 9.6f, 14.0f, 0.4f, GOLD);
        break; }
    case 14: {  /* GRINCH */
        PRgb fur = PRGB(106, 152, 74), furD = PRGB(66, 104, 46), furL = PRGB(152, 192, 108), red = PRGB(176, 34, 40);
        bodyR(fur, furD, rdk(fur, 0.9f), furD, fur, 0.9f, 0);
        if (cFull) lE(0.0f, 40.0f, 9.0f, 13.0f, ral(furL, 0x80));            /* barriga (no busto ela ficava solta embaixo do queixo) */
        if (full) { lR(-12.0f, 52.0f, 12.0f, 56.0f, red); for (k = -1; k <= 1; k += 2) for (q = 0; q < 4; q++) lT(k * 18.0f - 1.2f, 40.0f + q * 4.0f, k * 18.0f + 1.2f, 40.0f + q * 4.0f, k * 22.0f, 41.5f + q * 4.0f, rdk(fur, 0.85f)); }
        setHead(1);
        for (k = -1; k <= 1; k += 2) lT(k * 8.6f, -3.0f, k * 16.5f, -9.0f, k * 9.6f, 3.4f, fur);
        POLY(fur, 0, 0.0f, -11.0f, 6.2f, -10.2f, 9.8f, -5.6f, 10.4f, 0.5f, 8.4f, 6.4f, 4.6f, 10.8f, 0.0f, 11.8f, -4.6f, 10.8f, -8.4f, 6.4f, -10.4f, 0.5f, -9.8f, -5.6f, -6.2f, -10.2f);
        POLY(ral(furD, 0x68), 0, 3.0f, -10.6f, 9.8f, -5.6f, 10.4f, 0.5f, 8.4f, 6.4f, 4.6f, 10.8f, 2.0f, 11.4f, 3.0f, 2.0f);
        for (k = -1; k <= 1; k += 2) {
            if (cBlink) lB(k * 3.9f - 2.2f, -2.2f, k * 3.9f + 2.2f, -2.2f, 0.9f, furD);
            else { lE(k * 3.9f, -2.3f, 2.6f, 1.5f, PRGB(238, 216, 72)); lE(k * 3.9f, -2.3f, 0.5f, 1.3f, K); lE(k * 3.9f, -3.2f, 2.8f, 0.7f, ral(PRGB(150, 30, 20), 0x80)); }
            lB(k * 0.8f, -4.2f, k * 7.0f, -6.8f, 1.8f, furD);
        }
        lE(0.0f, 3.4f, 2.8f, 1.8f, furD);
        lB(-3.6f, 7.6f, 0.0f, 8.6f, 0.9f, K); lB(0.0f, 8.6f, 4.8f, 6.0f, 0.9f, K); lT(1.4f, 8.0f, 3.2f, 7.0f, 2.4f, 9.2f, WH);
        POLY(red, 0, -10.4f, -5.4f, -9.6f, -12.0f, -4.0f, -16.5f, 3.0f, -18.5f, 10.0f, -17.0f, 14.0f, -11.0f, 12.4f, -7.0f, 10.4f, -5.6f);
        lE(0.0f, -6.2f, 11.2f, 2.8f, PRGB(240, 238, 232)); lD(14.0f, -10.6f, 3.0f, PRGB(240, 238, 232));
        break; }
    case 15: {  /* POSEIDON */
        PRgb sk = PRGB(206, 166, 134), tun = PRGB(36, 144, 156), tunD = PRGB(20, 96, 108), hair = PRGB(66, 126, 186), hairL = PRGB(150, 200, 240), cor = PRGB(222, 112, 100);
        if (full) { lB(27.0f, 18.0f, 27.0f, 118.0f, 2.2f, GOLD); lB(20.0f, 8.0f, 34.0f, 8.0f, 2.0f, GOLD); lB(20.0f, 8.0f, 20.0f, 22.0f, 1.8f, GOLD); lB(27.0f, 2.0f, 27.0f, 18.0f, 1.8f, GOLD); lB(34.0f, 8.0f, 34.0f, 22.0f, 1.8f, GOLD); }
        setHead(1);
        POLY(hair, 1, -9.4f, -3.0f, -12.8f, 8.0f, -11.6f, 22.0f, -7.0f, 28.0f, -5.0f, 12.0f);
        bArm = sk; bArmOn = 1;
        bodyR(tun, tunD, tun, GOLD, sk, 1.18f, 0);
        bArmOn = 0;
        lB(-14.0f, 18.0f, 13.0f, cFull ? 52.0f : CUT_V, 1.8f, GOLD);
        POLY(sk, 0, -14.0f, 17.0f, 14.0f, 17.0f, 14.0f, cFull ? 31.0f : CUT_V, -14.0f, cFull ? 31.0f : CUT_V);
        lB(0.0f, 20.0f, 0.0f, cFull ? 30.0f : CUT_V, 0.5f, ral(rdk(sk, 0.7f), 0x90)); lB(-14.0f, 17.4f, 14.0f, 17.4f, 1.2f, ral(rdk(sk, 0.8f), 0x80));
        lB(-14.0f, 18.0f, 13.0f, cFull ? 52.0f : CUT_V, 1.8f, GOLD);
        setHead(1);
        faceR(sk, PRGB(66, 112, 156), hair, PRGB(150, 90, 84), 1.0f);
        POLY(hair, 0, -9.2f, 3.0f, -9.8f, 11.0f, -6.0f, 18.0f, -2.0f, 23.0f, 0.0f, 25.0f, 2.0f, 23.0f, 6.0f, 18.0f, 9.8f, 11.0f, 9.2f, 3.0f, 5.0f, 6.4f, 0.0f, 5.0f, -5.0f, 6.4f);
        POLY(ral(hairL, 0x70), 0, -4.0f, 9.0f, -1.0f, 8.0f, -2.0f, 20.0f, -4.0f, 17.0f);
        POLY(hair, 1, 0.0f, 4.6f, 4.0f, 3.8f, 7.6f, 6.2f, 6.0f, 7.8f, 3.0f, 6.2f, 0.0f, 6.6f);
        POLY(hair, 0, -10.0f, -3.0f, -9.4f, -9.2f, -5.6f, -12.2f, 0.0f, -12.8f, 5.6f, -12.2f, 9.4f, -9.2f, 10.0f, -3.0f, 6.0f, -7.0f, 0.0f, -7.6f, -6.0f, -7.0f);
        lR(-9.6f, -9.4f, 9.6f, -7.4f, GOLD);
        for (k = -3; k <= 3; k++) lT(k * 2.8f - 1.5f, -9.4f, k * 2.8f + 1.5f, -9.4f, k * 2.8f, -14.5f - (k == 0 ? 2.4f : 0.0f) + (k & 1 ? 1.0f : 0.0f), cor);
        break; }
    case 16: {  /* COVEIRO */
        PRgb sk = PRGB(188, 194, 182), coat = PRGB(34, 34, 42), coatD = PRGB(16, 16, 22), hat = PRGB(22, 22, 28), beard = PRGB(72, 68, 62);
        if (full) { lB(-28.0f, 38.0f, -28.0f, 112.0f, 2.2f, PRGB(112, 82, 52)); lQ(-32.0f, 104.0f, -24.0f, 104.0f, -25.0f, 118.0f, -31.0f, 118.0f, PRGB(146, 152, 158)); lR(-31.0f, 36.0f, -25.0f, 39.0f, PRGB(112, 82, 52)); }
        if (full) POLY(coat, 0, -14.0f, 56.0f, 14.0f, 56.0f, 19.0f, 98.0f, -19.0f, 98.0f);
        bodyR(coat, coatD, PRGB(30, 30, 36), K, sk, 1.0f, 1);
        POLY(PRGB(150, 152, 150), 0, -5.0f, 15.5f, 5.0f, 15.5f, 2.4f, cFull ? 30.0f : CUT_V, -2.4f, cFull ? 30.0f : CUT_V);
        if (cFull) { lT(-8.5f, 15.0f, -2.0f, 17.0f, -10.0f, 42.0f, coatD); lT(8.5f, 15.0f, 2.0f, 17.0f, 10.0f, 42.0f, coatD); }
        if (full) { lR(-14.0f, 54.0f, 14.0f, 57.0f, coatD); lD(0.0f, 40.0f, 1.0f, GOLD); lD(0.0f, 46.0f, 1.0f, GOLD); }
        setHead(1);
        faceR(sk, PRGB(60, 76, 62), PRGB(46, 44, 42), PRGB(120, 100, 100), 0.95f);
        lE(-3.7f, -1.4f, 3.0f, 2.2f, PRGBA(60, 70, 66, 0x70)); lE(3.7f, -1.4f, 3.0f, 2.2f, PRGBA(60, 70, 66, 0x70));
        lE(-6.2f, 4.6f, 2.0f, 3.4f, PRGBA(70, 80, 74, 0x50)); lE(6.2f, 4.6f, 2.0f, 3.4f, PRGBA(70, 80, 74, 0x50));
        stubble(sk, 0xb0);
        POLY(beard, 0, -4.0f, 9.0f, 4.0f, 9.0f, 3.0f, 15.0f, 0.0f, 17.0f, -3.0f, 15.0f);
        lE(0.0f, -9.4f, 14.2f, 2.8f, hat);
        lR(-8.4f, -23.0f, 8.4f, -9.4f, hat); lE(0.0f, -23.0f, 8.4f, 1.8f, rdk(hat, 1.5f)); lR(-8.4f, -13.0f, 8.4f, -10.6f, PRGB(48, 72, 56));
        lR(3.0f, -22.0f, 8.4f, -9.4f, ral(K, 0x60));
        break; }
    default: break;
    }
}

/* menu de tacos: foto do taco, nome e estatisticas */
/* catalogo: ordem das fichas (padrao primeiro, depois os tacos de personagem) */
/* raridades dos personagens (e dos tacos deles): 0 RARO, 1 SUPER RARO, 2 EPICO, 3 MISTICO, 4 LENDARIO, 5 ULTRA LENDARIO */
static const char *RAR_NAME[6] = { "RARO", "SUPER RARO", "EPICO", "MISTICO", "LENDARIO", "ULTRA LENDARIO" };
static u64 rarCol(int r)
{
    switch (r) {
    case 0:  return COL(120,190,255);
    case 1:  return COL(110,230,150);
    case 2:  return COL(200,120,255);
    case 3:  return COL(255,110,190);
    case 4:  return COL(255,215,70);
    case 5: {                                             /* ULTRA LENDARIO: cor que corre pelo arco-iris (tons vivos, sempre brilhantes) */
        float t = menuT * 0.06f;
        return COL(155 + (int)(100.0f * sinf(t)), 155 + (int)(100.0f * sinf(t + 2.094f)), 155 + (int)(100.0f * sinf(t + 4.189f)));
    }
    default: return COL(255,215,70);
    }
}
/* ULTRA LENDARIO: Coveiro e Chapolin | LENDARIO: Grinch e Policial | MISTICO: Vampiro, Mago, Papai Noel e Mestre do Tempo | EPICO: Hacker, Poseidon e Gato |
   SUPER RARO: Viking, Ninja e Pirata | RARO: Pinguim, Robo, Alien e Cowboy */
static const int CHAR_RAR[NCHARS] = { 0, 0, 1, 1, 0, 0, 3, 3, 1, 2, 5, 2, 3, 3, 4, 2, 5, 4, 0, 4, 4 };

/* catalogo: ordem das fichas, por categoria (padrao, paises e depois os tacos de personagem por raridade) */
static const int CAT[NCUES] = { 0, 1, 2, 3, 4, 5, 8, 9,   13, 19, 20, 21, 22, 23,   7, 12, 26, 27,   11, 10, 6,   16, 18, 25, 29,   14, 15, 28,   24, 31, 33, 34,   30, 17,   32 };
static int catPos(int c) { int i; for (i = 0; i < NCUES; i++) if (CAT[i] == c) return i; return 0; }
#define NCATT 7                                                       /* abas do catalogo: PADRAO | PAISES | RARO | EPICO | LENDARIO | ULTRA */
static const int CATT_S[NCATT + 1] = { 0, 8, 14, 21, 28, 32, 34, 35 };      /* 1a ficha (posicao em CAT) de cada aba */
static const char *CATT_N[NCATT] = { "PADRAO", "PAISES", "RARO", "EPICO", "LENDARIO", "ULTRA", "SECRETO" };
static int catTab(int pos) { int t, r = 0; for (t = 0; t < NCATT; t++) if (CATT_S[t] <= pos) r = t; return r; }


/* texto que encolhe para caber em maxw pixels (evita sair da caixa / encostar em outro texto) */
static void textFit(float x, float y, float sc, u64 c, const char *t, float maxw)
{
    float w = tw(sc, t);
    if (w > maxw && w > 0.0f) sc *= maxw / w;
    text(x, y, sc, c, t);
}

static void uiFoot(int n, const int *ks, const char *const *ls);

/* CATALOGO DE TACOS (estilo 8 Ball Pool): abas em cima, um cartao por taco (nome, raridade, taco comprido, barras de atributos e botao USANDO/EQUIPAR)
   e, embaixo, a habilidade do taco selecionado. Cima/Baixo escolhe, Esq/Dir ou L1/R1 troca de aba, X equipa, O/SELECT volta */
static void drawCueMenu(void)
{
    static const char *SN[4] = { "FORCA", "MIRA", "GIRO", "TEMPO" };
    static const char *AD[NAB][2] = {
        { "", "" },
        { "A BRANCA SAI COMO UMA BALA: +50% DE VELOCIDADE", "E SEM EFEITO. O TACO DISPARA COM UM CLARAO." },
        { "O GELO COBRE A MESA: AS BOLAS DESLIZAM MUITO", "MAIS LONGE (QUASE SEM ATRITO) NESTA TACADA." },
        { "DEPOIS DA BATIDA, A BOLA ALVO CURVA SUAVEMENTE EM", "DIRECAO A CACAPA QUE JA ESTA MIRANDO (SEM IMA)." },
        { "TODAS AS CACAPAS FICAM 45% MAIORES NESTA TACADA,", "COM ARO DOURADO. A CHAMINE DO PAPAI NOEL!" },
        { "TRAVA A MIRA NA MELHOR TACADA (O DE NOVO TROCA", "A OPCAO), MOSTRA O CAMINHO E A FORCA IDEAL." },
        { "A BOLA ALVO EXPLODE E EMPURRA PARA LONGE", "AS BOLAS QUE ESTAO PERTO DELA." },
        { "+20% DE FORCA E A BRANCA PARA NA HORA AO", "BATER NA BOLA (TACADA CORTADA)." },
        { "A BRANCA FAZ UMA CURVA FORTE (EFEITO X2,5)", "MESMO SEM USAR L2/R2." },
        { "CHAPULIN! A MARRETADA FAZ A BOLA ALVO DAR UM PULO DE", "GAFANHOTO E VOAR POR CIMA DAS OUTRAS BOLAS." },
        { "DEPOIS DE QUALQUER TACADA, VOCE PODE VOLTAR NO", "TEMPO E REFAZER A JOGADA - SE QUISER." },
        { "PODER SORTEADO CONFORME A MESA (PUXAO VERDE OU BAGUNCA) E", "MOSTRADO ANTES. NAO USOU NA TACADA? SORTEIA OUTRO." },
        { "", "" },
        { "UMA ONDA GIGANTE EMPURRA TODAS AS BOLAS DA MESA", "NA DIRECAO DA CACAPA MAIS PROXIMA (FORCA FRACA)." },
        { "A BRANCA CURVA SOZINHA E PERSEGUE A BOLA CERTA MAIS", "PERTO DA SUA MIRA, ATE A PRIMEIRA BATIDA." },
        { "AS SUAS BOLAS SAO PUXADAS PARA A CACAPA MAIS PROXIMA", "(FORCA FRACA). MESA ABERTA: TODAS, MENOS A 8." },
        { "AMALDICOA O ADVERSARIO: NA PROXIMA TACADA DELE", "OS BOTOES DE MIRAR FICAM INVERTIDOS E A FORCA FALHA AS VEZES." },
        { "NAO PERDE A VEZ: SE NAO ENCACAPAR, VOCE JOGA DE NOVO.", "PERDOA FALTA E SUICIDIO. SE ENCACAPAR, NAO GASTA." },
        { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" } };
    const CueDef *cd = &CUES[cueMenuSel];
    int ab = CUE_AB[cueMenuSel], ch = cueChar(cueMenuSel), tb = ch >= 0 ? CHAR_TAB[ch] : -1;
    int pos = catPos(cueMenuSel), tab = catTab(pos), n = CATT_S[tab + 1] - CATT_S[tab], idx = pos - CATT_S[tab];
    int V = 4, top, i, t, k, q;
    char buf[72];
    float x0, maxw;
    (void)cd;

    rect(0, 0, 640, 448, COL(30, 31, 42));
    rect(0, 0, 640, 38, COL(40, 41, 56));
    rect(0, 38, 640, 39, COL(70, 72, 92));
    text(18, 14, 0.3f, COL(150, 160, 178), pname(cur));
    text(320.0f - tw(0.62f, "TACOS") * 0.5f, 8, 0.62f, COL(255, 215, 70), "TACOS");

    for (t = 0; t < NCATT; t++) {                                     /* abas */
        float x1 = 8.0f + t * 89.5f, x2 = x1 + 86.0f;
        int on = (t == tab);
        cham(x1, on ? 42.0f : 46.0f, x2, 70.0f, 4.0f, on ? COL(20, 21, 30) : COL(76, 78, 104));
        if (on) rect(x1 + 10, 68, x2 - 10, 70, COL(255, 215, 70));
        {
            float sc = 0.36f, w = tw(sc, CATT_N[t]);
            if (w > 78.0f) { sc *= 78.0f / w; w = 78.0f; }
            text((x1 + x2) * 0.5f - w * 0.5f, on ? 50.0f : 52.0f, sc, t == 5 ? rarCol(5) : (on ? COL(255, 230, 110) : COL(225, 228, 240)), CATT_N[t]);
        }
    }
    rect(0, 70, 640, 71, COL(70, 72, 92));

    top = idx - 1; if (top > n - V) top = n - V; if (top < 0) top = 0;
    for (i = 0; i < V && top + i < n; i++) {                          /* um cartao por taco */
        int c = CAT[CATT_S[tab] + top + i], sel = (c == cueMenuSel), eq = (c == cueSel[cur]), cc = cueChar(c);
        const CueDef *d = &CUES[c];
        int v4[4];
        const char *rn;
        u64 rc;
        float y = 76.0f + i * 65.0f;
        v4[0] = d->force; v4[1] = d->aim; v4[2] = d->effect; v4[3] = d->ctl;
        if (sel) cham(12, y - 2, 608, y + 60, 5.0f, CA(255, 215, 60, 0xd0 + (int)(0x2f * sinf(menuT * 0.15f))));
        cham(14, y, 606, y + 58, 4.0f, sel ? COL(88, 90, 124) : COL(66, 68, 92));
        rect(16, y, 604, y + 1, CA(255, 255, 255, 0x1c));
        textFit(24, y + 5, 0.46f, COL(255, 255, 255), d->name, 190.0f);
        if (cc >= 0) { rn = RAR_NAME[CHAR_RAR[cc]]; rc = rarCol(CHAR_RAR[cc]); }
        else if (c == 13 || (c >= 19 && c <= 23)) { rn = "PAIS"; rc = COL(120, 235, 150); }
        else { rn = "PADRAO"; rc = COL(255, 215, 70); }
        text(332.0f - tw(0.3f, rn), y + 8, 0.3f, rc, rn);
        drawCue(34.0f, y + 38.0f, 0.0f, 0x80, 3.14159265f, c);
        for (k = 0; k < 4; k++) {                                      /* barras: 10 gomos */
            float yy = y + 6.0f + k * 12.0f;
            text(346, yy, 0.26f, COL(235, 236, 246), SN[k]);
            for (q = 0; q < 10; q++)
                rect(396.0f + q * 8.0f, yy + 1, 396.0f + q * 8.0f + 7.0f, yy + 8, q < (v4[k] + 5) / 10 ? COL(225, 228, 245) : COL(52, 54, 72));
        }
        cham(494, y + 11, 596, y + 47, 5.0f, eq ? COL(100, 102, 146) : COL(58, 168, 80));
        rect(498, y + 12, 592, y + 14, CA(255, 255, 255, 0x22));
        {
            const char *bl = eq ? "USANDO" : "EQUIPAR";
            text(545.0f - tw(0.42f, bl) * 0.5f, y + 22, 0.42f, COL(255, 255, 255), bl);
        }
    }
    if (n > V) {                                                      /* barra de rolagem */
        float th = 256.0f * V / n, ty = 76.0f + (256.0f - th) * top / (n - V);
        rect(612, 76, 618, 332, COL(46, 48, 64));
        rect(612, ty, 618, ty + th, COL(120, 122, 170));
    }

    /* habilidade do taco selecionado */
    hbox(14, 338, 606, 396, ab ? CA(255, 215, 60, 0x70) : CA(90, 96, 112, 0x60), CA(14, 18, 32, 0xa0));
    x0 = 24.0f;
    if (ch >= 0) { drawChar(ch, 44.0f, 372.0f, 0.4f, 0, menuT, 0); x0 = 74.0f; }
    maxw = 596.0f - x0;
    if (tb >= 0) {
        sprintf(buf, "MESA: %s", TABLES[tb].name);
        text(596.0f - tw(0.26f, buf), 343, 0.26f, COL(150, 220, 255), buf);
    }
    if (ab) {
        sprintf(buf, "HABILIDADE: %s", AB_NAME[ab]);
        textFit(x0, 341, 0.38f, COL(255, 215, 70), buf, maxw - 150.0f);
        if (ab == AB_COVEIRO) {
            textFit(x0, 355, 0.25f, COL(215, 220, 232), "ENTERRO: CURVA UM POUCO A BOLA ALVO PARA A CACAPA A FRENTE", maxw);
            textFit(x0, 365, 0.25f, COL(215, 220, 232), "COVA: CACAPA EXTRA NO MEIO DA MESA; A BOLA QUE CAI CONTA", maxw);
            textFit(x0, 375, 0.25f, COL(215, 220, 232), "RESSUSCITAR: VOLTA A ULTIMA BOLA DO ADVERSARIO (FANTASMA)", maxw);
        } else if (ab == AB_MARRETA) {
            textFit(x0, 355, 0.25f, COL(215, 220, 232), "CORNETA: PARALISA UMA BOLA DO ADVERSARIO POR 1 RODADA", maxw);
            textFit(x0, 365, 0.25f, COL(215, 220, 232), "CHIQUITOLINA: BOLAS DO ADVERSARIO MENORES, LENTAS E -25% DE FORCA", maxw);
            textFit(x0, 375, 0.25f, COL(215, 220, 232), "MARRETA BIONICA: BOLAS MAIS RAPIDAS E DEMORAM PARA PARAR", maxw);
        } else if (ab == AB_POLICIAL) {
            textFit(x0, 355, 0.25f, COL(215, 220, 232), "ALGEMAS: PRENDE UMA BOLA DO ADVERSARIO POR 1 JOGADA. NADA A MOVE", maxw);
            textFit(x0, 365, 0.25f, COL(215, 220, 232), "SIRENE: O ADVERSARIO JOGA SEM LINHA GUIA NA PROXIMA JOGADA", maxw);
            textFit(x0, 375, 0.25f, COL(215, 220, 232), "QUADRADO TROCA A BOLA QUE VAI SER PRESA", maxw);
        } else if (ab == AB_ILUSIONISTA) {
            textFit(x0, 355, 0.25f, COL(215, 220, 232), "TROCA: A BRANCA TROCA DE LUGAR COM UMA BOLA SUA E VOCE MIRA DE LA (X TELEPORTA)", maxw);
            textFit(x0, 365, 0.25f, COL(215, 220, 232), "CARTOLA: UMA BOLA DO ADVERSARIO SOME E VOLTA NA JOGADA DELE, LONGE DAS CACAPAS", maxw);
            textFit(x0, 375, 0.25f, COL(215, 220, 232), "CORINGA: A FALTA OU O SUICIDIO DESTA TACADA E PERDOADO. QUADRADO TROCA A BOLA", maxw);
        } else if (ab == AB_CONSTRUTOR) {
            textFit(x0, 355, 0.25f, COL(215, 220, 232), "PAREDE: 3 BLOCOS FECHAM O CAMINHO DA BOLA ALVO DO ADVERSARIO ATE A CACAPA", maxw);
            textFit(x0, 365, 0.25f, COL(215, 220, 232), "ENTULHO: 3 BLOCOS SOLTOS EM LUGARES ALEATORIOS DA MESA", maxw);
            textFit(x0, 375, 0.25f, COL(215, 220, 232), "OS BLOCOS DURAM ATE O FIM DA JOGADA DO ADVERSARIO. QUADRADO TROCA A BOLA", maxw);
        } else {
            textFit(x0, 357, 0.27f, COL(215, 220, 232), AD[ab][0], maxw);
            textFit(x0, 369, 0.27f, COL(215, 220, 232), AD[ab][1], maxw);
        }
        if (!abilOn) textFit(x0, 385, 0.25f, COL(255, 120, 110), "HABILIDADES DESLIGADAS NESTA PARTIDA", maxw);
        else {
            sprintf(buf, (ab == AB_COVEIRO || ab == AB_POLICIAL || ab == AB_MARRETA || ab == AB_CONSTRUTOR || ab == AB_ILUSIONISTA) ? "O NA MIRA ARMA E TROCA O PODER - RECARGA %d TACADAS" : "APERTE O NA MIRA - RECARREGA EM %d TACADAS", AB_COOL);
            textFit(x0, 385, 0.25f, COL(0, 255, 200), buf, maxw);
        }
    } else {
        text(x0, 341, 0.38f, COL(130, 138, 155), "SEM HABILIDADE ESPECIAL");
        if (cueMenuSel == 13 || (cueMenuSel >= 19 && cueMenuSel <= 23)) text(x0, 358, 0.28f, COL(120, 235, 150), "TACO COM AS CORES DA BANDEIRA - SO ATRIBUTOS");
        else text(x0, 358, 0.28f, COL(120, 128, 145), "TACO DE ATRIBUTOS (FORCA, MIRA, GIRO, TEMPO)");
        if (tb < 0 && ch >= 0) text(x0, 372, 0.26f, COL(120, 128, 145), "MESA: LIVRE");
    }
    {
        static const int fk[4] = { 6, 7, 0, 1 };
        static const char *const fl[4] = { "ESCOLHER", "ABA", "EQUIPAR", "VOLTAR" };
        uiFoot(4, fk, fl);
    }
}
/* ---------- menu inicial animado ---------- */
#define NMB 10
#define MBR 13.0f
static const int MB_ID[NMB] = { 0, 1, 3, 5, 8, 9, 11, 13, 14, 2 };

static void menuInit(void)
{
    int i;
    duoRestore();
    for (i = 0; i < 16; i++) b[i].in = 0;
    for (i = 0; i < NMB; i++) {
        int id = MB_ID[i];
        float a = (rnd() % 628) / 100.0f, sp = 32.0f + (float)(rnd() % 40);
        b[id].in = 1; resetOrient(id);
        b[id].x = 50.0f + (float)(rnd() % 540); b[id].y = 40.0f + (float)(rnd() % 370);
        b[id].vx = cosf(a) * sp; b[id].vy = sinf(a) * sp;
    }
}

static void menuUpdate(void)
{
    int i, j;
    const float dt = 1.0f / 60.0f;
    const float ymin = 292.0f;                                 /* as bolas rolam so na faixa da mesa */
    for (i = 0; i < NMB; i++) {
        Ball *p = &b[MB_ID[i]];
        p->x += p->vx * dt; p->y += p->vy * dt;
        if (ymin > 0.0f && p->y < ymin - 1.0f) p->y = ymin + MBR + fmodf(p->x * 1.7f, 120.0f);   /* veio de outra tela: espalha */
        if (p->x < MBR)          { p->x = MBR;          p->vx =  fabsf(p->vx); }
        if (p->x > 640.0f - MBR) { p->x = 640.0f - MBR; p->vx = -fabsf(p->vx); }
        if (p->y < ymin + MBR)   { p->y = ymin + MBR;   p->vy =  fabsf(p->vy); }
        if (p->y > 448.0f - MBR) { p->y = 448.0f - MBR; p->vy = -fabsf(p->vy); }
        spinBall(MB_ID[i], dt);
    }
    for (i = 0; i < NMB; i++)
        for (j = i + 1; j < NMB; j++) {
            Ball *p = &b[MB_ID[i]], *q = &b[MB_ID[j]];
            float dx = q->x - p->x, dy = q->y - p->y, d2 = dx*dx + dy*dy, d, nx, ny, ov, rv;
            if (d2 >= 4*MBR*MBR || d2 < 0.01f) continue;
            d = sqrtf(d2); nx = dx / d; ny = dy / d; ov = (2*MBR - d) * 0.5f;
            p->x -= nx*ov; p->y -= ny*ov; q->x += nx*ov; q->y += ny*ov;
            rv = (p->vx - q->vx) * nx + (p->vy - q->vy) * ny;
            if (rv > 0) { p->vx -= rv*nx; p->vy -= rv*ny; q->vx += rv*nx; q->vy += rv*ny; }
        }
}

/* texto centralizado (largura estimada) */
static void textC(float y, float sc, u64 c, const char *t)
{ text(320.0f - tw(sc, t) * 0.5f, y, sc, c, t); }

/* fundo (estilo 8 Ball Pool): por do sol, predios, palmeiras e mesa com bolas rolando */
static void palmTree(float x, float h, float lean)         /* silhueta de palmeira */
{
    static const float FX[7] = { -50, -38, -20, 0, 20, 38, 50 }, FY[7] = { 10, -4, -15, -20, -15, -4, 10 };
    float tx = x + lean, ty = 270.0f - h, sw = 3.0f * sinf(menuT * 0.03f + x);
    int k;
    u64 c = COL(24, 10, 44);
    quad(x - 3.5f, 270, x + 3.5f, 270, tx + 2.0f, ty, tx - 2.0f, ty, c);
    for (k = 0; k < 7; k++)
        tri(tx, ty, tx + FX[k] * 0.55f + sw, ty + FY[k] * 0.55f - 9.0f, tx + FX[k] + sw, ty + FY[k] + 9.0f, c);
}

#if GFX_ROUND
static u64 skyCol(float f)
{
    int r, gg, bl;
    if (f < 0.55f) { float u = f / 0.55f; r = 54 + (int)(150 * u); gg = 20 + (int)(30 * u); bl = 100 + (int)(10 * u); }
    else           { float u = (f - 0.55f) / 0.45f; r = 204 + (int)(51 * u); gg = 50 + (int)(100 * u); bl = 110 - (int)(40 * u); }
    return COL(r, gg, bl);
}
#endif
static void slant(float x1, float y1, float x2, float y2, float sk, u64 c);   /* definida mais abaixo (formas inclinadas) */
static void drawBackdropEx(int withBalls)
{
    int k, i;
    (void)skyCol; (void)palmTree;                                    /* o cenario antigo (bar) deixou de ser usado */
    /* ARENA: palco escuro com fachos de luz, listras e um piso com grade em perspectiva */
    gradV(0, 0, 640, 268, COL(6, 8, 20), COL(34, 14, 50));
    gradV(0, 268, 640, 448, COL(22, 12, 38), COL(3, 3, 10));
    quad(40, 0, 130, 0, 330, 268, 60, 268, CA(255, 70, 50, 0x0c));                                 /* facho vermelho */
    quad(70, 0, 110, 0, 220, 268, 120, 268, CA(255, 120, 80, 0x0a));
    quad(510, 0, 600, 0, 580, 268, 310, 268, CA(60, 140, 255, 0x0c));                               /* facho azul */
    quad(530, 0, 570, 0, 520, 268, 420, 268, CA(120, 180, 255, 0x0a));
    for (i = 0; i < 10; i++) {                                       /* listras diagonais correndo devagar */
        float x = fmodf(i * 70.0f + menuT * 0.6f, 700.0f) - 30.0f;
        if (x >= 0.0f && x + 70.0f < 640.0f) slant(x, 0, x + 10.0f, 268, 60.0f, CA(255, 255, 255, 0x05));
    }
    gradV(0, 232, 640, 268, CA(255, 120, 30, 0x00), CA(255, 120, 30, 0x2c));                        /* brilho do horizonte */
    rect(0, 266, 640, 269, CA(255, 150, 40, 0x78));
    for (k = 1; k < 10; k++) { float y = 268.0f + (float)(k * k) * 2.0f; line(0, y, 640, y, CA(90, 150, 255, 0x22)); }
    for (i = -9; i <= 9; i++) line(320.0f + i * 16.0f, 268, 320.0f + i * 96.0f, 448, CA(90, 150, 255, 0x1c));
    ell(320.0f, 340.0f, 250.0f, 54.0f, CA(255, 140, 50, 0x0a));
    for (i = 0; i < 14; i++) {                                       /* faiscas subindo */
        float sp = 0.4f + (i % 4) * 0.2f, y = 448.0f - fmodf(menuT * sp + i * 53.0f, 448.0f), x = 20.0f + (float)((i * 43) % 600) + 6.0f * sinf(menuT * 0.03f + i);
        star4(x, y, 1.2f + (i % 3), CA(255, 190, 80, 0x50));
    }
    for (k = 0; withBalls && k < NMB; k++) {                         /* bolas rolando no piso */
        int id = MB_ID[k];
        discN(b[id].x + 5, b[id].y + 7, MBR * 1.05f, GS_SETREG_RGBAQ(0, 0, 0, 0x28, 0x00), 14);
        drawBallAt(id, b[id].x, b[id].y, MBR);
    }
    for (k = 0; k < 5; k++) {                                        /* vinheta lateral e de baixo */
        int a = 0x26 - k * 6;
        float d = k * 12.0f;
        rect(0, 448 - d - 12, 640, 448 - d, CA(0, 0, 8, a));
        rect(d, 0, d + 12, 448, CA(0, 0, 8, a - 6));
        rect(640 - d - 12, 0, 640 - d, 448, CA(0, 0, 8, a - 6));
    }
    if (state != S_MENU) rect(0, 0, 640, 448, CA(0, 0, 20, withBalls ? 0x26 : 0x4a));   /* sub-telas e partida: cenario mais escuro */
}

static void drawBackdrop(void) { drawBackdropEx(1); }

/* ===== formas inclinadas (visual estilo jogo de luta) ===== */
static void slantSeg(float x1, float x2, float y, float h, float sk, float f0, float f1, u64 c)   /* trecho f0..f1 (0 a 1) de um paralelogramo: o topo fica sk pixels mais a direita */
{
    quad(x1 + sk * (1.0f - f0), y + h * f0, x2 + sk * (1.0f - f0), y + h * f0,
         x2 + sk * (1.0f - f1), y + h * f1, x1 + sk * (1.0f - f1), y + h * f1, c);
}
static void slant(float x1, float y1, float x2, float y2, float sk, u64 c) { slantSeg(x1, x2, y1, y2 - y1, sk, 0.0f, 1.0f, c); }
static void slantG(float x1, float y1, float x2, float y2, float sk, u64 ct, u64 cb)   /* paralelogramo com degrade vertical */
{
    int k;
    const int n = 6;
    for (k = 0; k < n; k++) slantSeg(x1, x2, y1, y2 - y1, sk, (float)k / n, (float)(k + 1) / n, fpLerpC(ct, cb, (k + 0.5f) / n));
}

static void panel(float x1, float y1, float x2, float y2)          /* painel de aco escuro com cantos cortados e filetes laranja/azul */
{
    const float c = 12.0f;
    u64 top = CA(40, 44, 78, 0x7a), bot = CA(10, 12, 28, 0x7a), og = COL(255, 150, 30), st = COL(70, 150, 235);
    quad(x1 + 3, y1 + 5, x2 + 5, y1 + 5, x2 + 5, y2 + 7, x1 + 3, y2 + 7, CA(0, 0, 0, 0x30));          /* sombra */
    quad(x1 + c, y1, x2, y1, x2, y1 + c, x1, y1 + c, top);                                           /* topo com o canto cortado */
    gradV(x1, y1 + c, x2, y2 - c, top, bot);
    quad(x1, y2 - c, x2, y2 - c, x2 - c, y2, x1, y2, bot);                                           /* base com o canto cortado */
    rect(x1 + c, y1 - 1.5f, x2, y1 + 1.5f, og);                                                     /* filete laranja em cima */
    beam(x1 + c, y1, x1, y1 + c, 3.0f, og);
    rect(x1 - 1.5f, y1 + c, x1 + 1.5f, y2 - c, st);
    rect(x1, y2 - 1.5f, x2 - c, y2 + 1.5f, st);
    beam(x2 - c, y2, x2, y2 - c, 3.0f, st);
    rect(x2 - 1.5f, y1 + 1.5f, x2 + 1.5f, y2 - c, CA(70, 150, 235, 0x60));
    rect(x2 - 22, y1 + 5, x2 - 6, y1 + 7, og); rect(x2 - 16, y1 + 9, x2 - 6, y1 + 11, CA(255, 150, 30, 0x80));   /* detalhe do canto */
    frameR(x1 + 5, y1 + 5, x2 - 5, y2 - 5, 1.0f, CA(255, 255, 255, 0x0e));
}


/* ===== visual dos menus: titulo, rodape com botoes, pilulas e barras ===== */
static void uiTitle(const char *t)                    /* faixa do topo: banner vermelho inclinado sobre fundo escuro com listras */
{
    float sc = 0.6f, w = tw(sc, t), x0 = 320.0f - w * 0.5f, sh = fmodf(menuT * 4.0f, 640.0f), off = fmodf(menuT * 0.3f, 52.0f);
    int k;
    gradV(0, 0, 640, 34, CA(8, 10, 24, 0x90), CA(26, 14, 44, 0x90));
    for (k = 1; k < 12; k++) slant(k * 52.0f - off, 0, k * 52.0f - off + 14.0f, 34, 12.0f, CA(255, 255, 255, 0x07));      /* listras correndo */
    slant(x0 - 38, 3, x0 + w + 38, 31, 14.0f, CA(255, 200, 60, 0x90));                                                      /* contorno dourado */
    slantG(x0 - 36, 4, x0 + w + 36, 30, 14.0f, COL(214, 44, 38), COL(120, 20, 34));                                         /* banner vermelho */
    slantSeg(x0 - 36, x0 + w + 36, 4, 26, 14.0f, 0.0f, 0.4f, CA(255, 255, 255, 0x1c));                                      /* brilho */
    text(x0 + 2, 10, sc, CA(0, 0, 0, 0x80), t);
    text(x0, 7, sc, COL(255, 248, 225), t);
    tri(x0 - 62, 11, x0 - 62, 25, x0 - 50, 18, COL(255, 190, 50)); tri(x0 - 76, 11, x0 - 76, 25, x0 - 64, 18, CA(255, 190, 50, 0x80));
    tri(x0 + w + 62, 11, x0 + w + 62, 25, x0 + w + 50, 18, COL(255, 190, 50)); tri(x0 + w + 76, 11, x0 + w + 76, 25, x0 + w + 64, 18, CA(255, 190, 50, 0x80));
    rect(0, 34, 640, 36, CA(255, 140, 30, 0x90));
    rect(sh, 34, sh + 70 > 640 ? 640.0f : sh + 70, 36, CA(255, 255, 220, 0x90));                                           /* brilho que corre */
}

/* botoes do controle: 0 X, 1 O, 2 TRIANGULO, 3 QUADRADO, 4 START, 5 SELECT, 6 CIMA/BAIXO, 7 ESQ/DIR, 8 L1/R1
   Todos desenhados com formas (sem letras nos botoes de acao), no estilo do controle do PS2 */
static const float UIKW[9] = { 20, 20, 20, 20, 52, 52, 24, 24, 40 };

static void uiPill(float x, float y, float w, float h)             /* pilula cinza com borda clara e brilho no topo */
{
    cham(x - 1.0f, y - 1.0f, x + w + 1.0f, y + h + 1.0f, 5.0f, COL(150,158,176));
    cham(x, y, x + w, y + h, 4.0f, COL(54,60,78));
    rect(x + 4.0f, y + 1.0f, x + w - 4.0f, y + 3.0f, CA(255, 255, 255, 0x28));
}

static void uiKey(float x, float y, int k)
{
    float cx = x + 10.0f, cy = y + 9.0f;
    u64 wh = COL(255,255,255), dim = COL(100,108,128);
    switch (k) {
    case 0: case 1: case 2: case 3: {                                /* botoes de acao: disco colorido + simbolo branco */
        u64 body = k == 0 ? COL(70,120,235) : k == 1 ? COL(220,64,64) : k == 2 ? COL(40,170,110) : COL(200,90,170);
        discN(cx, cy, 10.0f, COL(18,20,32), 14);                   /* contorno escuro */
        discN(cx, cy, 9.0f, body, 14);
        discN(cx - 2.5f, cy - 3.5f, 3.0f, CA(255, 255, 255, 0x28), 8);   /* brilho */
        if (k == 0) {                                              /* X: dois tracos cruzados */
            beam(cx - 3.8f, cy - 3.8f, cx + 3.8f, cy + 3.8f, 2.4f, wh);
            beam(cx + 3.8f, cy - 3.8f, cx - 3.8f, cy + 3.8f, 2.4f, wh);
        } else if (k == 1) {                                       /* O: anel */
            ringN(cx, cy, 4.4f, 2.0f, 14, wh);
        } else if (k == 2) {                                       /* triangulo vazado */
            tri(cx, cy - 5.5f, cx - 5.8f, cy + 4.2f, cx + 5.8f, cy + 4.2f, wh);
            tri(cx, cy - 2.2f, cx - 2.7f, cy + 2.2f, cx + 2.7f, cy + 2.2f, body);
        } else {                                                   /* quadrado vazado */
            rect(cx - 4.6f, cy - 4.6f, cx + 4.6f, cy + 4.6f, wh);
            rect(cx - 2.6f, cy - 2.6f, cx + 2.6f, cy + 2.6f, body);
        }
        break; }
    case 4:                                                          /* START: pilula com o simbolo de "play" */
        uiPill(x, y + 1.0f, 52.0f, 16.0f);
        tri(x + 8.0f, y + 5.0f, x + 8.0f, y + 13.0f, x + 15.0f, y + 9.0f, wh);
        text(x + 19.0f, y + 5.0f, 0.22f, wh, "START");
        break;
    case 5:                                                          /* SELECT: pilula com dois tracinhos */
        uiPill(x, y + 1.0f, 52.0f, 16.0f);
        rect(x + 6.0f, y + 6.0f, x + 12.0f, y + 8.0f, wh);
        rect(x + 6.0f, y + 10.0f, x + 12.0f, y + 12.0f, wh);
        text(x + 16.0f, y + 5.0f, 0.2f, wh, "SELECT");
        break;
    case 6: case 7: {                                                /* direcional (cruz): destaca cima/baixo ou esquerda/direita */
        u64 av = k == 6 ? wh : dim, ah = k == 7 ? wh : dim;
        rect(x + 7.5f, y - 1.0f, x + 16.5f, y + 19.0f, COL(150,158,176));       /* borda */
        rect(x + 1.5f, y + 3.5f, x + 22.5f, y + 14.5f, COL(150,158,176));
        rect(x + 8.5f, y, x + 15.5f, y + 18.0f, COL(54,60,78));                 /* corpo */
        rect(x + 2.5f, y + 4.5f, x + 21.5f, y + 13.5f, COL(54,60,78));
        tri(x + 12.0f, y + 1.5f, x + 9.0f, y + 6.0f, x + 15.0f, y + 6.0f, av);   /* cima */
        tri(x + 12.0f, y + 16.5f, x + 9.0f, y + 12.0f, x + 15.0f, y + 12.0f, av); /* baixo */
        tri(x + 3.5f, y + 9.0f, x + 8.0f, y + 6.0f, x + 8.0f, y + 12.0f, ah);     /* esquerda */
        tri(x + 20.5f, y + 9.0f, x + 16.0f, y + 6.0f, x + 16.0f, y + 12.0f, ah); /* direita */
        break; }
    default:                                                         /* L1 / R1: dois "gatilhos" lado a lado */
        uiPill(x, y + 2.0f, 18.0f, 14.0f);
        uiPill(x + 22.0f, y + 2.0f, 18.0f, 14.0f);
        text(x + 9.0f - tw(0.2f, "L1") * 0.5f, y + 5.0f, 0.2f, wh, "L1");
        text(x + 31.0f - tw(0.2f, "R1") * 0.5f, y + 5.0f, 0.2f, wh, "R1");
        break;
    }
}

static void uiFoot(int n, const int *ks, const char *const *ls)     /* rodape: botao + o que ele faz */
{
    float tot = 0.0f, x;
    int i;
    for (i = 0; i < n; i++) tot += UIKW[ks[i]] + 6.0f + tw(0.3f, ls[i]) + (i + 1 < n ? 18.0f : 0.0f);
    x = 320.0f - tot * 0.5f;
    gradV(0, 424, 640, 448, CA(8, 10, 24, 0x90), CA(0, 0, 8, 0x90));
    rect(0, 424, 640, 426, CA(255, 140, 30, 0x70));
    slant(0, 426, 90, 448, 10.0f, CA(214, 44, 38, 0x50)); slant(550, 426, 640, 448, 10.0f, CA(70, 150, 235, 0x40));   /* faixas nas pontas */
    for (i = 0; i < n; i++) {
        uiKey(x, 427, ks[i]);
        x += UIKW[ks[i]] + 6.0f;
        text(x, 430, 0.3f, COL(205,212,226), ls[i]);
        x += tw(0.3f, ls[i]) + 18.0f;
    }
}

static void uiToggle(float xr, float y, int on, const char *lOn, const char *lOff)   /* chave ligado/desligado */
{
    float x = xr - 90.0f;
    cham(x - 1, y - 1, xr + 1, y + 21, 6.0f, on ? COL(70,210,110) : COL(150,76,84));
    cham(x, y, xr, y + 20, 5.0f, on ? COL(24,110,58) : COL(66,30,40));
    rect(x + 5, y + 1, xr - 5, y + 8, CA(255, 255, 255, 0x14));
    if (on) { discN(xr - 11, y + 10, 8.0f, COL(235,255,240), 12); discN(xr - 11, y + 10, 5.5f, COL(110,235,150), 10); text(x + 8, y + 5, 0.26f, COL(200,255,220), lOn); }
    else    { discN(x + 11, y + 10, 8.0f, COL(235,215,218), 12); discN(x + 11, y + 10, 5.5f, COL(170,120,126), 10); text(x + 25, y + 5, 0.26f, COL(235,170,176), lOff); }
}

static void uiChoice(float xr, float y, const char *t)   /* pilula com o valor escolhido (varias opcoes) */
{
    float x = xr - 90.0f;
    cham(x - 1, y - 1, xr + 1, y + 21, 6.0f, COL(110,170,230));
    cham(x, y, xr, y + 20, 5.0f, COL(28,62,110));
    rect(x + 5, y + 1, xr - 5, y + 8, CA(255, 255, 255, 0x14));
    text((x + xr) * 0.5f - tw(0.26f, t) * 0.5f, y + 5, 0.26f, COL(210,235,255), t);
}

static void uiSection(float x1, float x2, float y, u64 c, const char *t)       /* titulo de grupo de opcoes */
{
    slant(x1 - 12, y + 1, x1 - 7, y + 11, 4.0f, c);
    text(x1, y, 0.28f, c, t);
    rect(x1 + tw(0.28f, t) + 8, y + 6, x2, y + 7, CA(120, 140, 160, 0x50));
}

/* amostra de cor: kind 0 = bola branca, 1 = linha guia */
static void drawSwatch(int kind, int idx, float x, float y)
{
    if (kind == 0) {
        const u8 *c = WB_COL[idx];
        discN(x, y, 7.6f, shade(c, 0.55f, 0), 12);
        discN(x, y, 6.8f, shade(c, 1.0f, 0), 12);
        discN(x - 2.2f, y - 2.4f, 1.8f, COL(255,255,255), 6);
    } else {
        int r, gg, bb;
        if (idx == NGD - 1) hue3(menuT * 0.01f, &r, &gg, &bb);
        else { r = GD_COL[idx][0]; gg = GD_COL[idx][1]; bb = GD_COL[idx][2]; }
        rect(x - 10, y - 2.0f, x + 10, y + 2.0f, CA(r, gg, bb, 0x30));
        rect(x - 10, y - 0.7f, x + 10, y + 0.7f, COL(r, gg, bb));
    }
}

/* ---------- tela de fim de jogo: animacao de vitoria e de derrota ---------- */
static void drawTrophy(float cx, float cy, float s, int t)
{
    u64 gd = COL(255, 208, 52), dk = COL(206, 142, 22), lt = COL(255, 240, 160);
    int k;
    rect(cx - 24 * s, cy + 46 * s, cx + 24 * s, cy + 55 * s, dk);
    rect(cx - 18 * s, cy + 40 * s, cx + 18 * s, cy + 46 * s, gd);
    rect(cx - 5 * s, cy + 22 * s, cx + 5 * s, cy + 40 * s, gd);
    for (k = -1; k <= 1; k += 2) ringN(cx + k * 30 * s, cy - 14 * s, 11 * s, 3.4f * s, 16, gd);
    rect(cx - 26 * s, cy - 34 * s, cx + 26 * s, cy + 2 * s, gd);
    slice(cx, cy + 2 * s, 26 * s, 22 * s, 0.0f, CPI, gd);
    rect(cx - 29 * s, cy - 38 * s, cx + 29 * s, cy - 32 * s, lt);
    rect(cx - 20 * s, cy - 28 * s, cx - 14 * s, cy + 4 * s, lt);
    star4(cx, cy - 12 * s, 11 * s, lt);
    {   /* brilho que passa */
        float sh = fmodf(t * 0.04f, 2.0f);
        if (sh < 1.0f) beam(cx - 28 * s + sh * 56 * s, cy - 34 * s, cx - 38 * s + sh * 56 * s, cy + 4 * s, 4 * s, CA(255, 255, 255, 0x50));
    }
}


/* icones do menu principal: 0 treino, 1 jogar, 2 torneio, 3 musica, 4 opcoes */
static void menuIcon(int k, float cx, float cy, float s, int hot)
{
    u64 gd = hot ? COL(255,215,70) : COL(160,168,182);
    int q;
    switch (k) {
    case 7: {                                            /* SINUCA RUN: leque de 3 cartas com uma moeda */
        static const float AN[3] = { -0.30f, 0.30f, 0.0f };
        int qi;
        for (qi = 0; qi < 3; qi++) {
            float a = AN[qi], ca = cosf(a), sa = sinf(a), hw = 10.5f * s, hh = 15.0f * s;
            float px = cx + (qi == 0 ? -7.0f : (qi == 1 ? 7.0f : 0.0f)) * s, py = cy + (qi == 2 ? 0.0f : 2.0f * s);
            u64 cc = qi == 2 ? (hot ? COL(250,245,255) : COL(170,176,190)) : (qi == 0 ? (hot ? COL(120,70,200) : COL(80,84,110)) : (hot ? COL(60,170,190) : COL(80,100,110)));
            quad(px - hw * ca + hh * sa, py - hw * sa - hh * ca, px + hw * ca + hh * sa, py + hw * sa - hh * ca,
                 px + hw * ca - hh * sa, py + hw * sa + hh * ca, px - hw * ca - hh * sa, py - hw * sa + hh * ca, cc);
        }
        discN(cx, cy, 5.5f*s, hot ? COL(255,190,40) : COL(120,126,140), 14);
        discN(cx, cy, 2.5f*s, hot ? COL(255,235,150) : COL(150,156,170), 10);
        break; }
    case 8: {                                            /* LIGA: tabela com zonas de cor */
        static const unsigned char RC3[5][3] = { {80, 220, 120}, {80, 220, 120}, {245, 245, 250}, {245, 245, 250}, {255, 90, 90} };
        int qi;
        for (qi = 0; qi < 5; qi++) {
            float yy = cy - 17.0f * s + qi * 7.6f * s;
            rect(cx - 17.0f * s, yy, cx - 14.0f * s, yy + 5.6f * s, hot ? COL(RC3[qi][0], RC3[qi][1], RC3[qi][2]) : COL(110, 118, 130));
            rect(cx - 11.0f * s, yy, cx + 17.0f * s, yy + 5.6f * s, hot ? COL(250, 232, 140) : COL(150, 156, 170));
        }
        break; }
    case 0:                                              /* treino: alvo */
        discN(cx, cy, 14*s, hot ? COL(240,240,245) : COL(150,152,160), 22);
        discN(cx, cy, 10.5f*s, hot ? COL(225,50,50) : COL(110,112,120), 20);
        discN(cx, cy, 7*s, hot ? COL(240,240,245) : COL(150,152,160), 18);
        discN(cx, cy, 3.5f*s, hot ? COL(225,50,50) : COL(110,112,120), 14);
        break;
    case 1: {
        float sc = 0.36f * s;
        discN(cx + 1.5f*s, cy + 2*s, 13*s, CA(0, 0, 0, 0x40), 16);
        discN(cx, cy, 13*s, hot ? COL(30,90,220) : COL(70,84,120), 18);
        discN(cx, cy, 6.5f*s, COL(245,245,245), 14);
        text(cx - tw(sc, "8") * 0.5f + 1.0f, cy - 16*sc, sc, COL(10,10,14), "8");
        discN(cx - 5*s, cy - 6*s, 2.4f*s, CA(255, 255, 255, 0x70), 8);
        break; }
    case 2:
        drawTrophy(cx, cy - 2.5f*s, 0.3f*s, hot ? menuT : 0);
        break;
    case 3:
        rect(cx + 4*s, cy - 12*s, cx + 7*s, cy + 8*s, gd);
        discN(cx, cy + 9*s, 5.5f*s, gd, 12);
        tri(cx + 7*s, cy - 12*s, cx + 16*s, cy - 6*s, cx + 7*s, cy - 3*s, gd);
        break;
    case 4: {                                            /* loja: moeda */
        float sc = 0.5f * s;
        discN(cx + 1.5f*s, cy + 2*s, 13*s, CA(0, 0, 0, 0x40), 16);
        discN(cx, cy, 13*s, hot ? COL(255,205,60) : COL(120,126,140), 18);
        discN(cx, cy, 9.5f*s, hot ? COL(215,150,20) : COL(90,96,110), 16);
        text(cx - tw(sc, "$") * 0.5f, cy - 10*sc, sc, hot ? COL(255,240,150) : COL(170,176,190), "$");
        break; }
    default: {
        float rot = hot ? menuT * 0.02f : 0.0f;
        ringN(cx, cy, 8*s, 4*s, 16, gd);
        for (q = 0; q < 8; q++) {
            float a = rot + q * 0.7854f;
            discN(cx + cosf(a) * 12*s, cy + sinf(a) * 12*s, 3.2f*s, gd, 8);
        }
        break; }
    }
}

static void vsCoin(float cx, float cy, float r)
{
    discN(cx, cy + 1.5f, r, COL(116, 74, 8), 14);
    discN(cx, cy, r, COL(236, 184, 48), 14);
    discN(cx, cy, r * 0.72f, COL(255, 214, 90), 12);
    rect(cx - r * 0.12f, cy - r * 0.45f, cx + r * 0.12f, cy + r * 0.45f, COL(236, 184, 48));
    discN(cx - r * 0.38f, cy - r * 0.38f, r * 0.17f, CA(255, 255, 255, 0x70), 6);
}

static void vsStrip(float cx, float y1, float y2, float w)   /* faixa escura que some nas pontas (atras do nome e do premio) */
{
    int k;
    for (k = 0; k < 4; k++) {
        float in = k * w * 0.06f;
        rect(cx - w * 0.5f + in, y1, cx + w * 0.5f - in, y2, CA(8, 10, 24, 0x1c));
    }
}

static void vsPortrait(int pl, float cx, float ty, float S, int mood, int t, int dim, float bob)   /* retrato quadrado com moldura escura */
{
    float x1 = cx - S * 0.5f, x2 = cx + S * 0.5f, y1 = ty, y2 = ty + S;
    int k, id = ((charSel[pl] % NCHARS) + NCHARS) % NCHARS;
    cham(x1 - 7, y1 - 7, x2 + 8, y2 + 9, 8.0f, CA(0, 0, 0, 0x40));
    cham(x1 - 6, y1 - 6, x2 + 6, y2 + 6, 8.0f, COL(86, 90, 112));
    cham(x1 - 4, y1 - 4, x2 + 4, y2 + 4, 7.0f, COL(34, 36, 52));
    rect(x1 - 4, y1 - 6, x2 + 4, y1 - 5, CA(255, 255, 255, 0x40));
    for (k = 0; k < 8; k++) {                                            /* fundo em degrade: azul (jogador 1) / vermelho (jogador 2) */
        float ya = y1 + S * k / 8.0f, yb = y1 + S * (k + 1) / 8.0f;
        rect(x1, ya, x2, yb, pl ? COL(150 - k * 9, 56 - k * 3, 62 - k * 3) : COL(46 - k * 3, 96 - k * 5, 170 - k * 9));
    }
    discN(cx, y1 + 56.0f, 52.0f, CA(255, 255, 255, 0x12), 20);
    charOln = 1; drawChar(id, cx, y1 + S * 0.46f + bob, S / 96.0f, mood, t, 0); charOln = 0;   /* busto: cabeca e ombros dentro do quadro (com contorno) */
    if (dim) rect(x1, y1, x2, y2, CA(0, 0, 24, 0x58));                   /* quem perdeu fica mais escuro */
    frameR(x1, y1, x2, y2, 1.0f, CA(0, 0, 0, 0x60));
}

static void drawOverScreen(void)
{
    int w = winner, l = 1 - winner, k, pl;
    int youLost = (mode == 0 && w == 1);                 /* contra o rival e o rival venceu */
    float tt = (float)overT, ent = tt < 30.0f ? tt / 30.0f : 1.0f, ty = 84.0f, S = 122.0f;
    float cxs[2] = { 158.0f, 482.0f }, wx = cxs[w], jump = (0.5f + 0.5f * sinf(tt * 0.05f)) * 2.0f * ent;
    int *ws = mode == 0 ? winsBot : winsVs;
    int camp = (tourney && tRound == tRounds - 1 && (w == 0 || mode == 1));
    const char *tit = (mode == 0 && !tourney) ? (youLost ? "DERROTA" : "VITORIA") : (camp ? "CAMPEAO" : "VENCEDOR");
    int gv = (charSel[w] == 16);                         /* coveiro venceu */
    char buf[64];
    int pulse = (int)(0x18 * sinf(tt * 0.12f));
    u64 gold = youLost ? COL(235, 110, 104) : COL(226, 172, 44);                         /* cor da moldura: dourada (vitoria) ou vermelha (derrota) */
    u64 goldA = youLost ? CA(235, 110, 104, 0xb0) : CA(226, 172, 44, 0xb0);
    u64 tcol = youLost ? COL(255, 150, 140) : COL(255, 215, 50);

    drawBackdropEx(0);                                   /* mesmo cenario do VS e dos menus */
    rect(0, 0, 640, 448, CA(0, 0, 10, 0x30));            /* escurece o fundo para destacar o painel */
    for (k = 0; k < 12; k += 2) {                        /* raios girando atras de quem venceu */
        float a0 = tt * 0.012f + k * CPI / 6.0f, a1 = a0 + CPI / 6.0f, cyr = ty + 60.0f;
        tri(wx, cyr, wx + cosf(a0) * 330.0f, cyr + sinf(a0) * 330.0f, wx + cosf(a1) * 330.0f, cyr + sinf(a1) * 330.0f,
            youLost ? CA(255, 120, 100, 0x12) : CA(255, 225, 100, 0x1a));
    }
    if (!youLost) {                                      /* fogos de artificio e confete */
        for (k = 0; k < 3; k++) {
            float cyc = fmodf(tt + k * 37.0f, 110.0f);
            int bi = (int)((tt + k * 37.0f) / 110.0f), q;
            float fx = 80.0f + fmodf(bi * 173.0f + k * 211.0f, 480.0f), fy = 60.0f + fmodf(bi * 89.0f + k * 53.0f, 110.0f);
            int al = 0x70 - (int)(cyc * 0.62f);
            for (q = 0; q < 14; q++) {
                float a = q * 6.2831853f / 14.0f, r = cyc * 1.7f, g2 = cyc * cyc * 0.004f;
                float px = fx + cosf(a) * r, py = fy + sinf(a) * r + g2;
                int r8, g8, b8;
                hue3(k * 0.3f + bi * 0.17f, &r8, &g8, &b8);
                beam(fx + cosf(a) * (r - 9.0f), fy + sinf(a) * (r - 9.0f) + g2 * 0.8f, px, py, 1.6f, CA(r8, g8, b8, al));
                discN(px, py, 2.2f, CA(255, 255, 255, al), 6);
            }
        }
        for (k = 0; k < 48; k++) {
            float px = fmodf(k * 61.0f + 14.0f * sinf(tt * 0.04f + k), 660.0f) - 10.0f;
            float py = fmodf(tt * (1.3f + (k % 5) * 0.45f) + k * 47.0f, 470.0f) - 14.0f;
            float a = tt * 0.15f + k, ux = cosf(a) * 4.0f, uy = sinf(a) * 4.0f, vx = -sinf(a) * 2.0f, vy = cosf(a) * 2.0f;
            quad(px - ux - vx, py - uy - vy, px + ux - vx, py + uy - vy, px + ux + vx, py + uy + vy, px - ux + vx, py - uy + vy, hueCol(k * 0.071f, 0x78));
        }
    }

    /* linha do modo (capsula pequena) */
    if (tourney) sprintf(buf, "TORNEIO - %s", tRoundName(tRound));
    else sprintf(buf, "%s - %s", mode == 0 ? "CONTRA O RIVAL" : "2 JOGADORES", GMN[gmode]);
    {
        float mw = tw(0.28f, buf) + 24.0f;
        hbox(320.0f - mw * 0.5f, 6, 320.0f + mw * 0.5f, 21, CA(110, 120, 145, 0x90), CA(6, 9, 18, 0x90));
        textC(10.0f, 0.28f, COL(200, 210, 232), buf);
    }

    /* faixa do titulo: VITORIA / DERROTA / VENCEDOR / CAMPEAO, centralizada, com moldura e brilho */
    {
        float ts = 0.86f + 0.025f * sinf(tt * 0.15f), bw = tw(ts, tit) * 0.5f + 46.0f, tyy = 33.0f - (1.0f - ent) * 40.0f;
        float bx1 = 320.0f - bw, bx2 = 320.0f + bw, by1 = tyy - 6.0f, by2 = tyy + 28.0f;
        hbox(bx1 - 2, by1 - 2, bx2 + 2, by2 + 2, gold, CA(0, 0, 0, 0x20));
        gradV(bx1, by1, bx2, by2, youLost ? COL(70, 22, 26) : COL(66, 46, 8), youLost ? COL(26, 8, 12) : COL(24, 16, 4));
        rect(bx1 + 2, by1 + 1, bx2 - 2, by1 + 3, CA(255, 240, 170, 0x30));
        tri(bx1 - 2, by1 - 2, bx1 + 12, by1 - 2, bx1 - 2, by1 + 12, gold);             /* cantoneiras */
        tri(bx2 + 2, by1 - 2, bx2 - 12, by1 - 2, bx2 + 2, by1 + 12, gold);
        tri(bx1 - 2, by2 + 2, bx1 + 12, by2 + 2, bx1 - 2, by2 - 12, gold);
        tri(bx2 + 2, by2 + 2, bx2 - 12, by2 + 2, bx2 + 2, by2 - 12, gold);
        text(320.0f - tw(ts, tit) * 0.5f + 1.5f, tyy + 2.5f, ts, CA(0, 0, 0, 0x70), tit);
        text(320.0f - tw(ts, tit) * 0.5f, tyy, ts, tcol, tit);
    }

    for (pl = 0; pl < 2; pl++) {
        float cx = cxs[pl], y2 = ty + S, ww;
        int win = (pl == w);
        const char *nm = pname(pl);
        u64 fr = win ? goldA : CA(120, 128, 150, 0x90);
        if (win) cham(cx - S * 0.5f - 10, ty - 10, cx + S * 0.5f + 10, y2 + 10, 9.0f, CA(255, 215, 60, 0x28 + pulse));   /* brilho */
        vsPortrait(pl, cx, ty - (win ? jump : 0.0f), S, win ? 1 : 2, overT, !win, 0.0f);
        outlineRect(cx - S * 0.5f - 3.0f, ty - 3.0f - (win ? jump : 0.0f), cx + S * 0.5f + 3.0f, y2 + 3.0f - (win ? jump : 0.0f), fr);
        ww = 168.0f;                                                                  /* placa do nome: vidro escuro com moldura */
        hbox(cx - ww * 0.5f, y2 + 12.0f, cx + ww * 0.5f, y2 + 34.0f, fr, CA(6, 9, 18, 0xa0));
        rect(cx - ww * 0.5f + 2, y2 + 13.0f, cx + ww * 0.5f - 2, y2 + 15.0f, CA(255, 255, 255, 0x14));
        {
            float nw = tw(0.5f, nm); if (nw > 150.0f) nw = 150.0f;
            textFit(cx - nw * 0.5f, y2 + 16.0f, 0.5f, win ? COL(255, 235, 110) : COL(170, 178, 194), nm, 150.0f);
        }
        if ((mode == 1 || pl == 0) && shLastEarn > 0) {  /* moedas ganhas (na LOJA): capsula dourada */
            float cw;
            sprintf(buf, "+%d", shLastEarn);
            cw = tw(0.5f, buf) + 38.0f;
            hbox(cx - cw * 0.5f, y2 + 38.0f, cx + cw * 0.5f, y2 + 56.0f, CA(226, 172, 44, 0xa0), CA(34, 22, 4, 0x90));
            text(cx - cw * 0.5f + 8.0f, y2 + 41.0f, 0.5f, COL(255, 215, 70), buf);
            vsCoin(cx + cw * 0.5f - 12.0f, y2 + 47.0f, 7.0f);
        }
    }
    if (gv) { float lx = cxs[l]; text(lx - tw(0.3f, "DESCANSE EM PAZ") * 0.5f, ty + S + 60.0f, 0.3f, COL(190, 255, 190), "DESCANSE EM PAZ"); }

    /* centro: emblema VS (medalha) e o trofeu em caixa de vidro (apagado na derrota) */
    {
        float vcx = 320.0f, vcy = ty + 34.0f;
        discN(vcx, vcy, 24.0f, CA(0, 0, 0, 0x50), 24);
        discN(vcx, vcy, 22.0f, gold, 24);
        discN(vcx, vcy, 19.5f, COL(14, 16, 26), 24);
        discN(vcx, vcy, 17.0f, youLost ? COL(60, 24, 28) : COL(52, 38, 8), 24);
        text(vcx - tw(0.8f, "VS") * 0.5f, vcy - 10.0f, 0.8f, tcol, "VS");
    }
    hbox(286, ty + S * 0.5f + 8, 354, ty + S * 0.5f + 80, goldA, CA(6, 9, 18, 0xa0));
    drawTrophy(320.0f, ty + S * 0.5f + 44.0f + 2.0f * sinf(tt * 0.08f), 0.62f, overT);
    if (youLost) rect(288, ty + S * 0.5f + 10, 352, ty + S * 0.5f + 78, CA(0, 0, 0, 0x78));

    /* painel de resultado: mensagem, placar grande e nota */
    hbox(110, 268, 530, 352, goldA, CA(6, 9, 18, 0xa4));
    rect(112, 270, 528, 272, CA(255, 240, 170, 0x20));
    if (tourney) sprintf(buf, "%s VENCEU %s!", pname(w), pname(1 - w));
    else if (mode == 0) strcpy(buf, youLost ? "O RIVAL VENCEU... TENTE DE NOVO!" : "VOCE VENCEU O RIVAL!");
    else sprintf(buf, "PARABENS, %s!", pname(w));
    textC(278.0f, 0.4f, youLost ? COL(255,190,180) : COL(255,245,190), buf);
    if (!tourney) {
        float sc = 0.9f, sw;
        sprintf(buf, "%d X %d", ws[0], ws[1]);
        sw = tw(sc, buf);
        text(320.0f - sw * 0.5f, 298.0f, sc, COL(255, 255, 255), buf);
        textFit(120.0f, 306.0f, 0.34f, COL(120, 170, 255), pname(0), 320.0f - sw * 0.5f - 130.0f);        /* nomes dos dois lados do placar */
        { float rw = tw(0.34f, pname(1)); if (rw > 320.0f - sw * 0.5f - 130.0f) rw = 320.0f - sw * 0.5f - 130.0f;
          textFit(520.0f - rw, 306.0f, 0.34f, COL(255, 120, 120), pname(1), 320.0f - sw * 0.5f - 130.0f); }
    }
    if (overNote[0]) textC(334.0f, 0.3f, COL(255,150,130), overNote);

    /* botoes (pilulas): X confirma, START volta ao menu */
    {
        int pr = (overT / 25) & 1;
        float by = 370.0f;
        if (tourney) {
            hbox(250, by, 390, by + 22, pr ? COL(255,230,100) : goldA, CA(40, 30, 6, 0xa0));
            discN(266, by + 11, 6.5f, COL(80,140,225), 12); text(263.0f, by + 7.0f, 0.3f, COL(255,255,255), "X");
            text(278.0f, by + 7.0f, 0.34f, COL(255,255,255), "CONTINUAR");
        } else {
            hbox(166, by, 316, by + 22, pr ? COL(255,230,100) : goldA, CA(40, 30, 6, 0xa0));
            discN(182, by + 11, 6.5f, COL(80,140,225), 12); text(179.0f, by + 7.0f, 0.3f, COL(255,255,255), "X");
            text(194.0f, by + 7.0f, 0.34f, COL(255,255,255), "REVANCHE");
            hbox(330, by, 480, by + 22, CA(120, 130, 150, 0xa0), CA(10, 14, 26, 0xa0));
            text(342.0f, by + 7.0f, 0.3f, COL(230,235,245), "START");
            text(382.0f, by + 7.0f, 0.34f, COL(255,255,255), "MENU");
        }
    }
    if (tt < 30.0f) rect(0, 0, 640, 448, CA(255, 255, 255, (int)(0x50 * (1.0f - ent))));   /* flash de entrada */
}

/* SINUCA RUN: telas da corrida (mapa, cartas, loja, descanso, evento, fim) */
static int runReach(int c);
static int runPrice(int k);
static int runRemList(int *ids);
static void runCenter(float y, float sc, u64 c, const char *t) { text(320.0f - tw(sc, t) * 0.5f, y, sc, c, t); }
static void runBoxDraw(float x1, float y1, float x2, float y2, int sel)
{
    panel(x1, sel ? y1 - 4.0f : y1, x2, sel ? y2 + 4.0f : y2);
    if (sel) cham(x1 - 3.0f, y1 - 7.0f, x2 + 3.0f, y2 + 7.0f, 6.0f, CA(255, 225, 90, 0x30 + (int)(0x20 * sinf(overT * 0.15f))));
}
static void runCardBox(float x1, float y1, float x2, float y2, int k, int sel, int price, int sold)
{
    float cx = (x1 + x2) * 0.5f;
    char pb[24];
    runBoxDraw(x1, y1, x2, y2, sel);
    text(cx - tw(0.32f, RC_NAME[k]) * 0.5f, y1 + 14.0f, 0.32f, sel ? COL(255, 235, 110) : COL(220, 225, 240), RC_NAME[k]);
    text(cx - tw(0.26f, RC_D1[k]) * 0.5f, y1 + 42.0f, 0.26f, COL(190, 205, 225), RC_D1[k]);
    text(cx - tw(0.26f, RC_D2[k]) * 0.5f, y1 + 58.0f, 0.26f, COL(190, 205, 225), RC_D2[k]);
    if (price > 0) { sprintf(pb, "%d MOEDAS", price); text(cx - tw(0.3f, pb) * 0.5f, y2 - 20.0f, 0.3f, runGold >= price ? COL(255, 215, 70) : COL(200, 110, 100), pb); }
    if (sold) { rect(x1 + 2, y1 + 2, x2 - 2, y2 - 2, CA(0, 0, 10, 0xb0)); text(cx - tw(0.4f, "VENDIDO") * 0.5f, (y1 + y2) * 0.5f - 6.0f, 0.4f, COL(255, 150, 130), "VENDIDO"); }
}
static void runDrawMap(void)
{
    static const unsigned char NC[6][3] = { {110, 170, 255}, {255, 150, 50}, {255, 70, 70}, {255, 210, 60}, {110, 220, 130}, {190, 120, 255} };
    static const char *NCH[6] = { "P", "E", "C", "$", "+", "?" };
    int f, c, c2;
    char buf[96];
    for (f = 0; f < MAP_F - 1; f++)
        for (c = 0; c < MAP_C; c++)
            for (c2 = c - 1; c2 <= c + 1; c2++) {
                float x1 = 190.0f + c * 130.0f, y1 = 366.0f - f * 31.0f, x2 = 190.0f + c2 * 130.0f, y2 = 366.0f - (f + 1) * 31.0f;
                u64 col;
                if (c2 < 0 || c2 >= MAP_C) continue;
                if (runMapT[f][c] == NT_BOSS && c != 1) continue;
                if (runMapT[f + 1][c2] == NT_BOSS && c2 != 1) continue;
                if (f == runFloor && c == runCol && runReach(c2)) col = CA(255, 225, 90, 0xb0);
                else if (f < runFloor && runPath[f] == c && runPath[f + 1] == c2) col = CA(120, 230, 150, 0x90);
                else col = CA(120, 130, 170, 0x3c);
                line(x1, y1, x2, y2, col);
            }
    for (f = 0; f < MAP_F; f++)
        for (c = 0; c < MAP_C; c++) {
            float x = 190.0f + c * 130.0f, y = 366.0f - f * 31.0f, r;
            int t = runMapT[f][c], vis = (f <= runFloor && runPath[f] == c), passed = (f <= runFloor), reach = (f == runFloor + 1 && runReach(c)), sel = reach && runMapSel == c;
            int al = passed && !vis ? 0x40 : 0xff;
            if (t == NT_BOSS && c != 1) continue;
            r = (t == NT_BOSS) ? 14.0f : 11.0f;
            discN(x, y, r + 2.0f, CA(10, 8, 24, al), 18);
            discN(x, y, r, CA(NC[t][0], NC[t][1], NC[t][2], al), 18);
            text(x - tw(0.36f, NCH[t]) * 0.5f, y - 5.0f, 0.36f, passed && !vis ? CA(255, 255, 255, 0x50) : COL(20, 14, 34), NCH[t]);
            if (vis) ringN(x, y, r + 3.0f, 2.0f, 20, CA(120, 255, 160, 0xc0));
            if (reach) ringN(x, y, r + 4.0f, 2.0f, 20, CA(255, 225, 90, 0xb0));
            if (sel) {
                float bob = 2.0f * sinf(overT * 0.2f);
                ringN(x, y, r + 8.0f + bob, 1.6f, 22, CA(255, 240, 150, 0x90));
                tri(x - 6.0f, y - r - 16.0f - bob, x + 6.0f, y - r - 16.0f - bob, x, y - r - 8.0f - bob, COL(255, 225, 90));
            }
        }
    runCenter(390.0f, 0.24f, COL(150, 160, 190), "P PARTIDA   E ELITE   C CHEFE   $ LOJA   + DESCANSO   ? EVENTO");
    if (runFloor + 1 < MAP_F) {
        int t = runMapT[runFloor + 1][runMapSel];
        const char *d = "";
        if (t == NT_MATCH) d = "PARTIDA: GANHE MOEDAS E 1 CARTA";
        else if (t == NT_ELITE) d = "ELITE: RIVAL MAIS FORTE, MAIS MOEDAS E 2 CARTAS";
        else if (t == NT_SHOP) d = "LOJA: COMPRE CARTAS, CURE VIDA OU REMOVA CARTAS";
        else if (t == NT_REST) d = "DESCANSO: +1 VIDA OU ESCOLHA 1 CARTA";
        else if (t == NT_EVT) d = "EVENTO: UMA ESCOLHA COM RISCO";
        if (t == NT_BOSS) {
            int nb = (runBossBase + (runFloor + 1) / 3) % NBOSS;
            sprintf(buf, "CHEFE %s: %s", BOSS_NAME[nb], BOSS_RULE[nb]);
            runCenter(406.0f, 0.26f, COL(255, 150, 140), buf);
        } else runCenter(406.0f, 0.28f, COL(255, 235, 170), d);
    }
    runCenter(426.0f, 0.3f, ((overT / 25) & 1) ? COL(255, 255, 255) : COL(200, 205, 215), "ESQUERDA/DIREITA ESCOLHE   X ENTRA   START DESISTE");
}
static void drawRunOverlay(void)
{
    char buf[128];
    int i;
    if (overT <= 75) return;
    rect(0, 0, 640, 448, COL(14, 10, 34));
    runCenter(12.0f, 0.7f, COL(255, 215, 60), "SINUCA RUN");
    sprintf(buf, "ANDAR %d/%d    VIDAS: %d    MOEDAS: %d", runFloor < 0 ? 0 : runFloor + 1, MAP_F, runLives > 0 ? runLives : 0, runGold);
    runCenter(44.0f, 0.34f, COL(210, 220, 240), buf);
    if (runPick) {
        runCenter(72.0f, 0.46f, COL(255, 245, 190), runPicksLeft > 1 ? "ESCOLHA UMA CARTA (1 DE 2)" : "ESCOLHA UMA CARTA");
        if (runBossWon) runCenter(94.0f, 0.3f, COL(150, 255, 170), "CHEFE DERROTADO! +1 VIDA");
        for (i = 0; i < 3; i++) runCardBox(30.0f + i * 200.0f, 120.0f, 210.0f + i * 200.0f, 240.0f, runOffer[i], runSel == i, 0, 0);
        runCenter(262.0f, 0.28f, COL(150, 225, 170), RC_CUE[runOffer[runSel]] > 0 ? "TACOS TROCAM O TACO ATUAL. PASSIVAS FICAM ATE O FIM" : "CARTAS PASSIVAS FICAM ATE O FIM DA CORRIDA");
        runCenter(400.0f, 0.34f, ((overT / 25) & 1) ? COL(255,255,255) : COL(200,205,215), "ESQUERDA/DIREITA ESCOLHE   X CONFIRMA");
    } else if (runScr == RS_MAP) {
        runDrawMap();
    } else if (runScr == RS_SHOP) {
        runCenter(72.0f, 0.5f, COL(255, 215, 70), "LOJA DA CORRIDA");
        for (i = 0; i < 3; i++) runCardBox(30.0f + i * 200.0f, 100.0f, 210.0f + i * 200.0f, 196.0f, runShopCard[i], !runRem && runSel == i, runPrice(runShopCard[i]), runShopSold[i]);
        {
            static const char *IT[3] = { "CURAR 1 VIDA - 55", "REMOVER CARTA - 25", "SAIR DA LOJA" };
            for (i = 0; i < 3; i++) {
                float x1 = 30.0f + i * 200.0f, x2 = x1 + 180.0f;
                runBoxDraw(x1, 214.0f, x2, 254.0f, !runRem && runSel == 3 + i);
                text((x1 + x2) * 0.5f - tw(0.3f, IT[i]) * 0.5f, 228.0f, 0.3f, COL(235, 240, 250), IT[i]);
            }
        }
        if (runRem) {
            int ids[NRC + 1], n = runRemList(ids);
            if (n > 0) {
                sprintf(buf, "REMOVER: %s  (25 MOEDAS)", ids[runRemSel] == 100 ? CUES[runCue].name : RC_NAME[ids[runRemSel]]);
                runCenter(276.0f, 0.36f, COL(255, 200, 150), buf);
                runCenter(296.0f, 0.28f, COL(200, 210, 230), "ESQUERDA/DIREITA TROCA   X CONFIRMA   O VOLTA");
            }
        } else if (runMsg[0]) runCenter(276.0f, 0.36f, COL(255, 235, 150), runMsg);
        runCenter(400.0f, 0.3f, COL(200, 205, 215), "ESQUERDA/DIREITA ESCOLHE   X COMPRA");
    } else if (runScr == RS_REST) {
        runCenter(72.0f, 0.5f, COL(150, 255, 170), "DESCANSO");
        runBoxDraw(60.0f, 130.0f, 300.0f, 230.0f, runSel == 0);
        runBoxDraw(340.0f, 130.0f, 580.0f, 230.0f, runSel == 1);
        text(180.0f - tw(0.4f, "DESCANSAR") * 0.5f, 150.0f, 0.4f, COL(255, 255, 255), "DESCANSAR");
        text(180.0f - tw(0.28f, runLives < 5 ? "GANHA 1 VIDA" : "VIDAS CHEIAS: +25 MOEDAS") * 0.5f, 190.0f, 0.28f, COL(190, 220, 200), runLives < 5 ? "GANHA 1 VIDA" : "VIDAS CHEIAS: +25 MOEDAS");
        text(460.0f - tw(0.4f, "TREINAR") * 0.5f, 150.0f, 0.4f, COL(255, 255, 255), "TREINAR");
        text(460.0f - tw(0.28f, "ESCOLHA 1 DE 3 CARTAS") * 0.5f, 190.0f, 0.28f, COL(190, 220, 200), "ESCOLHA 1 DE 3 CARTAS");
        runCenter(400.0f, 0.34f, COL(200, 205, 215), "ESQUERDA/DIREITA ESCOLHE   X CONFIRMA");
    } else if (runScr == RS_EVT) {
        runCenter(72.0f, 0.5f, COL(210, 160, 255), EVT_T[runEvt]);
        runCenter(110.0f, 0.34f, COL(215, 220, 235), EVT_D[runEvt]);
        if (!runEvtDone) {
            runBoxDraw(60.0f, 170.0f, 300.0f, 250.0f, runSel == 0);
            runBoxDraw(340.0f, 170.0f, 580.0f, 250.0f, runSel == 1);
            text(180.0f - tw(0.34f, EVT_A[runEvt]) * 0.5f, 188.0f, 0.34f, COL(255, 255, 255), EVT_A[runEvt]);
            text(180.0f - tw(0.26f, EVT_A2[runEvt]) * 0.5f, 216.0f, 0.26f, COL(190, 205, 225), EVT_A2[runEvt]);
            text(460.0f - tw(0.34f, EVT_B[runEvt]) * 0.5f, 198.0f, 0.34f, COL(255, 255, 255), EVT_B[runEvt]);
        }
        if (runMsg[0]) runCenter(290.0f, 0.4f, COL(255, 235, 150), runMsg);
        runCenter(400.0f, 0.34f, COL(200, 205, 215), runEvtDone ? "X: VOLTAR AO MAPA" : "ESQUERDA/DIREITA ESCOLHE   X CONFIRMA");
    } else if (runScr == RS_WIN) {
        runCenter(110.0f, 0.7f, COL(150, 255, 170), "CORRIDA COMPLETA!");
        sprintf(buf, "VOCE VENCEU %d PARTIDA(S) E O ULTIMO CHEFE", runWin);
        runCenter(170.0f, 0.4f, COL(255, 245, 190), buf);
        sprintf(buf, "PREMIO: +%d MOEDAS%s", runPrize, runHas(RC_MOEDAS) ? " (EM DOBRO)" : "");
        runCenter(206.0f, 0.46f, COL(255, 215, 70), buf);
        runCenter(400.0f, 0.36f, ((overT / 25) & 1) ? COL(255,255,255) : COL(200,205,215), "X: VOLTAR AO MENU");
    } else if (runDead) {
        runCenter(110.0f, 0.7f, COL(255, 150, 130), "FIM DA CORRIDA");
        sprintf(buf, "VOCE CHEGOU AO ANDAR %d E VENCEU %d PARTIDA(S)", runFloor + 1, runWin);
        runCenter(170.0f, 0.4f, COL(255, 245, 190), buf);
        sprintf(buf, "PREMIO: +%d MOEDAS%s", runPrize, runHas(RC_MOEDAS) ? " (EM DOBRO)" : "");
        runCenter(206.0f, 0.46f, COL(255, 215, 70), buf);
        if (runWin >= runBest && runWin > 0) runCenter(242.0f, 0.4f, COL(150, 255, 170), "NOVO RECORDE DA SESSAO!");
        runCenter(400.0f, 0.36f, ((overT / 25) & 1) ? COL(255,255,255) : COL(200,205,215), "X: VOLTAR AO MENU");
    } else {
        runCenter(110.0f, 0.6f, COL(255, 190, 170), "O RIVAL VENCEU");
        sprintf(buf, "VOCE PERDEU UMA VIDA. RESTAM %d", runLives);
        runCenter(170.0f, 0.44f, COL(255, 245, 190), buf);
        runCenter(400.0f, 0.36f, ((overT / 25) & 1) ? COL(255,255,255) : COL(200,205,215), "X: TENTAR DE NOVO   START: DESISTIR");
    }
    if (runScr != RS_MAP) {
        buf[0] = 0;
        for (i = RC_GORDA; i < RC_T_IL; i++) if (runCards & (1 << i)) { if (buf[0]) strcat(buf, " - "); strcat(buf, RC_NAME[i]); }
        if (runCue > 0) { if (buf[0]) strcat(buf, " - "); strcat(buf, CUES[runCue].name); }
        if (buf[0]) runCenter(374.0f, 0.26f, COL(170, 180, 205), buf);
    }
}

static void drawRunHud(void)                          /* SINUCA RUN: vitorias, vidas e chefe, no canto de baixo */
{
    char buf[96];
    sprintf(buf, "RUN A%d/%d  VIDAS %d  $%d%s%s", runFloor + 1, MAP_F, runLives, runGold, runBoss >= 0 ? "  CHEFE: " : (runNodeT == NT_ELITE ? "  ELITE" : ""), runBoss >= 0 ? BOSS_NAME[runBoss] : "");
    text(8.0f, 434.0f, 0.26f, runBoss >= 0 ? COL(255, 130, 130) : COL(210, 220, 240), buf);
}

/* ---------- configuracao da partida e nome do jogador 2 ---------- */
enum { SR_OPP, SR_LVL, SR_TIME, SR_MODE, SR_TABLE, SR_BALLS, SR_C0, SR_C1, SR_CH0, SR_CH1, SR_WB, SR_GD, SR_GO, SR_NEXT, SR_ABIL, SR_TAUTO, SR_RPL, SR_CLS, SR_TFR, SR_TSZ, NSR };
#define SOLO ((tourney && !tDuo) || training)          /* so um jogador escolhe personagem (torneio e treino) */
#define NSTEPS 4                          /* configurar partida em etapas: 0 partida, 1 personagens, 2 mesa e bolas, 3 bola branca e guia */
static int setStep;
static int oppSel, setSel;                 /* adversario: 0 = BOT, 1 = outro jogador */
static char nameBuf[12];
static int nameLen, nameCur, nameWho;      /* nameWho: 0 = jogador 1, 1 = jogador 2 */
static const char KBCH[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

static int setRows(int *v)                 /* linhas visiveis da etapa atual */
{
    int n = 0;
    switch (setStep) {
    case 0:
        if (!tourney && !training) v[n++] = SR_OPP;
        if (tourney) { v[n++] = SR_TFR; v[n++] = SR_TSZ; }
        if (oppSel == 0 && !training) v[n++] = SR_LVL;
        if (oppSel == 1 || tourney) v[n++] = SR_TIME;                          /* tempo: versus e torneio */
        if (!training) { v[n++] = SR_ABIL; v[n++] = SR_CLS; }                  /* habilidades e so taco padrao: BOT, versus e torneio */
        v[n++] = SR_MODE;
        if (repHave) v[n++] = SR_RPL;                            /* so aparece quando ha replay da partida anterior */
        v[n++] = SR_NEXT;
        break;
    case 1:
        v[n++] = SR_CH0; if (!SOLO) v[n++] = SR_CH1; v[n++] = SR_NEXT;
        break;
    case 2:
        if (!tourney) { v[n++] = SR_TABLE; v[n++] = SR_TAUTO; }      /* torneio: a mesa muda a cada partida */
        if (gmode == GM_BR) { v[n++] = SR_C0; v[n++] = SR_C1; }
        else                { v[n++] = SR_BALLS; }
        v[n++] = SR_NEXT;
        break;
    default:
        v[n++] = SR_WB; v[n++] = SR_GD; v[n++] = SR_GO;
        break;
    }
    return n;
}

static void cycleColor(int pl, int d)      /* cada jogador usa uma cor diferente */
{
    int o = colSel[1 - pl];
    do { colSel[pl] = (colSel[pl] + d + NBRC) % NBRC; } while (colSel[pl] == o);
}

/* ordem de exibicao: personagens por raridade (do mais comum ao mais raro; empate: ordem alfabetica) e mesas em ordem alfabetica.
   so muda a ordem em que aparecem/rodam nos menus: os numeros internos (CHAR_*, TABLES) continuam os mesmos */
static int csOrd[NCHARS], csInv[NCHARS], csOrdOk;        /* casa da grade -> personagem, e o inverso */
static int tabOrd[NTABLES], tabInv[NTABLES], tabOrdOk;   /* posicao na lista -> mesa, e o inverso */
static void csOrdInit(void)
{
    int i, j;
    if (csOrdOk) return;
    for (i = 0; i < NCHARS; i++) csOrd[i] = i;
    for (i = 1; i < NCHARS; i++) {                        /* insercao: estavel e simples */
        int c = csOrd[i];
        for (j = i - 1; j >= 0; j--) {
            int o = csOrd[j];
            if (CHAR_RAR[o] < CHAR_RAR[c] || (CHAR_RAR[o] == CHAR_RAR[c] && strcmp(CHAR_NAME[o], CHAR_NAME[c]) <= 0)) break;
            csOrd[j + 1] = o;
        }
        csOrd[j + 1] = c;
    }
    for (i = 0; i < NCHARS && csOrd[i] != CH_MEU; i++) ;          /* MEU PERSONAGEM: primeira casa da grade */
    for (; i > 0; i--) csOrd[i] = csOrd[i - 1];
    csOrd[0] = CH_MEU;
    for (i = 0; i < NCHARS; i++) csInv[csOrd[i]] = i;
    csOrdOk = 1;
}
static void tabOrdInit(void)
{
    int i, j;
    if (tabOrdOk) return;
    for (i = 0; i < NTABLES; i++) tabOrd[i] = i;
    for (i = 1; i < NTABLES; i++) {
        int t = tabOrd[i];
        for (j = i - 1; j >= 0 && strcmp(TABLES[tabOrd[j]].name, TABLES[t].name) > 0; j--) tabOrd[j + 1] = tabOrd[j];
        tabOrd[j + 1] = t;
    }
    for (i = 0; i < NTABLES; i++) tabInv[tabOrd[i]] = i;
    tabOrdOk = 1;
}

static void cycleChar(int pl, int d)       /* cada jogador usa um personagem diferente */
{
    int o = charSel[1 - pl], v;
    csOrdInit();
    v = charRand[pl] ? NCHARS : csInv[charSel[pl]];                     /* posicao na lista por raridade; NCHARS = ALEATORIO */
    do { v = (v + d + NCHARS + 1) % (NCHARS + 1); } while (v < NCHARS && csOrd[v] == o && !charRand[1 - pl]);
    charRand[pl] = (v == NCHARS);
    if (!charRand[pl]) charSel[pl] = csOrd[v];
    if (pl == 0 && !charRand[0] && (charSel[0] == 16 || charSel[0] == 17)) tableAuto = 1;      /* COVEIRO: usa a mesa Cemiterio (pode desligar em MESA DO PERSONAGEM) */
}

/* ---------- torneio mata-mata ---------- */
static void tourneyNext(void)                    /* escolhe a proxima partida com jogador humano (a que ainda nao tem vencedor) */
{
    int m, t;
    for (m = 0; m < (tN >> tRound) / 2; m++) {
        int a = tSlot[tRound][2 * m], c = tSlot[tRound][2 * m + 1];
        if (tSlot[tRound + 1][m] >= 0 || !(THUM(a) || THUM(c))) continue;
        tPM = m;
        if (THUM(a) && THUM(c))  { tSeat = 0; tOpp = 1; }          /* voce contra o amigo */
        else if (THUM(a))        { tSeat = a; tOpp = c; }
        else                     { tSeat = c; tOpp = a; }
        if (tRound == tRounds - 1) t = TAB_FINAL;                  /* a final sempre usa a mesa especial */
        else do { t = (int)(rnd() % NTABLES); } while (t == tTable || t == TAB_FINAL);   /* a mesa muda a cada partida; a da final fica so para a final */
        tTable = t;
        return;
    }
}

static int tourneyPending(void)                  /* ainda falta partida de jogador humano nesta rodada? */
{
    int m;
    for (m = 0; m < (tN >> tRound) / 2; m++)
        if (tSlot[tRound + 1][m] < 0) return 1;
    return 0;
}

static int tRoundDone(int r)                     /* todos os jogos da fase r ja acabaram? (so entao o chaveamento mostra os resultados dela) */
{
    int m;
    for (m = 0; m < (tN >> r) / 2; m++)
        if (tSlot[r + 1][m] < 0) return 0;
    return 1;
}

static void tourneyPrepare(void)                 /* simula as partidas so de BOTs da rodada e marca a proxima dos jogadores */
{
    int m;
    for (m = 0; m < (tN >> tRound) / 2; m++) {
        int a = tSlot[tRound][2 * m], c = tSlot[tRound][2 * m + 1];
        if (!THUM(a) && !THUM(c)) tSlot[tRound + 1][m] = (rnd() & 1) ? a : c;
    }
    tourneyNext();
}

static void tourneyBegin(void)                   /* sorteia personagens e chaves */
{
    int i, j, t, n = 0, ids[NCHARS], ord[16], nh = tDuo ? 2 : 1;
    tN = tBig ? 16 : 8; tRounds = tBig ? 4 : 3; tNewPrize = 0;
    for (i = 0; i < 5; i++) for (j = 0; j < 16; j++) tSlot[i][j] = -1;
    for (i = 0; i < NCHARS; i++) if (i != CH_MEU && i != charSel[0] && !(tDuo && i == charSel[1])) ids[n++] = i;
    for (i = n - 1; i > 0; i--) { j = (int)(rnd() % (unsigned)(i + 1)); t = ids[i]; ids[i] = ids[j]; ids[j] = t; }
    for (i = 0; i < nh; i++) {                   /* jogadores: nome digitado */
        tChar[i] = charSel[i]; strcpy(tName[i], pnames[i]);
        tCue[i] = (!tClassic && CHAR_CUE[charSel[i]] >= 0) ? CHAR_CUE[charSel[i]] : 0;   /* regra: so o taco CLASSICO (ou, sem a regra, o taco do seu personagem) */
    }
    for (i = nh; i < tN; i++) { tChar[i] = ids[i - nh]; snprintf(tName[i], sizeof tName[i], "%s", CHAR_NAME[tChar[i]]); }   /* rivais: so o nome do personagem */
    for (i = 0; i < tN; i++) ord[i] = i;
    for (i = tN - 1; i > 0; i--) { j = (int)(rnd() % (unsigned)(i + 1)); t = ord[i]; ord[i] = ord[j]; ord[j] = t; }   /* posicao na chave: o amigo pode cair contra voce ja na estreia */
    for (i = 0; i < tN; i++) tSlot[0][i] = ord[i];
    tRound = 0; tRes = 0; tChamp = -1; mode = 0; tTable = -1; tSeat = 0;
    tourneyPrepare();
    state = S_BRACKET;
}

static void tourneyPlay(void)                    /* comeca a proxima partida */
{
    int vs = THUM(tOpp);
    charSel[0] = tChar[tSeat]; charSel[1] = tChar[tOpp];
    cueSel[0] = onlyClassic ? 0 : tCue[tSeat];
    cueSel[1] = (vs && !onlyClassic) ? tCue[tOpp] : 0;
    rs += 7919 + menuT;
    vsBegin(vs ? 1 : 0);
}

static void tourneyPrize(void)                   /* campeao (jogador 1, dono do perfil): libera a moldura CAMPEAO e o titulo CAMPEAO DO TORNEIO na loja */
{
    int had = ((shOwn[SC_MOLDURA] >> MOL_CAMP) & 1) && ((shOwn[SC_TITULO] >> TIT_CAMP) & 1);
    shOwn[SC_MOLDURA] |= (int)(1u << MOL_CAMP); shOwn[SC_TITULO] |= (int)(1u << TIT_CAMP);
    tNewPrize = !had;
    shopSave();                                  /* grava a loja e o perfil (torneios ganhos) */
}

static void tourneyAfter(void)                   /* chamado ao sair da tela de fim de partida */
{
    int win = winner == 0 ? tSeat : tOpp, r, m;
    if (!onlyClassic) { tCue[tSeat] = cueSel[0]; if (mode == 1) tCue[tOpp] = cueSel[1]; }
    tSlot[tRound + 1][tPM] = win;
    if (tourneyPending()) { tourneyNext(); tRes = 0; }          /* o outro jogador ainda tem a partida dele nesta fase */
    else if (tRound == tRounds - 1) {
        tChamp = win; tRes = THUM(win) ? 3 : 2;
        if (win == 0) { stats[ST_TORN]++; tourneyPrize(); }
    } else {
        int vivo = 0;
        for (m = 0; m < (tN >> (tRound + 1)); m++) if (THUM(tSlot[tRound + 1][m])) vivo = 1;
        if (vivo) { tRound++; tourneyPrepare(); tRes = 1; }
        else {
            for (r = tRound + 1; r < tRounds; r++)     /* jogadores eliminados: o resto do torneio e simulado */
                for (m = 0; m < (tN >> r) / 2; m++)
                    tSlot[r + 1][m] = (rnd() & 1) ? tSlot[r][2 * m] : tSlot[r][2 * m + 1];
            tChamp = tSlot[tRounds][0]; tRes = 2;
        }
    }
    state = S_BRACKET;
}

static void tourneyExit(void)                    /* sai do torneio e devolve os personagens escolhidos */
{
    charSel[0] = tChar[0]; if (tDuo) charSel[1] = tChar[1];
    tourney = 0; tSeat = 0;
}

static void bracketInput(u32 pr)
{
    if (pr & (PAD_CROSS | PAD_START)) {
        if (tRes <= 1) tourneyPlay();
        else { tourneyExit(); menuInit(); state = S_MENU; }
    } else if (pr & PAD_SELECT) { tourneyExit(); menuInit(); state = S_MENU; }
}

/* ---------- SELETOR DE PERSONAGEM (etapa 1): grade de retratos, cursor por jogador, pedestais e PRONTO ---------- */
#define CS_COLS 7
#define CS_ROWS 3
#define CS_RND  NCHARS                                /* casa do ALEATORIO (depois dos personagens; as ultimas casas ficam vazias) */
static int csStage, csReady[4], csPos, csInit;        /* csStage: 0 jogador 1 escolhe, 1 jogador 2 (ou BOT) escolhe, 2 os dois prontos */
static const u8 CSC[4][3] = { {255,215,60}, {90,220,255}, {255,140,60}, {150,255,130} };   /* cor de cada jogador: dourado e ciano */

static int csSlot(int pl) { csOrdInit(); return charRand[pl] ? CS_RND : csInv[charSel[pl]]; }
static int csN(void) { return SOLO ? 1 : (duoSel ? 4 : 2); }   /* quantos personagens escolher */
static int csChooser(void) { return csStage < csN() ? csStage : csN() - 1; }
static int csOwner(int pl, int slot)                  /* quem ja travou este personagem (-1 = ninguem) */
{
    int o;
    csOrdInit();
    if (slot < NCHARS) for (o = 0; o < csN(); o++) if (o != pl && csReady[o] && !charRand[o] && charSel[o] == csOrd[slot]) return o;
    return -1;
}
static int csTaken(int pl, int slot) { return csOwner(pl, slot) >= 0; }
static void csEnsure(void)
{
    if (csInit) return;
    csInit = 1; csStage = 0; memset(csReady, 0, sizeof csReady); csPos = csSlot(0);
}
static int csMove(int pos, int dx, int dy)            /* anda pela grade pulando as casas vazias */
{
    int r = pos / CS_COLS, c = pos % CS_COLS, n;
    for (n = 0; n < 24; n++) {
        c = (c + dx + CS_COLS) % CS_COLS; r = (r + dy + CS_ROWS) % CS_ROWS;
        if (r * CS_COLS + c <= CS_RND) return r * CS_COLS + c;
    }
    return pos;
}
static void csApply(int pl)                           /* aplica a casa do cursor ao jogador pl */
{
    if (csPos == CS_RND) charRand[pl] = 1;
    else if (!csTaken(pl, csPos)) { csOrdInit(); charRand[pl] = 0; charSel[pl] = csOrd[csPos]; }
    if (pl == 0 && !charRand[0] && (charSel[0] == 16 || charSel[0] == 17)) tableAuto = 1;      /* COVEIRO: usa a mesa Cemiterio */
    if (!charRand[pl]) {                                   /* quem ainda nao escolheu sai da frente */
        int o, k;
        for (o = 0; o < csN(); o++) {
            if (o == pl || csReady[o] || charRand[o] || charSel[o] != charSel[pl]) continue;
            for (k = 0; k < csN(); ) { if (k != o && charSel[k] == charSel[o]) { charSel[o] = (charSel[o] + 1) % NCHARS; k = 0; } else k++; }
        }
    }
}
static int csEd, csEdLin;                              /* editor aberto e linha atual */
static void edInput(u32 pr)
{
    int k, d = ((pr & PAD_RIGHT) ? 1 : 0) - ((pr & PAD_LEFT) ? 1 : 0);
    if (pr & PAD_UP)   csEdLin = (csEdLin + P_N - 1) % P_N;
    if (pr & PAD_DOWN) csEdLin = (csEdLin + 1) % P_N;
    if (d) do meu[csEdLin] = (meu[csEdLin] + d + MMAX[csEdLin]) % MMAX[csEdLin]; while (!itemLivre(csEdLin, meu[csEdLin]));
    if (pr & PAD_SQUARE) for (k = 0; k < P_N; k++) do meu[k] = (int)(rnd() % MMAX[k]); while (!itemLivre(k, meu[k]));
    if (pr & (PAD_CROSS | PAD_CIRCLE | PAD_START)) csEd = 0;
}

static void csInput(u32 pr)
{
    int pl, dx = ((pr & PAD_RIGHT) ? 1 : 0) - ((pr & PAD_LEFT) ? 1 : 0), dy = ((pr & PAD_DOWN) ? 1 : 0) - ((pr & PAD_UP) ? 1 : 0);
    csEnsure();
    pl = csChooser();
    if (csEd) { edInput(pr); return; }
    if ((pr & PAD_SQUARE) && csStage < csN() && csPos < NCHARS && csOrd[csPos] == CH_MEU && !csTaken(pl, csPos)) { csApply(pl); csEd = 1; csEdLin = 0; return; }
    if (pr & PAD_L1) { setStep = 0; setSel = 0; return; }
    if (pr & (PAD_R1 | PAD_START)) { setStep = 2; setSel = 0; return; }
    if (pr & PAD_CIRCLE) {                                      /* O: destrava o ultimo jogador (no comeco, volta uma etapa) */
        if (csStage == 0) { setStep = 0; setSel = 0; return; }
        csStage = (csStage >= csN()) ? csN() - 1 : csStage - 1;
        csReady[csStage] = 0; csPos = csSlot(csStage);
        return;
    }
    if (csStage >= csN()) { if (pr & PAD_CROSS) { setStep = 2; setSel = 0; } return; }
    if (dx || dy) { csPos = csMove(csPos, dx, dy); csApply(pl); }
    if (pr & PAD_CROSS) {
        if (csTaken(pl, csPos)) return;
        csApply(pl);
        csReady[pl] = 1;
        csStage = pl + 1; if (csStage < csN()) csPos = csSlot(csStage);
    }
}

static void resolveRandoms(void)                /* ALEATORIO: sorteia personagens (diferentes entre si) e a mesa */
{
    int pl;
    for (pl = 0; pl < (duoSel ? 4 : 2); pl++) {
        int c, k, used, tries = 0;
        if (!charRand[pl]) continue;
        do { c = (int)(rnd() % NCHARS); used = 0; for (k = 0; k < (duoSel ? 4 : 2); k++) if (k != pl && charSel[k] == c) used = 1; } while (used && ++tries < 60);
        charSel[pl] = c;
    }
    if (tableRandom && !tableAuto) tableSel = (int)(rnd() % NTABLES);
}

static void startMatch(void)
{
    rs += 7919 + menuT;
    seqNow = 0;
    resolveRandoms();
    wbSel[1] = wbSel[0];                         /* a cor da bola branca vale para a partida toda */
    setSkins(gmode == GM_BR);
    if (training)     { abilOn = 1;     onlyClassic = 0; }          /* treino: tudo liberado */
    else if (tourney) { abilOn = tAbil; onlyClassic = tClassic; }
    else              { abilOn = !abilSel; onlyClassic = clsSel; }   /* BOT e versus */
    if (tableAuto && CHAR_TAB[charSel[0]] >= 0) tableSel = CHAR_TAB[charSel[0]];
    if (tourney) { tourneyBegin(); return; }
    vsBegin(oppSel);
}

/* SINUCA RUN: proxima partida da corrida (MINI, adversario e mesa sorteados, BOT mais forte a cada vitoria) */
static void runNext(void)
{
    int c, tries = 0;
    rs += 7919 + menuT; seqNow = 0;
    training = 0; tourney = 0; oppSel = 0; duoSel = 0;
    runScr = RS_NONE;
    runBoss = (runNodeT == NT_BOSS) ? (runBossBase + runFloor / 3) % NBOSS : -1;
    gmode = GM_MINI; botLevel = (runFloor * 6) / MAP_F;                          /* o BOT sobe de nivel a cada andar */
    if (runNodeT == NT_ELITE || runNodeT == NT_BOSS) botLevel++;                 /* elite e chefe: um nivel acima */
    if (botLevel > NLEVELS - 1) botLevel = NLEVELS - 1;
    do { c = (int)(rnd() % NCHARS); } while ((c == CH_MEU || c == charSel[0]) && ++tries < 60);
    charSel[1] = c; charRand[1] = 0;
    tableSel = (int)(rnd() % NTABLES);
    wbSel[1] = wbSel[0];
    setSkins(0);
    abilOn = 1; onlyClassic = 0;
    runPick = 0; runDead = 0;
    if (runBoss == 3 && runStolen < 0 && runStolenCue == 0) {                  /* O LADRAO: rouba uma carta passiva (ou o taco) */
        int k, n = 0, pool[NRC];
        for (k = RC_GORDA; k < RC_T_IL; k++) if (runCards & (1 << k)) pool[n++] = k;
        if (n > 0) { runStolen = pool[(int)(rnd() % (unsigned int)n)]; runCards &= ~(1 << runStolen); }
        else if (runCue > 0) { runStolenCue = runCue; runCue = 0; }
    }
    vsBegin(0);
    if (runBoss == 0) { blkRubble(); blkOwner = 1; blkSettle(); }                  /* O MURO: blocos duros so para o jogador */
    if (runBoss >= 0) { char tb[64]; sprintf(tb, "CHEFE: %s", BOSS_NAME[runBoss]); setmsg(tb); }
}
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
    const float w = 44.0f, h = 38.0f, sk = 6.0f;
    int i, ch = csChooser(), isCur = (slot == csPos && csStage < csN()), own = -1, col;
    float pu = 0.5f + 0.5f * sinf(menuT * 0.2f);
    u64 bc;
    int rr = 96, rg = 104, rb = 122;                              /* cor da carta: a da raridade (ou cinza se vazia) */
    for (i = 0; i < csN(); i++) if (csReady[i] && slot == csSlot(i)) own = i;
    col = isCur ? ch : own;
    if (isCur) y -= 3.0f;                                         /* a carta escolhida sobe um pouco */
    csOrdInit();
    if (slot < NCHARS) rarRGB(CHAR_RAR[csOrd[slot]], &rr, &rg, &rb);
    if (col >= 0) {                                               /* brilho em volta da carta */
        int a = isCur ? 0x20 + (int)(0x24 * pu) : 0x30;
        slant(x - 4.0f, y - 4.0f, x + w + 4.0f, y + h + 4.0f, sk, CA(CSC[col][0], CSC[col][1], CSC[col][2], a));
    }
    bc = col >= 0 ? COL(CSC[col][0], CSC[col][1], CSC[col][2]) : COL(rr / 2 + 30, rg / 2 + 30, rb / 2 + 30);
    slant(x + 2.0f, y + 4.0f, x + w + 2.0f, y + h + 4.0f, sk, CA(0, 0, 0, 0x34));                 /* sombra */
    slant(x - 1.5f, y - 1.5f, x + w + 1.5f, y + h + 1.5f, sk, bc);                                /* borda */
    slantG(x, y, x + w, y + h, sk, COL(rr / 5 + 12, rg / 5 + 12, rb / 5 + 22), COL(rr / 9 + 6, rg / 9 + 6, rb / 9 + 12));
    if (slot < NCHARS) {
        float cx = x + w * 0.5f + sk * 0.5f;
        discN(cx, y + 15.0f, 15.0f, CA(rr, rg, rb, 0x1c), 14);
        bustYMax = 21.0f; charOln = (CS_OUTLINE_ALL || isCur || col >= 0);
        drawChar(csOrd[slot], cx, y + 15.0f, 0.32f, isCur ? 1 : 0, menuT, 0);
        bustYMax = 25.0f; charOln = 0;
        slantSeg(x, x + w, y, h, sk, 0.9f, 1.0f, rarCol(CHAR_RAR[csOrd[slot]]));                  /* faixa da raridade */
    } else if (slot == CS_RND) {
        text(x + w * 0.5f + 3.0f - tw(0.7f, "?") * 0.5f, y + 8.0f, 0.7f, COL(255,230,120), "?");
    } else {
        text(x + w * 0.5f + 3.0f - tw(0.7f, "?") * 0.5f, y + 8.0f, 0.7f, COL(60,56,86), "?");
    }
    if (isCur && slot < NCHARS && csTaken(ch, slot)) {
        slant(x, y, x + w, y + h, sk, CA(0, 0, 0, 0x50));
        text(x + w * 0.5f + 3.0f - tw(0.2f, "EM USO") * 0.5f, y + 14.0f, 0.2f, COL(255,120,110), "EM USO");
    }
    if (col >= 0) {                                               /* etiqueta: de quem e a carta */
        const char *tg = (col == 1 && oppSel == 0) ? "BOT" : (col == 1 ? "P2" : (col == 2 ? "P3" : (col == 3 ? "P4" : "P1")));
        float tgw = tw(0.2f, tg) + 7.0f;
        slant(x + 1.0f, y + 1.0f, x + 1.0f + tgw, y + 11.0f, 3.0f, COL(CSC[col][0], CSC[col][1], CSC[col][2]));
        text(x + 5.0f, y + 2.0f, 0.2f, COL(10, 12, 24), tg);
    }
}

static const char *csWho(int pl)                                  /* nome de quem controla o jogador pl */
{
    return (oppSel == 0 && !(tourney && tDuo) && (pl & 1)) ? (duoSel ? (pl == 1 ? "BOT 1" : "BOT 2") : "BOT") : (pl == 2 ? "JOGADOR 3" : (pl == 3 ? "JOGADOR 4" : pnames[pl]));
}

static void csHeroBack(int pl, float x1, float x2)                /* painel alto do jogador (como a tela de selecao de um jogo de luta) */
{
    const float y1 = 64.0f, y2 = 418.0f, sk = 14.0f;
    int hot = (csStage < csN() && csChooser() == pl), on = hot || csReady[pl], k;
    const u8 *cc = CSC[pl];
    u64 ac = on ? COL(cc[0], cc[1], cc[2]) : COL(70, 80, 104);
    float pu = 0.5f + 0.5f * sinf(menuT * 0.1f), mx = (x1 + x2) * 0.5f + sk * 0.5f;
    const char *who = csWho(pl);
    float tg = tw(0.28f, who) + 18.0f;
    slant(x1 + 4, y1 + 5, x2 + 4, y2 + 5, sk, CA(0, 0, 0, 0x34));
    slantG(x1, y1, x2, y2, sk, on ? CA(cc[0] / 4 + 10, cc[1] / 4 + 10, cc[2] / 4 + 22, 0x7a) : CA(22, 26, 46, 0x7a), CA(6, 8, 20, 0x7a));
    for (k = 0; k < 4; k++) slant(x1 + 12 + k * 28.0f, y1, x1 + 20 + k * 28.0f, y2, sk, CA(255, 255, 255, 0x06));    /* listras */
    if (on) {                                                                                                          /* holofote */
        quad(mx - 10.0f, y1 + 20.0f, mx + 10.0f, y1 + 20.0f, mx + 58.0f, 350.0f, mx - 58.0f, 350.0f, CA(cc[0], cc[1], cc[2], 0x0c + (int)(6 * pu)));
        discN(mx, 345.0f, 56.0f, CA(cc[0], cc[1], cc[2], 0x0e), 20);
    }
    beam(x1 + sk, y1, x2 + sk, y1, 3.0f, ac);
    beam(x1, y2, x2, y2, 3.0f, ac);
    beam(x1 + sk, y1, x1, y2, 2.0f, ac);
    beam(x2 + sk, y1, x2, y2, 2.0f, ac);
    slant(x1 + 8, y1 + 7, x1 + 8 + tg, y1 + 25, 5.0f, ac);                                                          /* etiqueta: quem joga */
    text(x1 + 17, y1 + 10, 0.28f, COL(10, 12, 24), who);
}

static void csFig(int pl, float px, float cy, float s, float ny, int big)   /* personagem do jogador pl: figura, chao e placa de nome */
{
    int ci = charRand[pl] ? (menuT / 90) % NCHARS : charSel[pl];
    int hot = (csStage < csN() && csChooser() == pl), rdy = csReady[pl], on = hot || rdy;
    float bob = hot ? -2.0f * (0.5f + 0.5f * sinf(menuT * 0.06f)) : 0.0f, fy = cy + 107.0f * s, rx = 35.0f * s + 6.0f;
    const u8 *cc = CSC[pl];
    u64 ac = on ? COL(cc[0], cc[1], cc[2]) : COL(70, 80, 104);
    const char *nm = charRand[pl] ? "ALEATORIO" : CHAR_NAME[ci], *st;
    char lb[48];
    u64 sc;
    if (!big && on) discN(px, cy + 10.0f * s, 44.0f * s, CA(cc[0], cc[1], cc[2], 0x12), 16);
    ell(px, fy + 3.0f, rx, rx * 0.17f, CA(0, 0, 0, 0x60));                       /* sombra e plataforma */
    ell(px, fy + 1.0f, rx * 0.86f, rx * 0.13f, ac);
    ell(px, fy, rx * 0.72f, rx * 0.09f, COL(14, 18, 34));
    charOln = 1; drawChar(ci, px, cy + bob, s, on ? 1 : 0, menuT, 1); charOln = 0;
    slant(px - 60.0f, ny - 1.0f, px + 60.0f + 8.0f, ny + (big ? 23.0f : 19.0f), 8.0f, ac);                                      /* placa do nome */
    slantG(px - 59.0f, ny, px + 59.0f + 8.0f, ny + (big ? 22.0f : 18.0f), 8.0f, on ? COL(cc[0] / 3 + 8, cc[1] / 3 + 8, cc[2] / 3 + 16) : COL(28, 32, 52), COL(8, 10, 22));
    if (big) {
        textCF(px + 4.0f, ny + 4.0f, 0.34f, on ? COL(255, 248, 220) : COL(185, 195, 210), nm, 100.0f);
        if (rdy)      { st = "PRONTO!";       sc = COL(120, 255, 150); }
        else if (hot) { st = "ESCOLHENDO..."; sc = ((menuT / 20) & 1) ? COL(255, 230, 90) : COL(190, 160, 50); }
        else          { st = (pl & 1) && oppSel == 0 ? "BOT" : "AGUARDANDO"; sc = COL(120, 130, 148); }
        textCF(px + 4.0f, ny + 30.0f, 0.26f, sc, st, 110.0f);
    } else {
        sprintf(lb, "%s: %s", pl == 2 ? "J3" : (pl == 3 ? "J4" : (pl == 1 ? "J2" : "J1")), nm);
        textCF(px + 4.0f, ny + 3.0f, 0.24f, on ? COL(255, 248, 220) : COL(185, 195, 210), lb, 106.0f);
        if (rdy) text(px + 58.0f, ny + 20.0f, 0.2f, COL(120, 255, 150), "OK");
    }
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
    const float tw0 = 44.0f, th0 = 38.0f, gx = 4.0f, gy = 4.0f;
    float x0 = 320.0f - (CS_COLS * tw0 + (CS_COLS - 1) * gx) * 0.5f, y0 = 68.0f;
    int i, ch = csChooser(), sl, id, hasId, taken;
    csEnsure();
    if (csEd) { edDraw(); return; }

    /* paineis altos dos jogadores (esquerda x direita), com o personagem grande */
    csHeroBack(0, 6.0f, 134.0f);
    csHeroBack(1, 498.0f, 626.0f);
    if (SOLO) {
        textCF(569.0f, 230.0f, 0.3f, COL(120, 130, 148), "SEM RIVAL", 110.0f);
        csFig(0, 77.0f, 186.0f, 1.5f, 366.0f, 1);
    } else if (duoSel) {                                           /* time 1 x time 2: dois por lado */
        csFig(0, 77.0f, 150.0f, 0.95f, 262.0f, 0);  csFig(2, 77.0f, 322.0f, 0.6f, 394.0f, 0);
        csFig(1, 569.0f, 150.0f, 0.95f, 262.0f, 0); csFig(3, 569.0f, 322.0f, 0.6f, 394.0f, 0);
        rect(20, 290, 122, 291, CA(255, 255, 255, 0x18)); rect(512, 290, 614, 291, CA(255, 255, 255, 0x18));
    } else {
        csFig(0, 77.0f, 186.0f, 1.5f, 366.0f, 1);
        csFig(1, 569.0f, 186.0f, 1.5f, 366.0f, 1);
    }

    /* grade de retratos */
    for (i = 0; i < CS_COLS * CS_ROWS; i++)
        csTile(i, x0 + (i % CS_COLS) * (tw0 + gx), y0 + (i / CS_COLS) * (th0 + gy));
    if (!SOLO) textC(192.0f, 0.5f, COL(255, 215 + (int)(30 * sinf(menuT * 0.07f)), 70), "VS");

    /* ficha do personagem sob o cursor: nome, raridade, taco e barras de atributo */
    sl = csPos;
    csOrdInit();
    hasId = sl < NCHARS;
    id = hasId ? csOrd[sl] : 0;
    taken = hasId && csTaken(ch, sl);
    panel(152.0f, 212.0f, 488.0f, 396.0f);
    if (hasId) {
        static const char *const SN[4] = { "FORCA", "EFEITO", "MIRA", "CONTROLE" };
        static const u8 SCOL[4][3] = { {255,110,60}, {90,170,255}, {110,230,140}, {200,140,255} };
        const CueDef *cd = &CUES[CHAR_CUE[id] >= 0 ? CHAR_CUE[id] : 0];
        int sv[4], q, rr, rg, rb;
        char buf[64];
        sv[0] = cd->force; sv[1] = cd->effect; sv[2] = cd->aim; sv[3] = cd->ctl;
        textCF(320.0f, 220.0f, 0.56f, taken ? COL(255, 140, 120) : COL(255, 248, 220), CHAR_NAME[id], 300.0f);
        rarRGB(CHAR_RAR[id], &rr, &rg, &rb);
        if (taken) {
            sprintf(buf, "EM USO PELO JOGADOR %d", csOwner(ch, sl) + 1);
            textCF(320.0f, 250.0f, 0.28f, COL(255, 140, 120), buf, 300.0f);
        } else {
            float pw = tw(0.26f, RAR_NAME[CHAR_RAR[id]]) + 28.0f;
            slant(320.0f - pw * 0.5f - 4.0f, 248.0f, 320.0f + pw * 0.5f - 4.0f, 264.0f, 6.0f, COL(rr, rg, rb));
            textCF(320.0f, 251.0f, 0.26f, COL(10, 12, 24), RAR_NAME[CHAR_RAR[id]], pw - 10.0f);
        }
        for (q = 0; q < 4; q++) {
            float yy = 276.0f + q * 22.0f, bx = 262.0f;
            int n = (sv[q] + 5) / 10, b2;
            char vb[8];
            text(172.0f, yy, 0.28f, COL(175, 185, 200), SN[q]);
            slant(bx - 2.0f, yy, bx + 172.0f, yy + 12.0f, 4.0f, COL(14, 18, 34));
            for (b2 = 0; b2 < 10; b2++)
                if (b2 < n) slant(bx + b2 * 17.0f + 1.0f, yy + 2.0f, bx + b2 * 17.0f + 14.0f, yy + 10.0f, 3.0f, COL(SCOL[q][0], SCOL[q][1], SCOL[q][2]));
            sprintf(vb, "%d", sv[q]);
            text(bx + 184.0f, yy, 0.26f, COL(255, 255, 255), vb);
        }
        if (id == CH_MEU) textCF(320.0f, 366.0f, 0.28f, COL(150, 225, 170), "QUADRADO: PERSONALIZAR", 300.0f);
        else {
            sprintf(buf, "TACO: %s", CHAR_CUE[id] >= 0 ? CUES[CHAR_CUE[id]].name : "PADRAO");
            textCF(320.0f, 364.0f, 0.28f, COL(150, 220, 255), buf, 300.0f);
            sprintf(buf, "MESA: %s", CHAR_TAB[id] >= 0 ? TABLES[CHAR_TAB[id]].name : "LIVRE");
            textCF(320.0f, 380.0f, 0.26f, COL(190, 200, 215), buf, 300.0f);
        }
    } else if (sl == CS_RND) {
        textCF(320.0f, 224.0f, 0.56f, COL(255, 230, 120), "ALEATORIO", 300.0f);
        text(320.0f - tw(1.6f, "?") * 0.5f, 270.0f, 1.6f, COL(255, 230, 120), "?");
        textCF(320.0f, 366.0f, 0.28f, COL(190, 200, 215), "SORTEIA UM PERSONAGEM NA HORA DE JOGAR", 310.0f);
    } else {
        textCF(320.0f, 300.0f, 0.5f, COL(120, 130, 148), "EM BREVE", 300.0f);
    }
    if (csStage >= csN()) {                                         /* todos prontos */
        slant(152.0f, 399.0f, 480.0f, 420.0f, 8.0f, ((menuT / 25) & 1) ? COL(30, 130, 60) : COL(20, 90, 44));
        textCF(324.0f, 403.0f, 0.28f, COL(255, 255, 255), "PRONTO! X OU START: PROXIMA ETAPA   O: VOLTAR", 320.0f);
    }
}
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
        else if (row == SR_CH1) text(98, y, 0.5f, tc, (oppSel || (tourney && tDuo)) ? "PERSONAGEM JOGADOR 2" : "PERSONAGEM DO RIVAL");
        else if (row == SR_WB && oppSel) text(98, y, 0.5f, tc, "BOLA BRANCA (OS DOIS)");
        else if (row == SR_GD && oppSel) text(98, y, 0.5f, tc, "LINHA GUIA (OS DOIS)");
        else                    text(98, y, 0.5f, tc, LBL[row]);
        switch (row) {
        case SR_OPP:   strcpy(buf, duoSel ? (oppSel ? "< 2X2 AMIGOS >" : "< 2X2 VS RIVAL >") : (oppSel ? "< JOGADOR 2 >" : "< RIVAL >")); break;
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
        hint = "LIGADAS: VOCE USA PODERES (O NA MIRA). DESLIGADAS: SEM PODERES PARA VOCE E PARA O RIVAL (MESTRE INCLUSO)";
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
             : (botLevel == 1 ? "MEDIO: COMPORTAMENTO PADRAO DO RIVAL" : "DIFICIL: MIRA QUASE PERFEITA E RESPOSTA RAPIDA");
    else if (v[setSel] == SR_TFR)
        hint = tDuo ? "SEU AMIGO ENTRA NA CHAVE (CONTROLE 2). O SORTEIO DECIDE QUANDO VOCES SE ENFRENTAM" : "SO VOCE CONTRA OS RIVAIS DO CONSOLE";
    else if (v[setSel] == SR_TSZ)
        hint = tBig ? "OITAVAS: 16 JOGADORES (OITAVAS, QUARTAS, SEMIFINAL E FINAL)" : "QUARTAS: 8 JOGADORES (QUARTAS, SEMIFINAL E FINAL)";
    else if (v[setSel] == SR_OPP)
        hint = oppSel ? "JOGADOR 2: DOIS JOGADORES NO MESMO CONSOLE" : "RIVAL: VOCE JOGA CONTRA O CONSOLE";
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
            sprintf(vs, "%s  VS  %s", pnames[0], oppSel ? pnames[1] : "RIVAL");
            if (duoSel && !training && !tourney) strcpy(vs, oppSel ? "JOGADOR 1+3  VS  JOGADOR 2+4" : "JOGADOR 1+3  VS  RIVAL 1+2");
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
    else            textCF(tx, 374.0f, 0.26f, COL(150,160,180), "RIVAL", 160.0f);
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
/* ================= LOJA: efeitos (giz, rastro, cacapa, moldura) e a tela da loja ================= */
static const u8 SH_CH[5][4][3] = {       /* giz: sombra, cor, brilho, po */
    { {20,40,90},  {60,120,225}, {120,175,250}, {170,210,255} },
    { {10,70,30},  {50,200,90},  {130,250,160}, {170,255,190} },
    { {110,20,70}, {235,80,170}, {255,160,215}, {255,190,230} },
    { {110,80,0},  {235,180,30}, {255,225,110}, {255,235,130} },
    { {50,20,100}, {140,80,230}, {190,150,255}, {210,180,255} } };

static const u8 SH_CH2[8][4][3] = {      /* giz novos (itens 6 a 13): sombra, cor, brilho, po */
    { {110,10,20},  {225,50,60},  {255,130,130}, {255,170,170} },     /* 6 VERMELHO */
    { {130,60,0},   {250,140,30}, {255,190,100}, {255,210,140} },     /* 7 LARANJA */
    { {0,90,100},   {30,210,220}, {130,245,250}, {170,250,255} },     /* 8 CIANO */
    { {60,100,0},   {160,230,30}, {210,255,110}, {225,255,150} },     /* 9 VERDE ACIDO */
    { {4,4,8},      {40,40,52},   {110,110,135}, {150,150,175} },     /* 10 OBSIDIANA */
    { {70,75,88},   {185,190,205},{235,240,250}, {245,248,255} },     /* 11 PRATA */
    { {70,8,30},    {150,25,60},  {215,90,120},  {240,130,160} },     /* 12 VINHO */
    { {150,160,175},{240,245,252},{255,255,255}, {255,255,255} } };   /* 13 NEVE */

static const u8 SH_CH3[6][4][3] = {      /* giz novos (itens 16 a 21): sombra, cor, brilho, po */
    { {120,110,0},  {245,225,40}, {255,248,140}, {255,250,170} },     /* 16 AMARELO */
    { {4,12,60},    {20,50,140},  {90,120,215},  {130,160,240} },     /* 17 MARINHO */
    { {0,80,80},    {30,190,170}, {120,235,215}, {160,245,230} },     /* 18 TURQUESA */
    { {90,70,130},  {190,160,235},{225,205,252}, {236,222,255} },     /* 19 LILAS */
    { {80,45,10},   {180,115,50}, {230,170,100}, {240,195,140} },     /* 20 BRONZE */
    { {140,40,30},  {255,110,90}, {255,170,150}, {255,195,180} } };   /* 21 CORAL */

static void chalkCol(int st, int k, int *r, int *gg, int *bb)
{
    if (st >= 16) { *r = SH_CH3[st - 16][k][0]; *gg = SH_CH3[st - 16][k][1]; *bb = SH_CH3[st - 16][k][2]; return; }
    if (st == 5) {                                       /* ARCO-IRIS: muda de cor sozinho */
        hue3(menuT * 0.02f + k * 0.05f, r, gg, bb);
        if (k == 0) { *r /= 3; *gg /= 3; *bb /= 3; }
        else if (k >= 2) { *r = (*r + 255) / 2; *gg = (*gg + 255) / 2; *bb = (*bb + 255) / 2; }
        return;
    }
    if (st >= 14) {                                      /* 14 FOGO (vermelho-laranja-amarelo) e 15 GALAXIA (azul-roxo-rosa): animados */
        float h = st == 14 ? 0.035f + 0.035f * sinf(menuT * 0.12f + k * 0.9f) : 0.62f + 0.14f * sinf(menuT * 0.05f + k * 0.7f);
        hue3(h, r, gg, bb);
        if (k == 0) { *r /= 3; *gg /= 3; *bb /= 3; }
        else if (k >= 2) { *r = (*r + 255) / 2; *gg = (*gg + 255) / 2; *bb = (*bb + 255) / 2; }
        return;
    }
    if (st >= 6) { *r = SH_CH2[st - 6][k][0]; *gg = SH_CH2[st - 6][k][1]; *bb = SH_CH2[st - 6][k][2]; return; }
    *r = SH_CH[st][k][0]; *gg = SH_CH[st][k][1]; *bb = SH_CH[st][k][2];
}

static void cubeQuad(float cx, float cy, float ux, float uy, float vx, float vy, float h, float off, u64 c)
{
    quad(cx - ux*h + off - vx*h, cy - uy*h + off - vy*h, cx + ux*h + off - vx*h, cy + uy*h + off - vy*h,
         cx + ux*h + off + vx*h, cy + uy*h + off + vy*h, cx - ux*h + off + vx*h, cy - uy*h + off + vy*h, c);
}

/* cubo de giz esfregando na ponta (tx,ty) do taco que aponta para o angulo a, com nuvenzinhas de po */
static void chalkFxAt(float tx, float ty, float a, int an, int st)
{
    float ux = cosf(a), uy = sinf(a), vx = -uy, vy = ux;
    float dist = 9.0f + 2.5f * sinf(an * 0.9f), wob = 3.0f * sinf(an * 0.9f + 1.0f);
    float cx = tx + vx * dist + ux * wob, cy = ty + vy * dist + uy * wob;
    int k, r0, g0, b0, np = st > 0 ? 10 : 6;
    chalkCol(st, 0, &r0, &g0, &b0); cubeQuad(cx, cy, ux, uy, vx, vy, 6.5f, 2.0f, COL(r0, g0, b0));
    chalkCol(st, 1, &r0, &g0, &b0); cubeQuad(cx, cy, ux, uy, vx, vy, 6.5f, 0.0f, COL(r0, g0, b0));
    chalkCol(st, 2, &r0, &g0, &b0); cubeQuad(cx, cy, ux, uy, vx, vy, 4.0f, 0.0f, COL(r0, g0, b0));
    chalkCol(st, 3, &r0, &g0, &b0);
    for (k = 0; k < np; k++) {
        float age = fmodf(an * 0.8f + k * 7.0f, 24.0f);
        disc(tx + sinf(k * 5.1f) * (st > 0 ? 9.0f : 6.0f), ty - age * 0.8f, 1.4f + age * 0.08f, CA(r0, g0, b0, (int)(0x50 * (1.0f - age / 24.0f))));
    }
    if (st >= 3)                                         /* dourado, roxo e arco-iris: faiscas */
        for (k = 0; k < 4; k++) {
            float age = fmodf(an * 1.1f + k * 6.0f, 24.0f), f = 1.0f - age / 24.0f;
            star4(tx + sinf(k * 3.7f) * 9.0f, ty - 2.0f - age * 0.9f, 2.6f * f, CA(255, 255, 230, (int)(0xa0 * f)));
        }
}

/* ---- rastro colorido atras da bola ---- */
static void trailDraw(int st, float x, float y, float vx, float vy)
{
    float sp = sqrtf(vx * vx + vy * vy), ux, uy, len;
    int q;
    if (st <= 0 || sp < 35.0f) return;
    ux = vx / sp; uy = vy / sp; len = sp * 0.11f; if (len > 30.0f) len = 30.0f;
    for (q = 8; q >= 1; q--) {
        float d = len * q / 6.0f, rr = BALL_R * (0.95f - 0.09f * q);
        int al = (int)(0x50 * (1.0f - q / 9.0f)), rc, gc, bc;
        if (st == 1)      { rc = 255; gc = 210 - q * 22; bc = 30; }
        else if (st == 2) { rc = 150 + q * 5; gc = 225; bc = 255; }
        else if (st == 3) { rc = 80; gc = 255; bc = 120 + q * 4; }
        else if (st == 5) { rc = 150 + q * 7; gc = 70 + q * 4; bc = 240; }
        else if (st == 6) { rc = 255; gc = 235 - q * 12; bc = 60 + q * 6; }
        else if (st == 7) { rc = 255; gc = 90 + q * 6; bc = 190; }
        else if (st == 8) { rc = 190 - q * 8; gc = 8; bc = 18; }
        else if (st == 9) hue3(0.62f + 0.14f * sinf(menuT * 0.05f + q * 0.7f), &rc, &gc, &bc);
        else              hue3(menuT * 0.03f + q * 0.07f, &rc, &gc, &bc);
        discN(x - ux * d, y - uy * d, rr, CA(rc, gc, bc, al), 10);
    }
}

/* ---- particulas dos efeitos de cacapa ---- */
static unsigned pfSeed = 12345u;
static int pfRnd(void) { pfSeed = pfSeed * 1664525u + 1013904223u; return (int)((pfSeed >> 16) & 0x7fff); }
static float pfF(void) { return pfRnd() / 32767.0f; }
static Pfx *pfNew(void)
{
    int i;
    for (i = 0; i < NPF; i++) if (pf[i].life <= 0) return &pf[i];
    return NULL;
}

static void pfxBurst(int kind, float x, float y)
{
    int i, n;
    Pfx *p;
    if (kind <= 0) return;
    SFX(SFX_FX, 45);                                  /* efeito da cacapa: cintilar (tambem toca na previa da loja) */
    {   static const int NN[13] = { 0, 30, 24, 12, 16, 14, 22, 14, 16, 30, 26, 24, 22 };
        n = NN[kind < 13 ? kind : 3];
    }
    for (i = 0; i < n; i++) {
        float a = pfF() * 6.2831853f, sp;
        p = pfNew(); if (!p) return;
        p->x = x; p->y = y; p->kind = kind; p->c = pfRnd() % 1000;
        if (kind >= 4) {                                 /* efeitos novos: tipo interno = 10 + item (14 a 20) */
            p->kind = 10 + kind;
            switch (kind) {
            case 4:  sp = 30.0f + pfF() * 90.0f; p->vx = cosf(a) * sp; p->vy = sinf(a) * sp; p->life = p->max = 36 + pfRnd() % 20; break;            /* ESTRELAS */
            case 5:  p->vx = (pfF() - 0.5f) * 40.0f; p->vy = -30.0f - pfF() * 50.0f; p->life = p->max = 40 + pfRnd() % 25; break;                  /* CORACOES */
            case 6:  sp = 40.0f + pfF() * 80.0f; p->vx = cosf(a) * sp; p->vy = sinf(a) * sp - 20.0f; p->life = p->max = 28 + pfRnd() % 20; break;   /* GELO */
            case 7:  p->vx = (pfF() - 0.5f) * 90.0f; p->vy = -90.0f - pfF() * 80.0f; p->life = p->max = 46 + pfRnd() % 20; break;                   /* MOEDAS */
            case 8:  p->x = x + (pfF() - 0.5f) * 16.0f; p->vx = (pfF() - 0.5f) * 30.0f; p->vy = -20.0f - pfF() * 30.0f; p->life = p->max = 46 + pfRnd() % 24; break;   /* BOLHAS */
            case 9:  sp = 60.0f + pfF() * 100.0f; p->vx = cosf(a) * sp; p->vy = sinf(a) * sp; p->life = p->max = 28 + pfRnd() % 14; break;          /* FOGOS */
            case 11: p->x = x + (pfF() - 0.5f) * 30.0f; p->y = y - 20.0f - pfF() * 12.0f; p->vx = (pfF() - 0.5f) * 20.0f; p->vy = 12.0f + pfF() * 22.0f; p->life = p->max = 50 + pfRnd() % 25; break;   /* NEVE */
            case 12: sp = 40.0f + pfF() * 110.0f; p->vx = cosf(a) * sp; p->vy = sinf(a) * sp - 30.0f; p->life = p->max = 26 + pfRnd() % 18; break;   /* SANGUE */
            default: sp = 20.0f + pfF() * 70.0f; p->vx = cosf(a) * sp; p->vy = sinf(a) * sp; p->life = p->max = 36 + pfRnd() % 20; break;          /* MAGIA */
            }
        }
        else if (kind == 1)      { sp = 40.0f + pfF() * 110.0f; p->vx = cosf(a) * sp; p->vy = sinf(a) * sp - 30.0f; p->life = p->max = 50 + pfRnd() % 30; }
        else if (kind == 2) { sp = 10.0f + pfF() * 50.0f;  p->vx = cosf(a) * sp; p->vy = -30.0f - pfF() * 70.0f; p->life = p->max = 28 + pfRnd() % 22; }
        else                { sp = 60.0f + pfF() * 120.0f; p->vx = cosf(a) * sp; p->vy = sinf(a) * sp; p->life = p->max = 14 + pfRnd() % 10; }
    }
    if (kind == 3) {                                     /* raio: um relampago caindo do alto */
        p = pfNew();
        if (p) { p->x = x; p->y = y; p->vx = p->vy = 0.0f; p->kind = 4; p->life = p->max = 16; p->c = pfRnd() % 1000; }
    }
    if (kind >= 2) {                                     /* clarao em anel */
        p = pfNew();
        if (p) { p->x = x; p->y = y; p->vx = p->vy = 0.0f; p->kind = 5; p->life = p->max = 12; p->c = kind; }
    }
}

static void pfxUpdate(void)
{
    int i;
    for (i = 0; i < NPF; i++) {
        Pfx *p = &pf[i];
        if (p->life <= 0) continue;
        p->life--;
        p->x += p->vx / 60.0f; p->y += p->vy / 60.0f;
        if (p->kind == 1) { p->vy += 2.0f; p->vx *= 0.985f; }
        else if (p->kind == 2) { p->vx *= 0.97f; p->vy -= 0.3f; }
        else if (p->kind == 14) { p->vx *= 0.97f; p->vy *= 0.97f; }                                     /* estrelas */
        else if (p->kind == 15) p->vx += sinf(p->life * 0.3f + p->c) * 0.6f;                            /* coracoes balancam */
        else if (p->kind == 16) { p->vy += 1.5f; p->vx *= 0.98f; }                                      /* gelo cai */
        else if (p->kind == 17) { p->vy += 5.0f; p->vx *= 0.99f; }                                      /* moedas caem */
        else if (p->kind == 19) { p->vy += 1.2f; p->vx *= 0.985f; }                                     /* fogos */
        else if (p->kind == 21) { p->vx += sinf(p->life * 0.25f + p->c) * 0.5f; }                        /* neve balanca */
        else if (p->kind == 22) { p->vy += 4.0f; p->vx *= 0.985f; }                                      /* sangue cai */
        else if (p->kind == 20) { float c0 = cosf(0.09f), s0 = sinf(0.09f), ox = p->vx; p->vx = ox * c0 - p->vy * s0; p->vy = ox * s0 + p->vy * c0; }   /* magia gira */
    }
}

static void pfxDraw(void)
{
    int i, q;
    for (i = 0; i < NPF; i++) {
        Pfx *p = &pf[i];
        float t;
        if (p->life <= 0) continue;
        t = (float)p->life / (float)p->max;
        if (p->kind == 1) {                              /* confete girando */
            float a = p->c + menuT * 0.2f, ux = cosf(a) * 3.2f, uy = sinf(a) * 3.2f, vx = -sinf(a) * 1.6f, vy = cosf(a) * 1.6f;
            quad(p->x - ux - vx, p->y - uy - vy, p->x + ux - vx, p->y + uy - vy, p->x + ux + vx, p->y + uy + vy, p->x - ux + vx, p->y - uy + vy,
                 hueCol(p->c * 0.0071f, t > 0.5f ? 0xa0 : (int)(0x140 * t)));
        } else if (p->kind == 2) {                       /* chama */
            disc(p->x, p->y, 2.0f + (1.0f - t) * 3.5f, CA(255, 60 + (int)(160 * t), 10, (int)(0x90 * t)));
        } else if (p->kind == 3) {                       /* fagulha do raio */
            line(p->x, p->y, p->x - p->vx * 0.05f, p->y - p->vy * 0.05f, CA(255, 255, 190, (int)(0xc0 * t)));
        } else if (p->kind == 4) {                       /* relampago em zigue-zague */
            float px = p->x, py = p->y - 130.0f;
            for (q = 0; q < 9; q++) {
                float ny = p->y - 130.0f + (q + 1) * (130.0f / 9.0f), nx = q == 8 ? p->x : p->x + sinf(p->c * 12.9898f + q * 78.233f) * 13.0f;
                beam(px, py, nx, ny, 5.0f, CA(120, 170, 255, (int)(0x50 * t)));
                beam(px, py, nx, ny, 1.8f, CA(255, 255, 255, (int)(0xd0 * t)));
                px = nx; py = ny;
            }
        } else if (p->kind >= 14) {                      /* efeitos novos da loja */
            int al = (int)(0xa0 * (t > 0.4f ? 1.0f : t / 0.4f));
            switch (p->kind) {
            case 14: star4(p->x, p->y, 2.0f + 3.5f * t, CA(255, 225 + (p->c & 15), 90, al)); break;                      /* estrela dourada */
            case 15: {                                                                                                    /* coracao */
                float hs = 2.2f + 0.8f * t;
                discN(p->x - hs * 0.5f, p->y - hs * 0.2f, hs * 0.55f, CA(255, 90, 150, al), 8);
                discN(p->x + hs * 0.5f, p->y - hs * 0.2f, hs * 0.55f, CA(255, 90, 150, al), 8);
                tri(p->x - hs, p->y, p->x + hs, p->y, p->x, p->y + hs * 1.3f, CA(255, 90, 150, al));
                break; }
            case 16: tri(p->x, p->y - 3.5f, p->x + 2.0f, p->y + 1.5f, p->x - 2.0f, p->y + 1.5f, CA(200, 235, 255, al)); break;   /* caco de gelo */
            case 17: discN(p->x, p->y, 3.4f, CA(150, 100, 10, al), 8); discN(p->x, p->y, 2.6f, CA(255, 210, 50, al), 8); discN(p->x - 0.8f, p->y - 0.8f, 0.9f, CA(255, 250, 200, al), 4); break;   /* moeda */
            case 18: ringN(p->x, p->y, 2.5f + (1.0f - t) * 2.5f, 1.0f, 10, CA(190, 230, 255, al)); discN(p->x - 1.0f, p->y - 1.0f, 0.7f, CA(255, 255, 255, al), 4); break;   /* bolha */
            case 19: line(p->x, p->y, p->x - p->vx * 0.06f, p->y - p->vy * 0.06f, hueCol(p->c * 0.0043f + menuT * 0.01f, al)); discN(p->x, p->y, 1.4f, CA(255, 255, 220, al), 6); break;   /* fogos de artificio */
            case 21: star4(p->x, p->y, 1.6f + 1.6f * t, CA(240, 250, 255, al)); break;                                    /* floco de neve */
            case 22: discN(p->x, p->y, 1.6f + 2.2f * t, CA(175, 10, 22, al), 8); break;                                  /* gota de sangue */
            default: discN(p->x, p->y, 3.0f * t + 1.0f, CA(150, 80, 230, al / 2), 8); star4(p->x, p->y, 1.8f + 2.0f * t, CA(215, 160, 255, al)); break;   /* magia */
            }
        } else {                                         /* anel de clarao */
            u64 rc;
            if (p->c == 2) rc = CA(255, 170, 40, (int)(0x90 * t));                 /* fogo */
            else if (p->c == 4 || p->c == 7) rc = CA(255, 220, 80, (int)(0x90 * t));    /* estrelas, moedas */
            else if (p->c == 5) rc = CA(255, 120, 170, (int)(0x90 * t));           /* coracoes */
            else if (p->c == 10) rc = CA(190, 120, 255, (int)(0x90 * t));          /* magia */
            else if (p->c == 12) rc = CA(190, 20, 30, (int)(0x90 * t));            /* sangue */
            else if (p->c == 9) rc = hueCol(menuT * 0.02f, (int)(0x90 * t));       /* fogos */
            else rc = CA(170, 210, 255, (int)(0x90 * t));                          /* raio, gelo, bolhas */
            ringN(p->x, p->y, 4.0f + (1.0f - t) * 26.0f, 2.0f, 20, rc);
        }
    }
}

/* ---- moldura do painel do jogador ---- */
static void frameP(float x1, float y1, float x2, float y2, float u, float *px, float *py)   /* ponto 'u' (0 a 1) ao longo do contorno do retangulo */
{
    float w = x2 - x1, h = y2 - y1, per = 2.0f * (w + h), d;
    u -= floorf(u); d = u * per;
    if (d < w)               { *px = x1 + d;               *py = y1; }
    else if (d < w + h)      { *px = x2;                   *py = y1 + (d - w); }
    else if (d < 2 * w + h)  { *px = x2 - (d - w - h);     *py = y2; }
    else                     { *px = x1;                   *py = y2 - (d - 2 * w - h); }
}

static void shHeart(float x, float y, float s, u64 c)
{
    discN(x - s * 0.5f, y - s * 0.2f, s * 0.55f, c, 8);
    discN(x + s * 0.5f, y - s * 0.2f, s * 0.55f, c, 8);
    tri(x - s, y, x + s, y, x, y + s * 1.3f, c);
}

static void shopFrameDraw(int st, float x1, float y1, float x2, float y2)
{
    float pul = 0.5f + 0.5f * sinf(menuT * 0.15f);
    int k;
    if (st <= 0) return;
    if (st >= 6) {                                       /* molduras novas (itens 6 a 14) */
        float px, py;
        switch (st) {
        case 6: case 7: {                                /* ROSA NEON / VERDE NEON */
            int r = st == 6 ? 255 : 60, g = st == 6 ? 70 : 255, b = st == 6 ? 200 : 110;
            frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 2.0f, CA(r, g, b, 0x70 + (int)(0x50 * pul)));
            frameR(x1 - 4, y1 - 4, x2 + 4, y2 + 4, 1.0f, CA((r + 255) / 2, (g + 255) / 2, (b + 255) / 2, 0x30 + (int)(0x30 * pul)));
            break; }
        case 8:                                          /* ROXA: faiscas magicas correndo */
            frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 2.0f, CA(170, 90, 255, 0x90 + (int)(0x40 * pul)));
            for (k = 0; k < 4; k++) {
                frameP(x1 - 2, y1 - 2, x2 + 2, y2 + 2, menuT * 0.006f + k * 0.25f, &px, &py);
                star4(px, py, 3.0f + 1.5f * pul, CA(225, 190, 255, 0xc0));
            }
            break;
        case 9:                                          /* NATAL: pisca-pisca vermelho, verde e branco */
            frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 2.0f, CA(190, 30, 40, 0xc0));
            for (k = 0; k < 18; k++) {
                int ph = (k + menuT / 18) % 3, on = ((menuT / 9 + k) & 3) != 0;
                frameP(x1 - 2, y1 - 2, x2 + 2, y2 + 2, k / 18.0f, &px, &py);
                discN(px, py, 2.4f, ph == 0 ? CA(255, 70, 70, on ? 0xe0 : 0x50) : (ph == 1 ? CA(80, 240, 110, on ? 0xe0 : 0x50) : CA(255, 255, 230, on ? 0xe0 : 0x50)), 8);
            }
            break;
        case 10:                                         /* CORACOES: coracoes pulsando nos cantos */
            frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 2.0f, CA(255, 110, 170, 0xb0));
            shHeart(x1 - 2, y1 - 3, 3.0f + 1.2f * pul, CA(255, 90, 150, 0xe0)); shHeart(x2 + 2, y1 - 3, 3.0f + 1.2f * (1.0f - pul), CA(255, 90, 150, 0xe0));
            shHeart(x1 - 2, y2 + 1, 3.0f + 1.2f * (1.0f - pul), CA(255, 90, 150, 0xe0)); shHeart(x2 + 2, y2 + 1, 3.0f + 1.2f * pul, CA(255, 90, 150, 0xe0));
            break;
        case 11:                                         /* ESTRELAS: estrelinhas piscando */
            frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 1.5f, CA(255, 215, 90, 0xa0));
            for (k = 0; k < 8; k++) {
                float tw2 = 0.5f + 0.5f * sinf(menuT * 0.12f + k * 1.9f);
                frameP(x1 - 2, y1 - 2, x2 + 2, y2 + 2, (k + 0.5f) / 8.0f, &px, &py);
                star4(px, py, 1.5f + 3.0f * tw2, CA(255, 245, 170, 0x70 + (int)(0x60 * tw2)));
            }
            break;
        case 12:                                         /* ELETRICA: raios no topo e na base */
            frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 1.5f, CA(90, 160, 255, 0x90));
            for (k = 0; k < 14; k++) {
                float xa = x1 + (x2 - x1) * k / 14.0f, xb = x1 + (x2 - x1) * (k + 1) / 14.0f;
                float ja = (float)(((k * 37 + menuT / 3 * 13) % 7) - 3) * 0.9f, jb = (float)((((k + 1) * 37 + menuT / 3 * 13) % 7) - 3) * 0.9f;
                line(xa, y1 - 3 + ja, xb, y1 - 3 + jb, CA(255, 255, 170, 0xb0));
                line(xa, y2 + 3 - jb, xb, y2 + 3 - ja, CA(255, 255, 170, 0xb0));
            }
            break;
        case 13:                                         /* SANGUE: pingos escorrendo */
            frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 2.0f, CA(150, 10, 20, 0xd0));
            for (k = 0; k < 9; k++) {
                float fx = x1 + (x2 - x1) * (k + 0.5f) / 9.0f, ln = 3.0f + 6.0f * (0.5f + 0.5f * sinf(menuT * 0.05f + k * 2.1f));
                rect(fx - 1.2f, y2, fx + 1.2f, y2 + ln, CA(175, 10, 22, 0xd0));
                discN(fx, y2 + ln, 2.0f, CA(175, 10, 22, 0xd0), 8);
            }
            break;
        case 15: case 16: {                              /* LARANJA NEON / CIANO NEON */
            int r = st == 15 ? 255 : 40, g = st == 15 ? 140 : 235, b = st == 15 ? 30 : 255;
            frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 2.0f, CA(r, g, b, 0x70 + (int)(0x50 * pul)));
            frameR(x1 - 4, y1 - 4, x2 + 4, y2 + 4, 1.0f, CA((r + 255) / 2, (g + 255) / 2, (b + 255) / 2, 0x30 + (int)(0x30 * pul)));
            break; }
        case 17:                                         /* DIAMANTE: borda azul-gelo com brilhos cintilando */
            frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 2.0f, CA(170, 225, 255, 0xc0));
            frameR(x1, y1, x2, y2, 1.0f, CA(255, 255, 255, 0x50));
            for (k = 0; k < 6; k++) {
                float tw2 = 0.5f + 0.5f * sinf(menuT * 0.14f + k * 1.7f);
                frameP(x1 - 2, y1 - 2, x2 + 2, y2 + 2, menuT * 0.004f + k / 6.0f, &px, &py);
                star4(px, py, 2.0f + 3.5f * tw2, CA(235, 250, 255, 0x80 + (int)(0x60 * tw2)));
            }
            break;
        case 19:                                         /* CAMPEAO: ouro duplo, brilho correndo e estrelas nos cantos */
            frameR(x1 - 3, y1 - 3, x2 + 3, y2 + 3, 2.0f, COL(255,205,60));
            frameR(x1 - 1, y1 - 1, x2 + 1, y2 + 1, 1.0f, CA(255, 245, 170, 0x70 + (int)(0x50 * pul)));
            star4(x1 - 3, y1 - 3, 4.0f + 2.0f * pul, CA(255, 250, 190, 0xe0)); star4(x2 + 3, y1 - 3, 4.0f + 2.0f * (1.0f - pul), CA(255, 250, 190, 0xe0));
            star4(x1 - 3, y2 + 3, 4.0f + 2.0f * (1.0f - pul), CA(255, 250, 190, 0xe0)); star4(x2 + 3, y2 + 3, 4.0f + 2.0f * pul, CA(255, 250, 190, 0xe0));
            for (k = 0; k < 2; k++) {
                frameP(x1 - 3, y1 - 3, x2 + 3, y2 + 3, menuT * 0.007f + k * 0.5f, &px, &py);
                star4(px, py, 3.5f, CA(255, 255, 255, 0xe0));
            }
            break;
        case 18:                                         /* VENENO: pingos verdes escorrendo */
            frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 2.0f, CA(40, 150, 30, 0xd0));
            for (k = 0; k < 9; k++) {
                float fx = x1 + (x2 - x1) * (k + 0.5f) / 9.0f, ln = 3.0f + 6.0f * (0.5f + 0.5f * sinf(menuT * 0.05f + k * 2.1f));
                rect(fx - 1.2f, y2, fx + 1.2f, y2 + ln, CA(110, 255, 60, 0xd0));
                discN(fx, y2 + ln, 2.0f, CA(110, 255, 60, 0xd0), 8);
            }
            break;
        default:                                         /* 14 PRATA: metal com brilho correndo */
            frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 2.0f, CA(200, 205, 222, 0xc0));
            frameR(x1, y1, x2, y2, 1.0f, CA(255, 255, 255, 0x50));
            frameP(x1 - 2, y1 - 2, x2 + 2, y2 + 2, menuT * 0.008f, &px, &py);
            star4(px, py, 4.5f, CA(255, 255, 255, 0xe0));
            frameP(x1 - 2, y1 - 2, x2 + 2, y2 + 2, menuT * 0.008f + 0.5f, &px, &py);
            star4(px, py, 3.5f, CA(255, 255, 255, 0xb0));
            break;
        }
        return;
    }
    if (st == 1) {                                       /* DOURADA */
        frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 2.0f, COL(255,205,60));
        frameR(x1, y1, x2, y2, 1.0f, CA(255, 240, 150, 0x90));
        discN(x1 - 2, y1 - 2, 3.0f, COL(255,235,120), 8); discN(x2 + 2, y1 - 2, 3.0f, COL(255,235,120), 8);
        discN(x1 - 2, y2 + 2, 3.0f, COL(255,235,120), 8); discN(x2 + 2, y2 + 2, 3.0f, COL(255,235,120), 8);
    } else if (st == 2) {                                /* NEON AZUL */
        frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 2.0f, CA(60, 200, 255, 0x70 + (int)(0x50 * pul)));
        frameR(x1 - 4, y1 - 4, x2 + 4, y2 + 4, 1.0f, CA(120, 230, 255, 0x30 + (int)(0x30 * pul)));
    } else if (st == 3) {                                /* FOGO */
        frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 2.0f, CA(255, 110 + (int)(80 * pul), 20, 0xb0));
        for (k = 0; k < 10; k++) {
            float fx = x1 + (x2 - x1) * (k + 0.5f) / 10.0f, fh = 5.0f + 4.0f * sinf(menuT * 0.3f + k * 1.7f);
            tri(fx - 4.0f, y1 - 2.0f, fx + 4.0f, y1 - 2.0f, fx, y1 - 2.0f - fh, CA(255, 150 + (int)(70 * pul), 30, 0xa0));
        }
    } else if (st == 4) {                                /* GELO */
        frameR(x1 - 2, y1 - 2, x2 + 2, y2 + 2, 2.0f, CA(170, 225, 255, 0xb0));
        for (k = 0; k < 10; k++) {
            float fx = x1 + (x2 - x1) * (k + 0.5f) / 10.0f;
            tri(fx - 3.0f, y2 + 2.0f, fx + 3.0f, y2 + 2.0f, fx, y2 + 6.0f + (k % 3) * 2.0f, CA(220, 245, 255, 0xb0));
        }
    } else {                                             /* ARCO-IRIS */
        for (k = 0; k < 12; k++) {
            float xa = x1 + (x2 - x1) * k / 12.0f, xb = x1 + (x2 - x1) * (k + 1) / 12.0f;
            rect(xa, y1 - 3, xb, y1 - 1, hueCol(menuT * 0.01f + k / 12.0f, 0xc0));
            rect(xa, y2 + 1, xb, y2 + 3, hueCol(menuT * 0.01f + 0.5f + k / 12.0f, 0xc0));
        }
        for (k = 0; k < 5; k++) {
            float ya = y1 + (y2 - y1) * k / 5.0f, yb = y1 + (y2 - y1) * (k + 1) / 5.0f;
            rect(x1 - 3, ya, x1 - 1, yb, hueCol(menuT * 0.01f + 0.25f + k / 5.0f, 0xc0));
            rect(x2 + 1, ya, x2 + 3, yb, hueCol(menuT * 0.01f + 0.75f + k / 5.0f, 0xc0));
        }
    }
}

/* ---- tela da loja ---- */
static int shCat, shSel, shNote, shTop;               /* shTop: primeiro item visivel da lista (rolagem) */
#define SH_VIS 6                                            /* itens visiveis de uma vez no painel */
static char shNoteTxt[40];
static const int SH_PREV[4] = { 1, 5, 9, 12 };

static void shopNote(const char *t) { strncpy(shNoteTxt, t, 39); shNoteTxt[39] = 0; shNote = 110; }

/* mostra no atlas o estilo de bola que esta sob o cursor (so as 4 bolas da amostra) */
static void shopPrevBalls(int style)
{
    int k, i;
    if (!useTex) return;
    skinDefaults();
    for (i = 1; i <= 8; i++) memcpy(BC[i], THEME[0][i - 1], 3);
    skinStyleEff = style;
    for (k = 0; k < 4; k++) renderSkin(SH_PREV[k], (SH_PREV[k] % 4) * SKW, (SH_PREV[k] / 4) * SKH);
    gsKit_texture_upload(g, &ballTex);
#if GFX_MIP
    if (useTex2) { for (i = 0; i < 4; i++) skinMip(SH_PREV[i]); gsKit_texture_upload(g, &ballTex2); }
#endif
    skinKey = -1;
}

static void shopHover(void)
{
    if (shCat == SC_BOLA) shopPrevBalls(shSel);
    else if (shCat == SC_CACAPA) pfxBurst(shSel, 480.0f, 225.0f);
}

static void shopFixTop(void)                       /* mantem o item escolhido dentro da janela de 6 itens */
{
    int n = SH_N[shCat];
    if (shSel < shTop) shTop = shSel;
    if (shSel > shTop + SH_VIS - 1) shTop = shSel - SH_VIS + 1;
    if (shTop > n - SH_VIS) shTop = n - SH_VIS;
    if (shTop < 0) shTop = 0;
}

static void shopOpen(void)
{
    state = S_SHOP; shCat = 0; shSel = shEq[0]; shNote = 0; shTop = 0; shopFixTop();
}

static void shopClose(void)
{
    ballStyle = shEq[SC_BOLA];
    skinKey = -1; skinStyleEff = ballStyle;
    if (useTex) setSkins(0);
    state = S_MENU;
}

static void shopInput(u32 pr)
{
    int oc = shCat, os = shSel, n;
    if (cheatInf) shCoins = 999999;
    if (pScr == 2) { rareInput(pr); return; }
    if (pr & PAD_SQUARE) { pScr = 2; rareSel = 0; return; }
    if (pr & (PAD_LEFT | PAD_L1))  { shCat = (shCat + SH_CATS - 1) % SH_CATS; shSel = shEq[shCat]; }
    if (pr & (PAD_RIGHT | PAD_R1)) { shCat = (shCat + 1) % SH_CATS; shSel = shEq[shCat]; }
    n = SH_N[shCat];
    if (pr & PAD_UP)   shSel = (shSel + n - 1) % n;
    if (pr & PAD_DOWN) shSel = (shSel + 1) % n;
    if (pr & PAD_CROSS) {
        const ShopItem *it = &SH_IT[shCat][shSel];
        if ((shOwn[shCat] >> shSel) & 1) {
            shEq[shCat] = shSel; ballStyle = shEq[SC_BOLA]; shopSave(); shopNote("EQUIPADO!");
        } else if (it->price < 0) {
            shopNote("SO LIBERA AO GANHAR UM TORNEIO");
        } else if (shCoins >= it->price) {
            shCoins -= it->price; shOwn[shCat] |= (int)(1u << shSel); shEq[shCat] = shSel; ballStyle = shEq[SC_BOLA];
            shopSave(); shopNote("COMPRADO E EQUIPADO!");
        } else shopNote("MOEDAS INSUFICIENTES");
    }
    if (pr & (PAD_CIRCLE | PAD_START)) { shopClose(); return; }
    if (shCat != oc) shTop = 0;
    shopFixTop();
    if (shCat != oc || shSel != os) shopHover();
}

static void drawShopScreen(void)
{
    if (pScr == 2) { rareDraw(); return; }
    static const int fk[5] = { 6, 7, 0, 1, 3 };
    static const char *const fl[5] = { "ITEM", "ABA", "USAR", "VOLTAR", "PERSONAGEM" };
    char buf[48];
    int i, n = SH_N[shCat];
    float pul = 0.5f + 0.5f * sinf(menuT * 0.12f);
    const ShopItem *cur_it = &SH_IT[shCat][shSel];

    uiTitle("LOJA");
    sprintf(buf, "%d", shCoins);
    cham(521.5f, 40.5f, 612.5f, 66.5f, 7.0f, CA(255, 205, 60, 0x90));                  /* pilula das moedas */
    cham(523, 42, 611, 65, 6.0f, COL(30, 16, 56));
    discN(538, 54, 8.0f, COL(255,205,60), 12); discN(538, 54, 5.5f, COL(210,150,20), 10);
    text(552, 46, 0.4f, COL(255,235,120), buf);
#if USE_MEMCARD
    if (shSaveFail) text(36, 46, 0.28f, COL(255,170,120), "SEM MEMORY CARD 1: O PROGRESSO NAO SERA SALVO");
    else
#endif
    text(36, 46, 0.3f, COL(150,160,178), "MOEDAS GANHAS NAS PARTIDAS");

    for (i = 0; i < SH_CATS; i++) {                      /* abas */
        float x1 = 36.0f + i * 94.0f, x2 = x1 + 90.0f;
        int sel = (i == shCat);
        static const unsigned char TC[6][6] = {            /* cor do topo e da base de cada aba */
            {92,206,60, 40,140,34}, {150,84,226, 84,44,160}, {40,196,196, 18,120,134},
            {255,176,40, 222,108,12}, {112,126,150, 62,72,94}, {74,104,200, 40,62,142} };
        const unsigned char *tc = TC[i % 6];
        float ty1 = sel ? 66.0f : 70.0f, ty2 = sel ? 95.0f : 92.0f;
        cham(x1 - 1.5f, ty1 - 1.5f, x2 + 1.5f, ty2 + 1.5f, 5.0f, sel ? COL(255,236,120) : COL(14,12,30));
        cham(x1, ty1, x2, ty2, 4.0f, COL(tc[3], tc[4], tc[5]));
        rect(x1 + 4, ty1, x2 - 4, ty1 + (ty2 - ty1) * 0.5f, COL(tc[0], tc[1], tc[2]));
        rect(x1 + 4, ty1, x2 - 4, ty1 + 2, CA(255, 255, 255, 0x30));
        if (!sel) cham(x1, ty1, x2, ty2, 4.0f, CA(0, 0, 10, 0x40));
        text(x1 + 46.0f - tw(0.3f, SH_CATN[i]) * 0.5f, ty1 + 6, 0.3f, CA(0, 0, 0, 0x70), SH_CATN[i]);
        text(x1 + 45.0f - tw(0.3f, SH_CATN[i]) * 0.5f, ty1 + 5, 0.3f, COL(255,255,255), SH_CATN[i]);
    }

    panel(36, 104, 340, 352);
    if (shTop > 0) tri(183, 111, 193, 111, 188, 105, COL(255, 215 + (int)(30 * pul), 70));                 /* ha mais itens acima */
    if (shTop + SH_VIS < n) tri(183, 345, 193, 345, 188, 351, COL(255, 215 + (int)(30 * pul), 70));        /* ha mais itens abaixo */
    for (i = shTop; i < n && i < shTop + SH_VIS; i++) {
        float y = 114.0f + (i - shTop) * 38.0f;
        int sel = (i == shSel), own = (shOwn[shCat] >> i) & 1, eq = (shEq[shCat] == i);
        const ShopItem *it = &SH_IT[shCat][i];
        if (sel) selBar(40, 336, y + 2, 24);
        hudText(66, y + 6, 0.4f, sel ? COL(255,240,150) : COL(180,190,200), it->name, 160.0f);
        if (eq) text(330 - tw(0.28f, "EQUIPADO"), y + 8, 0.28f, COL(110,255,140), "EQUIPADO");
        else if (own) text(330 - tw(0.28f, "COMPRADO"), y + 8, 0.28f, COL(150,200,255), "COMPRADO");
        else if (it->price < 0) text(330 - tw(0.3f, "TORNEIO"), y + 8, 0.3f, COL(255,170,60), "TORNEIO");
        else {
            sprintf(buf, "%d $", it->price);
            text(330 - tw(0.34f, buf), y + 7, 0.34f, shCoins >= it->price ? COL(255,225,100) : COL(255,120,110), buf);
        }
    }

    panel(356, 104, 604, 352);
    textC(112, 0.4f, COL(255,215 + (int)(30 * pul),70), cur_it->name);
    rect(376, 134, 584, 135, CA(255, 205, 60, 0x50));
    switch (shCat) {
    case SC_GIZ: {
        float tx = 530.0f, ty = 222.0f;
        rect(tx - 150, ty - 3, tx - 4, ty + 3, COL(205,165,105));
        rect(tx - 4, ty - 3, tx, ty + 3, COL(90,150,255));
        chalkFxAt(tx, ty, 0.0f, menuT, shSel);
        break; }
    case SC_BOLA: {
        int k;
        for (k = 0; k < 4; k++) {
            float a = menuT * 0.03f + k * 0.9f, c = cosf(a), sn = sinf(a), *M = ballM[SH_PREV[k]];
            M[0] = c; M[1] = 0; M[2] = sn; M[3] = 0; M[4] = 1; M[5] = 0; M[6] = -sn; M[7] = 0; M[8] = c;
            drawBallAt(SH_PREV[k], 392.0f + k * 48.0f, 220.0f, 19.0f);
        }
        break; }
    case SC_RASTRO: {
        float x = 390.0f + fmodf(menuT * 1.6f, 180.0f);
        trailDraw(shSel, x, 222.0f, 160.0f, 0.0f);
        drawBallAt(8, x, 222.0f, BALL_R + 3.0f);
        break; }
    case SC_CACAPA:
        discN(480, 225, 28.0f, COL(8,8,12), 20); ringN(480, 225, 30.0f, 4.0f, 24, COL(110,70,40));
        if (shSel == 0) textC(300, 0.3f, COL(150,160,178), "SEM EFEITO ESPECIAL");
        else if (menuT % 100 == 0) pfxBurst(shSel, 480.0f, 225.0f);
        break;
    default: {
        float x1 = 392.0f, y1 = 176.0f, x2 = 568.0f, y2 = 236.0f;
        hbox(x1, y1, x2, y2, CA(255, 205, 70, 0x78), CA(38, 32, 12, 0x74));
        text(x1 + 12, y1 + 8, 0.42f, COL(255,235,110), "JOGADOR 1");
        if (shCat == SC_TITULO) {
            if (shSel > 0) hudText(x1 + 12, y1 + 32, 0.3f, COL(255,215,70), cur_it->name, x2 - x1 - 24.0f);
            else text(x1 + 12, y1 + 32, 0.3f, COL(130,138,155), "(SEM TITULO)");
        } else shopFrameDraw(shSel, x1, y1, x2, y2);
        break; }
    }
    pfxDraw();
    textC(366, 0.32f, COL(150,220,255), cur_it->desc);
    if (shNote > 0) { shNote--; textC(386, 0.4f, COL(255,230,60), shNoteTxt); }
    uiFoot(5, fk, fl);
}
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
    gradV(0, 0, 640, 46, CA(8, 10, 24, 0x90), CA(26, 14, 44, 0x90));
    rect(0, 0, 640, 2, CA(255, 255, 255, 0x12));
    rect(0, 46, 640, 48, CA(255, 140, 30, 0x90));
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
        {112, 126, 150, 62, 72, 94},                   /* 5 opcoes: cinza-azulado */
        {240, 90, 160, 168, 36, 100},                  /* 6 personagem: rosa */
        {236, 70, 80, 142, 26, 64},                    /* 7 SINUCA RUN: vermelho carmim */
        {250, 205, 40, 30, 130, 60} };                 /* 8 LIGA: amarelo e verde */
    static const char *L1[9] = { "MODO", "JOGAR", "JOGAR", "PLAYER", "LOJA", "OPCOES", "CRIAR", "SINUCA", "LIGA" };
    static const char *L2[9] = { "TREINO", "PARTIDA", "TORNEIO", "DE MUSICAS", "DE ITENS", "E CREDITOS", "PERSONAGEM", "RUN", "DOS 21" };
    const unsigned char *c = CARD_C[it];
    const float sk = 10.0f;
    float pul = 0.5f + 0.5f * sinf(menuT * 0.12f), cx = x + w * 0.5f, y1;
    if (sel) slant(x - 9, y - 9, x + w + 9, y + h + 9, sk, CA(255, 200, 60, 0x14 + (int)(0x14 * pul)));          /* aura do selecionado */
    slant(x + 3, y + 5, x + w + 3, y + h + 6, sk, CA(0, 0, 0, 0x38));                                           /* sombra */
    slant(x - 1.5f, y - 1.5f, x + w + 1.5f, y + h + 1.5f, sk, sel ? COL(255, 225, 90) : COL(c[3] / 2 + 24, c[4] / 2 + 24, c[5] / 2 + 34));   /* contorno */
    slantG(x, y, x + w, y + h, sk, COL(c[0], c[1], c[2]), COL(c[3], c[4], c[5]));                              /* corpo */
    slantSeg(x, x + w, y, h, sk, 0.0f, 0.22f, CA(255, 255, 255, sel ? 0x28 : 0x18));                           /* brilho no topo */
    if (it == 6) {                                                                                               /* icone: bonequinho */
        float ix = cx + sk * 0.7f;
        discN(ix, y + h * 0.24f, sel ? 11.0f : 10.0f, COL(255, 214, 70), 16);
        cham(ix - 15.0f, y + h * 0.35f, ix + 15.0f, y + h * 0.50f, 7.0f, COL(255, 214, 70));
    } else menuIcon(it, cx + sk * 0.68f, y + h * 0.32f, sel ? 1.5f : 1.3f, 1);
    y1 = y + h * 0.60f;
    slantSeg(x + 3, x + w - 3, y, h, sk, 0.56f, 0.93f, CA(0, 0, 0, 0x40));                                    /* faixa escura atras do texto */
    textCF(cx + sk * 0.38f + 1.5f, y1 + 2.0f, 0.36f, CA(0, 0, 0, 0x70), L1[it], w - 14.0f);
    textCF(cx + sk * 0.38f, y1, 0.36f, COL(255, 255, 255), L1[it], w - 14.0f);
    textCF(cx + sk * 0.38f, y1 + 19.0f, 0.215f, COL(235, 245, 255), L2[it], w - 14.0f);
    if (!sel) slant(x, y, x + w, y + h, sk, CA(0, 0, 20, 0x2c));                                               /* os outros cartoes ficam mais escuros */
    else {
        float sw = fmodf(menuT * 1.5f, 160.0f) - 40.0f;                                                          /* brilho diagonal que corre no selecionado */
        if (sw > 0.0f && sw < h) slantSeg(x, x + w, y + sw, 6.0f, sk * 0.1f, 0.0f, 1.0f, CA(255, 255, 255, 0x24));
        tri(cx - 7.0f, y + h + 8.0f, cx + 7.0f, y + h + 8.0f, cx, y + h + 16.0f, COL(255, 225, 90));            /* seta para a caixa de informacoes */
    }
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
                                   "CORRIDA ROGUELIKE: 3 VIDAS, CARTAS E CHEFES CONTRA O RIVAL",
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
        slant(x0 - 62.0f, ty + 2.0f, x0 + tw(sc, tt) + 58.0f, ty + 40.0f, 18.0f, CA(200, 40, 36, 0x58));      /* faixa inclinada atras do logo */
        slant(x0 - 62.0f, ty + 38.0f, x0 + tw(sc, tt) + 58.0f, ty + 41.0f, 18.0f, CA(255, 190, 50, 0x80));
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
            { "CONTRA O RIVAL OU UM AMIGO", "6 MODOS DE JOGO", "18 PERSONAGENS, 28 MESAS" },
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
    if (duo) textCF(320.0f, 118.0f, 0.34f, COL(255,255,255), mode == 0 ? "TIME 1: JOGADOR 1+3   X   TIME 2: RIVAL 1+2" : "TIME 1: JOGADOR 1+3   X   TIME 2: JOGADOR 2+4", 450.0f);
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
        sprintf(buf, mode == 0 ? "CONTRA O RIVAL - %s" : "2 JOGADORES", LVL_NAME[botLevel]);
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
    initHudTex();                                  /* imagens das bolas do HUD */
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
            for (i = 0; i < 16; i++)
                if (fallT[i] > 0) {                                    /* bola caindo: continua girando, perdendo velocidade */
                    float ox = b[i].vx, oy = b[i].vy, kf = (float)fallT[i] / FALLN;
                    b[i].vx = fallVX[i] * kf * 0.6f; b[i].vy = fallVY[i] * kf * 0.6f;
                    spinBall(i, 1.0f / 60.0f);
                    b[i].vx = ox; b[i].vy = oy;
                }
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
