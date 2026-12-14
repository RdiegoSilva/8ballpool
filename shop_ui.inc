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

