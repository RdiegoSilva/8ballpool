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
    cham(x1, y1, x2, y2, c, CA(84, 40, 160, 0x1c));       /* verniz roxo (combina com os menus) */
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

/* HUD do topo (layout novo): faixa baixa de vidro com 3 blocos: [retrato | nome, grupo e bolas] [placar] [nome, grupo e bolas | retrato]
   quem joga tem borda dourada, brilho e filete na cor do jogador; o outro fica apagado */
static void hudText(float x, float y, float sc, u64 c, const char *t, float maxw);
/* painel inclinado de vidro escuro com filete dourado (moldura dupla); xl0/xr0 = bordas em cima, xl1/xr1 = embaixo */
static void hudSlab(float xl0, float xl1, float xr0, float xr1, float y1, float y2, u64 fill, u64 border)
{
    quad(xl0, y1, xr0, y1, xr1, y2, xl1, y2, fill);
    line(xl0, y1, xr0, y1, border); line(xl1, y2, xr1, y2, border);
    line(xl0, y1, xl1, y2, border); line(xr0, y1, xr1, y2, border);
    line(xl0 + 1, y1 + 1, xr0 - 1, y1 + 1, CA(255, 240, 170, 0x28));
}

static void drawPlayerPanel(int pl)
{
    float x1 = pl == 0 ? 6.0f : 388.0f, x2 = x1 + 246.0f, y1 = 5.0f, y2 = 53.0f;
    float ax1 = pl == 0 ? x1 + 4.0f : x2 - 44.0f, ax2 = ax1 + 40.0f, ay1 = y1 + 2.0f, ay2 = y2 - 2.0f, acx = (ax1 + ax2) * 0.5f;
    float c0 = pl == 0 ? ax2 + 8.0f : x1 + 8.0f, c1 = pl == 0 ? x2 - 8.0f : ax1 - 8.0f;
    int act = (pl == cur), k, slots = gmode == GM_BR ? 4 : (gmode == GM_PARIMPAR ? 7 : 8);
    const char *nm = pname(pl);
    const char *gn = gmode == GM_BR ? BRC_NAME[colSel[pl]] :
                     gmode == GM_PARIMPAR ? (grp[pl] == 0 ? "PARES" : "IMPARES") :
                     (grp[pl] < 0 ? (gmode == GM_RACE ? raceTxt(pl) : "MESA ABERTA") : (grp[pl] == 0 ? "LISAS" : "LISTRADAS"));
    u64 side = pl == 0 ? COL(80,140,225) : COL(225,90,92);
    float sp = (c1 - c0 - 18.0f) / (float)(slots - 1), bx0 = c0 + 9.0f, tx = c0;
    if (sp > 26.0f) sp = 26.0f;

    hudSlab(x1, pl == 0 ? x1 : x1 - 16.0f, x2, pl == 0 ? x2 + 16.0f : x2, y1, y2, act ? CA(30, 24, 8, 0xd0) : CA(6, 9, 18, 0xc4), act ? CA(255, 205, 70, 0xe0) : CA(170, 134, 56, 0x90));
    if (pl == 0) shopFrameDraw(shEq[SC_MOLDURA], x1, y1, x2, y2);          /* LOJA: moldura */
    if (act) rect(x1 + 4, y1 + 1, x2 - 4, y1 + 3, CA(255, 225, 120, 0x50));        /* brilho de quem joga */

    /* retrato quadrado, chanfrado, com luz e filete embaixo */
    {   /* moldura dourada (quem joga brilha mais; o outro fica com o ouro mais fosco) */
        u64 g0 = act ? COL(112,72,8) : COL(58,44,18), g1 = act ? COL(228,174,46) : COL(148,116,44), g2 = act ? COL(255,234,150) : COL(190,164,100);
        cham(ax1 - 2.5f, ay1 - 2.5f, ax2 + 2.5f, ay2 + 2.5f, 4.5f, g0);
        cham(ax1 - 2.0f, ay1 - 2.0f, ax2 + 2.0f, ay2 + 2.0f, 4.0f, g1);
        rect(ax1 + 1.0f, ay1 - 2.0f, ax2 - 1.0f, ay1 - 1.0f, g2);                 /* brilho no topo */
        rect(ax1 - 2.0f, ay1 + 3.0f, ax1 - 1.0f, ay2 - 3.0f, g2);                 /* e no lado esquerdo */
        cham(ax1 - 0.8f, ay1 - 0.8f, ax2 + 0.8f, ay2 + 0.8f, 3.0f, g0);          /* filete escuro por dentro */
        cham(ax1, ay1, ax2, ay2, 3.0f, pl == 0 ? COL(40,78,128) : COL(128,52,54));
        discN(ax1 - 1.6f, ay1 - 1.6f, 1.5f, g2, 6); discN(ax2 + 1.6f, ay1 - 1.6f, 1.5f, g2, 6);   /* pinos nos cantos */
        discN(ax1 - 1.6f, ay2 + 1.6f, 1.5f, g2, 6); discN(ax2 + 1.6f, ay2 + 1.6f, 1.5f, g2, 6);
    }
    discN(acx, ay1 + 16.0f, 16.0f, CA(255, 255, 255, 0x0c), 14);
    drawChar(charSel[pl], acx, ay1 + 26.0f, 0.36f, 0, menuT, 0);
    rect(ax1 + 3.0f, ay2 - 2.0f, ax2 - 3.0f, ay2, side);
    if (curse[pl]) frameR(ax1 - 3.0f, ay1 - 3.0f, ax2 + 3.0f, ay2 + 3.0f, 2.0f, ((menuT / 10) & 1) ? CA(215, 150, 255, 0x90) : CA(150, 70, 230, 0x90));   /* MALDICAO */

    /* nome e grupo */
    hudText(c0, y1 + 4, 0.44f, act ? COL(255,235,110) : COL(170,178,194), nm, c1 - c0 - 40.0f);
    if (gmode == GM_BR) {
        const u8 *bc = BC0[BRC[colSel[pl]]];
        discN(c1 - 4.0f, y1 + 10.0f, 4.0f, shade(bc, 0.55f, 0), 10);
        discN(c1 - 4.0f, y1 + 10.0f, 3.2f, shade(bc, 1.0f, 0), 10);
    }
    text(tx, y1 + 16, 0.28f, act ? COL(235,238,245) : COL(120,128,144), gn);
    if (pl == 0 && shEq[SC_TITULO] > 0) {                /* LOJA: titulo do jogador */
        const char *tt = SH_IT[SC_TITULO][shEq[SC_TITULO]].name;
        float room = c1 - c0 - tw(0.28f, gn) - 8.0f, w = tw(0.24f, tt);
        if (room > 30.0f) { if (w > room) w = room; hudText(c1 - w, y1 + 19, 0.24f, COL(255,215,70), tt, room); }
    }

    if (act && turnSecs() && (mode == 1 || tourney || lgOn) && !isBot() && turnT >= 0 && state != S_ROLL && state != S_STRIKE) {
        int sec = (turnT + 59) / 60;
        float fr = (float)turnT / (float)(turnSecs() * 60);
        char tb[8];
        u64 tcol = sec <= 5 ? ((menuT / 8) & 1 ? COL(255,90,80) : COL(255,160,140)) : COL(255,255,255);
        if (fr < 0) fr = 0;
        if (fr > 1) fr = 1;
        sprintf(tb, "%dS", sec);
        text(c1 - tw(0.4f, tb), y1 + 5, 0.4f, tcol, tb);
        rect(x1 + 4, y2 - 4, x2 - 4, y2 - 1, CA(40, 44, 56, 0x90));
        rect(x1 + 4, y2 - 4, x1 + 4 + (x2 - x1 - 8) * fr, y2 - 1, sec <= 5 ? COL(255,90,80) : (fr < 0.5f ? COL(255,200,60) : COL(110,230,130)));
    } else {                                                                      /* barra verde: progresso do grupo (bolas ja encacapadas) */
        int tot = 0, left = 0, kk;
        if (grp[pl] >= 0 && gmode != GM_BR)
            for (kk = 0; kk < 7; kk++) {
                int id2 = gmode == GM_PARIMPAR ? (grp[pl] == 0 ? 2 + 2 * kk : 3 + 2 * kk) : (grp[pl] == 0 ? kk + 1 : kk + 9);
                if ((gmode == GM_MINI || gmode == GM_DUEL) && (id2 < 8 ? id2 : id2 - 8) > (gmode == GM_DUEL ? 2 : 3)) continue;
                tot++; if (b[id2].in) left++;
            }
        rect(x1 + 6, y2 - 4, x2 - 2, y2 - 2, CA(30, 36, 48, 0x90));
        if (tot > 0) rect(x1 + 6, y2 - 4, x1 + 6 + (x2 - x1 - 8) * (float)(tot - left) / (float)tot, y2 - 2, act ? COL(70, 215, 92) : COL(50, 150, 70));
        else if (act) rect(x1 + 6, y2 - 4, x2 - 2, y2 - 2, side);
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
        if (full) text(x1 + 4.0f, y2 + 11.0f, 0.26f, COL(255, 110, 120), "SEDE DE SANGUE!");
    }

    /* bolas: casinhas pequenas numa fileira */
    if (grp[pl] < 0) {                                   /* mesa aberta: casinhas vazias */
        for (k = 0; k < slots - 1; k++) {
            float bx = bx0 + k * sp, by = y1 + 33.0f;
            discN(bx, by, 8.8f, CA(14, 18, 28, 0x60), 14);
            ring(bx, by, 8.8f, CA(58, 66, 86, 0x60));
        }
        return;
    }
    for (k = 0; k < slots - (gmode == GM_BR || gmode == GM_PARIMPAR ? 0 : 1); k++) {
        int id = gmode == GM_PARIMPAR ? (grp[pl] == 0 ? 2 + 2 * k : 3 + 2 * k) : (grp[pl] == 0 ? k + 1 : k + 9);
        float bx = bx0 + k * sp, by = y1 + 33.0f;
        if ((gmode == GM_MINI || gmode == GM_DUEL) && (id < 8 ? id : id - 8) > (gmode == GM_DUEL ? 2 : 3)) continue;
        discN(bx, by, 9.0f, COL(10,13,22), 14);
        ring(bx, by, 9.0f, COL(60,68,90));
        if (b[id].in) drawBallVec(id, bx, by, 8.2f);          /* HUD: bola fixa e leve (sem girar com a da mesa) */
        else discN(bx, by, 1.8f, CA(90, 100, 124, 0x50), 8);
    }
    if (gmode != GM_BR && gmode != GM_PARIMPAR && countGroup(grp[pl]) == 0) {   /* so falta a bola 8 */
        float bx = bx0 + 7 * sp, by = y1 + 33.0f;
        discN(bx, by, 9.0f, COL(10,13,22), 14);
        ring(bx, by, 9.0f, act ? COL(255,215,60) : COL(60,68,90));
        drawBallVec(8, bx, by, 8.2f);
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

/* placar de vitorias (centro do topo): caixa dourada, o numero de cada jogador na cor dele e o premio em moedas embaixo */
static void drawScoreBoard(void)
{
    int *w = mode == 0 ? winsBot : winsVs;
    char buf[16];
    float s;
    /* placar central: moldura dourada trapezoidal (mais larga em cima), vidro escuro e brilho no topo */
    quad(247, 0, 393, 0, 373, 57, 267, 57, tourney ? CA(255, 215, 60, 0xe0) : CA(150, 104, 14, 0xe0));
    quad(250, 0, 390, 0, 371, 54, 269, 54, tourney ? CA(255, 225, 100, 0xe0) : CA(232, 180, 52, 0xe0));
    quad(253, 0, 387, 0, 369, 51, 271, 51, CA(8, 10, 18, 0xea));
    rect(262, 1, 378, 3, CA(255, 240, 170, 0x38));
    if (tourney) {                                       /* torneio: mostra a fase em vez do placar */
        int left = tRounds - tRound;
        const char *rn = left >= 4 ? "OITAVAS" : (left == 3 ? "QUARTAS" : (left == 2 ? "SEMI" : "FINAL"));
        text(320 - tw(0.28f, "TORNEIO") * 0.5f, 12, 0.28f, COL(255,215,70), "TORNEIO");
        text(320 - tw(0.44f, rn) * 0.5f, 27, 0.44f, COL(255,235,110), rn);
        return;
    }
    if (training) {                                      /* treino: mostra quantas bolas faltam na mesa */
        int i, n = 0;
        for (i = 1; i < 16; i++) if (b[i].in) n++;
        sprintf(buf, "%d", n);
        text(320 - tw(0.28f, "TREINO") * 0.5f, 9, 0.28f, COL(255,215,70), "TREINO");
        text(320 - tw(0.56f, buf) * 0.5f, 20, 0.56f, COL(255,235,110), buf);
        text(320 - tw(0.24f, "BOLAS") * 0.5f, 41, 0.24f, COL(175,185,195), "BOLAS");
        return;
    }
    s = (w[0] > 9 || w[1] > 9) ? 0.46f : 0.64f;
    sprintf(buf, "%d", w[0] > 99 ? 99 : w[0]);
    text(320 - 13 - tw(s, buf), 7, s, COL(255,255,255), buf);
    text(320 - tw(0.36f, "X") * 0.5f, 12, 0.36f, COL(226,172,44), "X");
    sprintf(buf, "%d", w[1] > 99 ? 99 : w[1]);
    text(320 + 13, 7, s, COL(255,255,255), buf);
    rect(282, 34, 358, 35, CA(226, 172, 44, 0x48));                 /* divisoria */
    sprintf(buf, "+%d", prizeWin());
    {
        float tot = 20.0f + tw(0.34f, buf), x0 = 320.0f - tot * 0.5f;
        coinStack(x0 + 7.0f, 44.0f);
        text(x0 + 20.0f, 39, 0.34f, COL(255,215,70), buf);          /* premio de quem vencer */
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

