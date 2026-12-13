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

