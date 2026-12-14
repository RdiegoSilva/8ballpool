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

