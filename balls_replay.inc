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
#if GFX_MIP
    if (useTex2 && r < 11.0f) { tx = &ballTex2; small = 1; uo *= 0.5f; vo *= 0.5f; }
#endif

    #if GFX_SOFT
    discSoft(x, y, r * 1.22f, 0, 20, 10, 0x60, 0x00, 24);                  /* halo suave em volta da bola */
    #elif GFX_HQ
    discN(x, y, r * 1.03f, GS_SETREG_RGBAQ(10, 40, 25, 0x50, 0x00), 24);  /* borda suave */
#if BALL_3D && !GFX_SOFT
    discN(x, y, r * 1.07f, GS_SETREG_RGBAQ(0, 20, 10, 0x24, 0x00), 24);   /* halo de contorno: separa a bola do feltro */
#endif
#else
    discN(x, y, r * 1.03f, GS_SETREG_RGBAQ(10, 40, 25, 0x50, 0x00), 16);  /* borda suave */
#endif
    if (skinStyleEff == 4 && id > 0) discN(x, y, r * 1.45f, GS_SETREG_RGBAQ(110, 255, 150, 0x16, 0x00), 14);   /* LOJA: brilho no escuro */

    for (a = 0; a <= NLAT; a++)
        for (c = 0; c <= NLON; c++) {
            const float *p = mP[a][c];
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

    for (a = 0; a < NLAT; a++)
        for (c = 0; c < NLON; c++) {
            float x0 = sxp[a][c],     y0 = syp[a][c];
            float x1 = sxp[a][c+1],   y1 = syp[a][c+1];
            float x2 = sxp[a+1][c+1], y2 = syp[a+1][c+1];
            float x3 = sxp[a+1][c],   y3 = syp[a+1][c];
            float u0 = mUV[a][c][0],     v0 = mUV[a][c][1];
            float u1 = mUV[a][c+1][0],   v1 = mUV[a][c+1][1];
            float u2 = mUV[a+1][c+1][0], v2 = mUV[a+1][c+1][1];
            float u3 = mUV[a+1][c][0],   v3 = mUV[a+1][c][1];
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
    if (aaLvl >= 1 || r >= 7.0f) {   /* contorno liso (mais contraste com o feltro: bolas mais faceis de ver) da silhueta da bola (a malha tem borda serrilhada): anel AA1 em tom escuro do feltro */
        u64 rc = GS_SETREG_RGBAQ(gFelt[0] * 2 / 5, gFelt[1] * 2 / 5, gFelt[2] * 2 / 5, 0x80, 0x00);
        int k, rn = r > 14.0f ? 32 : 20;
        const float *rt = circ(rn);
        for (k = 0; k < rn; k++)
            gsLine(x + OX + rt[2*k] * r, y + OY + rt[2*k+1] * r, x + OX + rt[2*k+2] * r, y + OY + rt[2*k+3] * r, rc);
    }
#endif
#if BALL_3D
    /* luz refletida do feltro na parte de baixo (a bola nunca fica preta do lado da sombra) */
    if (r >= 7.0f) discN(x + r*0.36f, y + r*0.44f, r*0.34f, GS_SETREG_RGBAQ(gFelt[0] / 2 + 30, gFelt[1] / 2 + 60, gFelt[2] / 2 + 30, 0x1a, 0x00), 8);
    /* brilho de verniz da luz (fixo na tela): halo largo, brilho alongado na diagonal da luz e ponto de luz */
#if GFX_SOFT
    discSoft(x - r*0.28f, y - r*0.30f, r*0.62f, 255, 255, 255, 0x1c, 0x00, 12);
    discSoft(x - r*0.34f, y - r*0.37f, r*0.34f, 255, 255, 255, 0x40, 0x00, 10);
#else
    discN(x - r*0.28f, y - r*0.30f, r*0.55f, GS_SETREG_RGBAQ(255, 255, 255, 0x0e, 0x00), 10);
    discN(x - r*0.34f, y - r*0.37f, r*0.32f, GS_SETREG_RGBAQ(255, 255, 255, 0x26, 0x00), 8);
#endif
    if (r >= 7.0f) {
        discN(x - r*0.31f, y - r*0.34f, r*0.17f, GS_SETREG_RGBAQ(255, 255, 255, 0x40, 0x00), 6);
        discN(x - r*0.40f, y - r*0.44f, r*0.15f, GS_SETREG_RGBAQ(255, 255, 255, 0x50, 0x00), 6);
    }
    discN(x - r*0.42f, y - r*0.46f, r*0.09f, GS_SETREG_RGBAQ(255, 255, 255, 0x80, 0x00), 4);
    if (r >= 8.0f) {                                                   /* reflexo da janela/luminaria: faixa clara curva, sutil */
        discN(x - r*0.30f, y - r*0.50f, r*0.20f, GS_SETREG_RGBAQ(255, 255, 255, 0x2a, 0x00), 6);
        discN(x - r*0.14f, y - r*0.58f, r*0.13f, GS_SETREG_RGBAQ(255, 255, 255, 0x22, 0x00), 6);
        discN(x + r*0.02f, y - r*0.60f, r*0.08f, GS_SETREG_RGBAQ(255, 255, 255, 0x1c, 0x00), 4);
    }
    /* UPGRADE: luz de contorno no lado oposto e reflexo da luminaria */
    discN(x + r*0.58f, y + r*0.46f, r*0.14f, GS_SETREG_RGBAQ(200, 225, 255, 0x30, 0x00), 6);
    discN(x + r*0.35f, y + r*0.66f, r*0.11f, GS_SETREG_RGBAQ(200, 225, 255, 0x24, 0x00), 4);
    discN(x - r*0.12f, y - r*0.55f, r*0.08f, GS_SETREG_RGBAQ(255, 255, 255, 0x50, 0x00), 4);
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

