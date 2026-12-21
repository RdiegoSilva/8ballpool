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
static void drawBackdropEx(int withBalls)
{
    int k, i, layer;
    (void)skyCol; (void)palmTree;                                    /* o cenario antigo (por do sol) deixou de ser usado */
    /* BAR DE SINUCA A NOITE: parede de madeira escura, neons, lampadas de mesa e luz quente sobre o feltro */
    for (k = 0; k < 68; k++) {                                       /* parede: degrade marrom-vinho bem escuro, mais clara perto da mesa */
        float u = k / 67.0f;
        rect(0, k * 4.0f, 640, k * 4.0f + 4.5f, COL(22 + (int)(34 * u), 12 + (int)(18 * u), 24 + (int)(8 * u)));
    }
    for (k = 0; k < 26; k++) {                                       /* tabuas de madeira na vertical */
        float x = k * 25.0f;
        rect(x, 0, x + 25.0f, 268, (k & 1) ? CA(70, 38, 30, 0x24) : CA(0, 0, 0, 0x1c));
        rect(x, 0, x + 1.5f, 268, CA(0, 0, 0, 0x40));
    }
    rect(0, 206, 640, 209, CA(150, 96, 52, 0x50));                   /* rodameio de madeira */
    rect(0, 209, 640, 212, CA(0, 0, 0, 0x50));
    for (layer = 0; layer < 2; layer++) {                            /* guirlandas de lampadas quentes nos cantos */
        float gx0 = layer ? 480.0f : 0.0f, gx1 = layer ? 640.0f : 160.0f;
        int nb = 7;
        for (i = 0; i < nb; i++) {
            float u = (i + 0.5f) / nb, bx = gx0 + (gx1 - gx0) * u, by = 82.0f + 7.0f * sinf(u * 3.14159f * 2.0f) + 8.0f * (1.0f - fabsf(2.0f * u - 1.0f));
            float tw0 = 0.5f + 0.5f * sinf(menuT * 0.07f + i * 1.7f + layer * 2.0f);
            beam(bx, by - 8.0f, bx, by - 3.0f, 1.0f, CA(20, 14, 16, 0xa0));
            discN(bx, by, 9.0f, CA(255, 190, 80, 0x0c + (int)(0x08 * tw0)), 12);
            discN(bx, by, 3.0f, COL(255, 214 + (int)(30 * tw0), 120), 8);
        }
    }
    {                                                                /* neon rosa SINUCA (esq) e neon ciano BAR (dir) */
        static const char *NA = "SINUCA", *NB = "BAR";
        float sa = 0.62f, sb = 0.95f, xa = 60.0f, ya = 100.0f, xb = 640.0f - 60.0f - tw(sb, NB), yb = 96.0f;
        int off = (menuT / 41) % 13 == 0;                            /* o neon da direita pisca de vez em quando */
        u64 pk = COL(255, 90, 190), pkg = CA(255, 60, 170, 0x22), cy = off ? COL(70, 140, 150) : COL(90, 245, 255), cyg = off ? CA(0, 0, 0, 0) : CA(60, 230, 255, 0x22);
        frameR(xa - 8, ya - 6, xa + tw(sa, NA) + 8, ya + 24, 4.0f, pkg);  frameR(xa - 8, ya - 6, xa + tw(sa, NA) + 8, ya + 24, 1.4f, pk);
        text(xa - 1.5f, ya - 1.5f, sa, pkg, NA); text(xa + 1.5f, ya + 1.5f, sa, pkg, NA);
        text(xa, ya, sa, COL(255, 170, 225), NA);
        frameR(xb - 8, yb - 6, xb + tw(sb, NB) + 8, yb + 32, 4.0f, cyg);  frameR(xb - 8, yb - 6, xb + tw(sb, NB) + 8, yb + 32, 1.4f, cy);
        text(xb - 1.5f, yb - 1.5f, sb, cyg, NB); text(xb + 1.5f, yb + 1.5f, sb, cyg, NB);
        text(xb, yb, sb, off ? COL(110, 170, 180) : COL(200, 255, 255), NB);
    }
    for (k = 0; k < 2; k++) {                                        /* lampadas de mesa penduradas, com cone de luz */
        float lx = k ? 622.0f : 18.0f;
        quad(lx - 12.0f, 112.0f, lx + 12.0f, 112.0f, lx + 96.0f, 268.0f, lx - 96.0f, 268.0f, CA(255, 225, 140, 0x0c));
        quad(lx - 8.0f, 112.0f, lx + 8.0f, 112.0f, lx + 52.0f, 268.0f, lx - 52.0f, 268.0f, CA(255, 235, 170, 0x0c));
        beam(lx, 70.0f, lx, 96.0f, 1.2f, COL(30, 24, 24));
        quad(lx - 6.0f, 96.0f, lx + 6.0f, 96.0f, lx + 20.0f, 114.0f, lx - 20.0f, 114.0f, COL(20, 96, 58));        /* cupula verde */
        rect(lx - 20.0f, 113.0f, lx + 20.0f, 116.0f, COL(214, 170, 70));                                          /* aro dourado */
        discN(lx, 117.0f, 5.0f, COL(255, 240, 190), 8);
    }
    rect(0, 244, 640, 270, CA(255, 170, 80, 0x10));                  /* luz quente na base da parede */
    /* mesa: borda de madeira com losangos e feltro azul-petroleo */
    rect(0, 268, 640, 281, COL(88, 44, 28));
    rect(0, 268, 640, 271, COL(168, 104, 56));
    rect(0, 279, 640, 281, CA(0, 0, 0, 0x50));
    for (i = 0; i < 8; i++) { float cx = 40.0f + i * 80.0f; quad(cx, 271, cx + 4, 274, cx, 277, cx - 4, 274, COL(235, 200, 110)); }
    for (k = 0; k < 11; k++) {
        float u = k / 10.0f, y = 281.0f + k * 16.0f;
#if GFX_ROUND
        float u2 = (k + 1) / 10.0f;
        gradV(0, y, 640, y + 16.5f, COL(16 - (int)(12 * u), 122 - (int)(76 * u), 70 - (int)(40 * u)), COL(16 - (int)(12 * u2), 122 - (int)(76 * u2), 70 - (int)(40 * u2)));
#else
        rect(0, y, 640, y + 17.0f, COL(16 - (int)(12 * u), 122 - (int)(76 * u), 70 - (int)(40 * u)));
#endif
    }
    for (k = 0; k < 2; k++) discN(320.0f, 370.0f, 300.0f - k * 90.0f, CA(255, 235, 150, 0x0a), 30);   /* luz sobre o feltro */
    for (k = 0; withBalls && k < NMB; k++) {                         /* bolas rolando na mesa */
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

static void panel(float x1, float y1, float x2, float y2)
{
    int k, n = 8;
    float c = 5.0f, mid = y2 - y1 - 2.0f * c;
    u64 gold = CA(255, 215, 80, 0x7c);
    cham(x1 - 4, y1 - 2, x2 + 6, y2 + 7, 6.0f, GS_SETREG_RGBAQ(0, 0, 0, 0x28, 0x00));          /* sombra */
    cham(x1 - 2.5f, y1 - 2.5f, x2 + 2.5f, y2 + 2.5f, 6.5f, CA(255, 205, 60, 0x88));            /* borda dourada */
    cham(x1 - 1.0f, y1 - 1.0f, x2 + 1.0f, y2 + 1.0f, 5.5f, COL(22, 12, 46));                   /* aro escuro */
    rect(x1 + c, y1, x2 - c, y1 + c, CA(52, 28, 100, 0x6c));                                   /* topo (arredondado) */
#if GFX_ROUND
    (void)k; (void)n; gradV(x1, y1 + c, x2, y2 - c, CA(52, 28, 104, 0x6c), CA(14, 12, 40, 0x6c));    /* miolo em degrade suave */
#else
    for (k = 0; k < n; k++)                                                                    /* miolo em degrade roxo -> azul-noite */
        rect(x1, y1 + c + mid * k / n, x2, y1 + c + mid * (k + 1) / n,
             CA(48 - k * 4, 26 - k, 96 - k * 6, 0x6c));
#endif
    rect(x1 + c, y2 - c, x2 - c, y2, CA(18, 14, 46, 0x6c));                                    /* base (arredondada) */
    rect(x1 + c, y1 + 1, x2 - c, y1 + 2, CA(255, 255, 255, 0x28));                             /* brilho */
    rect(x1 + 2, y1 + c, x2 - 2, y1 + c + mid * 0.18f, CA(200, 150, 255, 0x0e));
    frameR(x1 + 3, y1 + 3, x2 - 3, y2 - 3, 1.0f, CA(255, 215, 80, 0x22));                      /* filete interno */
    discN(x1 + 1, y1 + 1, 2.2f, gold, 6); discN(x2 - 1, y1 + 1, 2.2f, gold, 6);                /* pinos dourados */
    discN(x1 + 1, y2 - 1, 2.2f, gold, 6); discN(x2 - 1, y2 - 1, 2.2f, gold, 6);
}


/* ===== visual dos menus: titulo, rodape com botoes, pilulas e barras ===== */
static void uiTitle(const char *t)                    /* faixa do topo (roxo + dourado) com titulo */
{
    float sc = 0.62f, w = tw(sc, t) * 1.08f, x0 = 320.0f - w * 0.5f, sh = fmodf(menuT * 3.0f, 560.0f);
    u64 gd = COL(255, 205 + (int)(40 * sinf(menuT * 0.05f)), 60);
    int e;
#if GFX_ROUND
    gradV(0, 0, 640, 34, CA(84, 40, 148, 0x84), CA(30, 12, 64, 0x84));
#else
    rect(0, 0, 640, 17, CA(74, 34, 130, 0x84));
    rect(0, 17, 640, 34, CA(34, 14, 70, 0x84));
#endif
    rect(0, 0, 640, 2, CA(255, 255, 255, 0x18));
    rect(0, 34, 640, 36, CA(255, 205, 60, 0x70));
    rect(40.0f + sh, 34, 90.0f + sh, 36, CA(255, 255, 220, 0x70));        /* brilho que corre */
    text(x0 + 3, 10, sc, CA(0, 0, 0, 0x70), t);
    text(x0, 7, sc, gd, t);
    rect(x0 - 96, 15, x0 - 34, 17, CA(255, 205, 60, 0x60));
    rect(x0 + w + 34, 15, x0 + w + 96, 17, CA(255, 205, 60, 0x60));
    for (e = 0; e < 2; e++) {                                             /* bolas 8 nos lados do titulo */
        float ex = e ? x0 + w + 20.0f : x0 - 20.0f;
        discN(ex, 17, 9.0f, COL(12, 12, 18), 14);
        discN(ex - 2.5f, 13.5f, 2.2f, CA(255, 255, 255, 0x50), 6);
        discN(ex, 17, 4.4f, COL(245, 245, 245), 10);
    }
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
    rect(0, 424, 640, 448, CA(0, 0, 12, 0x58));
    rect(0, 424, 640, 425, CA(255, 205, 60, 0x44));
    for (i = 0; i < n; i++) {
        uiKey(x, 427, ks[i]);
        x += UIKW[ks[i]] + 6.0f;
        text(x, 430, 0.3f, COL(185,195,210), ls[i]);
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
