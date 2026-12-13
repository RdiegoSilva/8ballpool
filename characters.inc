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

