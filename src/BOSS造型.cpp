/* prj1: source file "prj1420.cpp"
   contains boss_draw_phase1() / boss_draw_phase2() / boss_draw_phase3()
   守钟人三阶段的全套造型(全部用几何体现场绘制, 无贴图):
     觉醒 · 半兽化的古神 : 破布披风 + 金边 + 白色长角面具 + 白发 + 胸口古神核心 + 双爪
     堕化 · 完全黑暗化   : 黑色肉块 + 十条触须 + 胸腹巨眼 + 角冠 + 浮空碎晶
     终焉 · 虚空之神     : 日轮光环 + 腰间轨道环 + 浮空双手 + 三眼面具 + 光柱
*/
#include "prj1a.h"
#include "prj1b.h"

/* 一条带粗细变化的触须/发丝: 折线 + 递减线宽 */
static void tendril(float x, float y, float ang, float len, int segs, float width,
                    unsigned int col, int a, float wave, float t, float phase)
{
    int s;
    float px = x, py = y;
    for (s = 0; s < segs; s++) {
        float na = ang + (float)sin((double)(t * 1.9f + (float)s * 0.8f + phase)) * wave;
        float nx = px + (float)sin((double)na) * len / (float)segs;
        float ny = py - (float)cos((double)na) * len / (float)segs;
        gfx_line(px, py, nx, ny, width * (1.0f - (float)s / (float)segs * 0.7f), col, a);
        px = nx; py = ny;
    }
    gfx_circle(px, py, width * 0.28f, col, a);
}

/* 白色面具 + 双角 + 眼缝。
   按设定图把面具做成"上窄下尖的长 skull": 颧骨收进去、下颌拉长,
   角改成带分叉的鹿角式弯角, 眼窝是黑洞里透一点紫光。 */
/* 白色面具 + 鹿角冠 + 眼缝。
   设定图: 上窄下尖的长 skull, 颧骨收进去、下颌拉长; 角是带分叉的鹿角式弯角,
   一共产四支; 眼窝是黑洞里透紫光, 第三阶段额心再开一只竖眼。 */
/* 白色面具 + 鹿角冠 + 眼缝。
   设定图: 上窄下尖的长 skull, 颧骨收进去、下颌拉长; 角是带分叉的鹿角式弯角,
   一共产四支; 眼窝是黑洞里透紫光, 第三阶段额心再开一只竖眼。 */
/* 白色面具 + 鹿角冠 + 眼缝。
   设定图: 上窄下尖的长 skull, 颧骨收进去、下颌拉长; 角是带分叉的鹿角式弯角,
   一共产四支; 眼窝是黑洞里透紫光, 第三阶段额心再开一只竖眼。 */
static void draw_mask(float bx, float cy, float s, int thirdEye, unsigned int glowCol)
{
    float pk[16];
    float jawY = cy + s * 0.86f;
    /* 头骨主体 */
    pk[0] = bx - s * 0.36f; pk[1] = cy - s * 0.60f;
    pk[2] = bx - s * 0.44f; pk[3] = cy + s * 0.04f;
    pk[4] = bx - s * 0.22f; pk[5] = cy + s * 0.52f;
    pk[6] = bx;             pk[7] = jawY;
    pk[8] = bx + s * 0.22f; pk[9] = cy + s * 0.52f;
    pk[10] = bx + s * 0.44f; pk[11] = cy + s * 0.04f;
    pk[12] = bx + s * 0.36f; pk[13] = cy - s * 0.60f;
    gfx_poly(pk, 7, 0x00EDECF4u, 252);
    /* 颧骨阴影 + 下颌阴影 */
    gfx_line(bx - s * 0.33f, cy + s * 0.02f, bx - s * 0.13f, cy + s * 0.36f, 1.6f, 0x00B0ACC4u, 130);
    gfx_line(bx + s * 0.33f, cy + s * 0.02f, bx + s * 0.13f, cy + s * 0.36f, 1.6f, 0x00B0ACC4u, 130);
    gfx_line(bx - s * 0.10f, cy + s * 0.62f, bx + s * 0.10f, cy + s * 0.62f, 1.4f, 0x00B0ACC4u, 110);
    /* 额头正中一道裂纹 */
    gfx_line(bx, cy - s * 0.58f, bx - s * 0.02f, cy - s * 0.20f, 1.5f, 0x009C98B0u, 150);
    /* 眼窝: 斜着的黑缝, 里面透光 */
    pk[0] = bx - s * 0.30f; pk[1] = cy - s * 0.22f;
    pk[2] = bx - s * 0.08f; pk[3] = cy - s * 0.14f;
    pk[4] = bx - s * 0.09f; pk[5] = cy + s * 0.02f;
    pk[6] = bx - s * 0.31f; pk[7] = cy - s * 0.06f;
    gfx_poly(pk, 4, 0x000A0814u, 255);
    pk[0] = bx + s * 0.30f; pk[1] = cy - s * 0.22f;
    pk[2] = bx + s * 0.08f; pk[3] = cy - s * 0.14f;
    pk[4] = bx + s * 0.09f; pk[5] = cy + s * 0.02f;
    pk[6] = bx + s * 0.31f; pk[7] = cy - s * 0.06f;
    gfx_poly(pk, 4, 0x000A0814u, 255);
    gfx_glow(bx - s * 0.19f, cy - s * 0.10f, s * 0.19f, glowCol, 170);
    gfx_glow(bx + s * 0.19f, cy - s * 0.10f, s * 0.19f, glowCol, 170);
    gfx_circle(bx - s * 0.185f, cy - s * 0.10f, s * 0.045f, 0x00F4ECFFu, 230);
    gfx_circle(bx + s * 0.185f, cy - s * 0.10f, s * 0.045f, 0x00F4ECFFu, 230);
    /* 四支鹿角: 每侧一支长的、一支短的, 长的那支再分两个叉 */
    gfx_line(bx - s * 0.30f, cy - s * 0.52f, bx - s * 0.80f, cy - s * 1.06f, s * 0.13f, 0x00EDECF4u, 245);
    gfx_line(bx - s * 0.80f, cy - s * 1.06f, bx - s * 0.72f, cy - s * 1.62f, s * 0.105f, 0x00DAD6E8u, 238);
    gfx_line(bx - s * 0.66f, cy - s * 0.80f, bx - s * 1.02f, cy - s * 1.08f, s * 0.060f, 0x00DAD6E8u, 222);
    gfx_line(bx - s * 0.44f, cy - s * 0.72f, bx - s * 0.56f, cy - s * 1.28f, s * 0.055f, 0x00DAD6E8u, 210);
    gfx_line(bx + s * 0.30f, cy - s * 0.52f, bx + s * 0.80f, cy - s * 1.06f, s * 0.13f, 0x00EDECF4u, 245);
    gfx_line(bx + s * 0.80f, cy - s * 1.06f, bx + s * 0.72f, cy - s * 1.62f, s * 0.105f, 0x00DAD6E8u, 238);
    gfx_line(bx + s * 0.66f, cy - s * 0.80f, bx + s * 1.02f, cy - s * 1.08f, s * 0.060f, 0x00DAD6E8u, 222);
    gfx_line(bx + s * 0.44f, cy - s * 0.72f, bx + s * 0.56f, cy - s * 1.28f, s * 0.055f, 0x00DAD6E8u, 210);
    /* 角根的一圈小尖: 冠 */
    {
        int i;
        for (i = -2; i <= 2; i++) {
            float ax = bx + (float)i * s * 0.13f;
            gfx_line(ax, cy - s * 0.56f, ax + (float)i * s * 0.05f, cy - s * 0.86f, s * 0.045f, 0x00DAD6E8u, 200);
        }
    }
    if (thirdEye) {
        gfx_glow(bx, cy - s * 0.56f, s * 0.26f, glowCol, 190);
        gfx_ellipse(bx, cy - s * 0.56f, s * 0.095f, s * 0.16f, 0x00141028u, 250);
        gfx_ellipse(bx, cy - s * 0.56f, s * 0.060f, s * 0.115f, glowCol, 220);
        gfx_circle(bx, cy - s * 0.56f, s * 0.030f, 0x00FFFFFFu, 245);
    }
}

/* 飘散的白发: 几缕向下垂的头发 */
static void draw_hair(float bx, float cy, float s, float t, unsigned int col)
{
    int i;
    for (i = -2; i <= 2; i++) {
        float x0 = bx + (float)i * s * 0.16f;
        float len = s * (0.9f + 0.25f * (float)sin((double)(t * 1.5f + (float)i)));
        float sw = (float)sin((double)(t * 1.7f + (float)i * 0.7f)) * s * 0.16f;
        gfx_line(x0, cy - s * 0.10f, x0 + sw, cy + len, s * 0.10f, col, 210);
        gfx_line(x0 + sw, cy + len, x0 + sw * 1.4f, cy + len * 1.25f, s * 0.05f, col, 170);
    }
}

/* 一段圆弧描边(剑气、光环上的辐条都用它): 从 a0 扫到 a1, 线宽 w */
/* 一段圆弧描边(剑气、光环上的辐条都用它): 从 a0 扫到 a1, 线宽 w */
/* 一段圆弧描边(剑气、光环上的辐条都用它): 从 a0 扫到 a1, 线宽 w */
/* 一段圆弧描边(剑气、光环上的辐条都用它): 从 a0 扫到 a1, 线宽 w */
/* 一段圆弧描边(剑气、光环上的辐条都用它): 从 a0 扫到 a1, 线宽 w */
static void arc_stroke(float cx, float cy, float r, float a0, float a1, float w,
                       unsigned int c, int a)
{
    int n = (int)(fabsf(a1 - a0) / 0.13f) + 2;
    int i;
    float pa = a0;
    for (i = 1; i <= n; i++) {
        float k = (float)i / (float)n;
        float an = a0 + (a1 - a0) * k;
        gfx_line(cx + (float)cos((double)pa) * r, cy + (float)sin((double)pa) * r,
                 cx + (float)cos((double)an) * r, cy + (float)sin((double)an) * r,
                 w, c, a);
        pa = an;
    }
}

/* 一条往下垂的破布: 起点 + 长度 + 摆动的相位 */
static void cloth_strip(float x, float y, float len, float w, float lean,
                        unsigned int col, int a, float t, float phase)
{
    int i;
    float px = x, py = y;
    for (i = 0; i < 3; i++) {
        float seg = len / 3.0f;
        float sw = (float)sin((double)(t * 1.6f + phase + (float)i)) * w * 0.5f;
        float nx = px + lean * seg * 0.6f + sw;
        float ny = py + seg;
        gfx_line(px, py, nx, ny, w * (1.0f - 0.25f * (float)i), col, a);
        px = nx; py = ny;
    }
    gfx_line(px, py, px + lean * w * 0.8f, py + w * 1.4f, w * 0.5f, col, a - 30);
}

/* 弯月形填充: 两端收尖、中间最厚 —— BOSS 两侧的浮空弯刃用这个画 */
static void crescent(float cx, float cy, float r, float th, float a0, float a1,
                     unsigned int c, int a)
{
    float pk[52];
    int n = 10, i, m = 0;
    for (i = 0; i <= n; i++) {
        float k = (float)i / (float)n;
        float an = a0 + (a1 - a0) * k;
        float rr = r + th * (float)sin((double)(3.14159f * k));
        pk[m++] = cx + (float)cos((double)an) * rr;
        pk[m++] = cy + (float)sin((double)an) * rr;
    }
    for (i = n; i >= 0; i--) {
        float k = (float)i / (float)n;
        float an = a0 + (a1 - a0) * k;
        float rr = r - th * (float)sin((double)(3.14159f * k));
        pk[m++] = cx + (float)cos((double)an) * rr;
        pk[m++] = cy + (float)sin((double)an) * rr;
    }
    gfx_poly(pk, m / 2, c, a);
}

/* ---------------- 第一阶段 · 觉醒: 兜帽 + 鹿角骨面具 + 破布长袍 + 长爪 ---------------- */
void boss_draw_phase1(float bx, float by, float H, float t)
{
    float pk[48];
    int i;
    unsigned int cloak   = 0x00120E28u;   /* 深渊紫黑 */
    unsigned int cloakHi = 0x002A1E52u;
    unsigned int cloakDk = 0x00080612u;
    unsigned int trim    = 0x00B08C42u;   /* 暗金边 */
    unsigned int maskC   = 0x00EDECF4u;
    unsigned int bone    = 0x00CFCCDCu;
    unsigned int glow    = 0x00C08CFFu;
    float sway = (float)sin((double)t * 1.1f) * H * 0.016f;
    /* 地面阴影 + 背后透出的气场: 让它"站在场景里"而不是贴上去 */
    gfx_ellipse(bx, by, H * 0.36f, H * 0.080f, 0x00000000u, 90);
    gfx_glow(bx, by - H * 0.48f, H * 0.80f, 0x003A1C80u, 34);


    /* ---- 1. 背后升腾的紫雾 ---- */
    for (i = 0; i < 5; i++) {
        float px = bx + (float)sin((double)(t * 0.7f + (float)i * 1.9f)) * H * (0.18f + 0.09f * (float)i);
        float py = by - H * (0.20f + 0.16f * (float)i) + (float)cos((double)(t * 0.9f + (float)i)) * H * 0.03f;
        gfx_glow(px, py, H * (0.16f + 0.05f * (float)i), 0x00703CC8u, 26);
    }

    /* ---- 2. 长袍: 主体(下摆撕成 9 个尖) ---- */
    pk[0] = bx - H * 0.20f; pk[1] = by - H * 0.815f;
    pk[2] = bx - H * 0.27f; pk[3] = by - H * 0.560f;
    pk[4] = bx - H * 0.33f; pk[5] = by - H * 0.250f;
    pk[6] = bx - H * 0.50f; pk[7] = by - H * 0.010f;
    pk[8] = bx - H * 0.40f; pk[9] = by - H * 0.090f;
    pk[10] = bx - H * 0.34f; pk[11] = by - H * 0.010f;
    pk[12] = bx - H * 0.26f; pk[13] = by - H * 0.110f;
    pk[14] = bx - H * 0.19f; pk[15] = by - H * 0.020f;
    pk[16] = bx - H * 0.10f; pk[17] = by - H * 0.120f;
    pk[18] = bx;             pk[19] = by - H * 0.030f;
    pk[20] = bx + H * 0.10f; pk[21] = by - H * 0.120f;
    pk[22] = bx + H * 0.19f; pk[23] = by - H * 0.020f;
    pk[24] = bx + H * 0.26f; pk[25] = by - H * 0.110f;
    pk[26] = bx + H * 0.34f; pk[27] = by - H * 0.010f;
    pk[28] = bx + H * 0.40f; pk[29] = by - H * 0.090f;
    pk[30] = bx + H * 0.50f; pk[31] = by - H * 0.010f;
    pk[32] = bx + H * 0.33f; pk[33] = by - H * 0.250f;
    pk[34] = bx + H * 0.27f; pk[35] = by - H * 0.560f;
    pk[36] = bx + H * 0.20f; pk[37] = by - H * 0.815f;
    gfx_poly(pk, 19, cloak, 253);

    /* 袍子里层的暗部(让体型有厚度) */
    pk[0] = bx - H * 0.19f; pk[1] = by - H * 0.760f;
    pk[2] = bx + H * 0.19f; pk[3] = by - H * 0.760f;
    pk[4] = bx + H * 0.26f; pk[5] = by - H * 0.180f;
    pk[6] = bx - H * 0.26f; pk[7] = by - H * 0.180f;
    gfx_poly(pk, 4, cloakDk, 190);

    /* 左右两片受光的外摆 */
    pk[0] = bx - H * 0.20f; pk[1] = by - H * 0.800f;
    pk[2] = bx - H * 0.31f; pk[3] = by - H * 0.520f;
    pk[4] = bx - H * 0.47f; pk[5] = by - H * 0.030f;
    pk[6] = bx - H * 0.38f; pk[7] = by - H * 0.100f;
    pk[8] = bx - H * 0.25f; pk[9] = by - H * 0.420f;
    gfx_poly(pk, 5, cloakHi, 120);
    pk[0] = bx + H * 0.20f; pk[1] = by - H * 0.800f;
    pk[2] = bx + H * 0.31f; pk[3] = by - H * 0.520f;
    pk[4] = bx + H * 0.47f; pk[5] = by - H * 0.030f;
    pk[6] = bx + H * 0.38f; pk[7] = by - H * 0.100f;
    pk[8] = bx + H * 0.25f; pk[9] = by - H * 0.420f;
    gfx_poly(pk, 5, cloakHi, 150);

    /* 前襟的暗金边: 从肩一路垂到下摆 */
    gfx_line(bx - H * 0.085f, by - H * 0.800f, bx - H * 0.115f, by - H * 0.470f, 2.6f, trim, 205);
    gfx_line(bx - H * 0.115f, by - H * 0.470f, bx - H * 0.150f, by - H * 0.040f, 2.6f, trim, 175);
    gfx_line(bx + H * 0.085f, by - H * 0.800f, bx + H * 0.115f, by - H * 0.470f, 2.6f, trim, 205);
    gfx_line(bx + H * 0.115f, by - H * 0.470f, bx + H * 0.150f, by - H * 0.040f, 2.6f, trim, 175);

    /* 下摆垂下来的四条破布(比袍身更碎) */
    cloth_strip(bx - H * 0.30f, by - H * 0.230f, H * 0.230f, 5.0f, -0.10f, cloakDk, 220, t, 0.4f);
    cloth_strip(bx - H * 0.10f, by - H * 0.180f, H * 0.180f, 4.0f, -0.04f, cloakDk, 210, t, 1.7f);
    cloth_strip(bx + H * 0.12f, by - H * 0.190f, H * 0.190f, 4.0f, 0.05f, cloakDk, 210, t, 2.9f);
    cloth_strip(bx + H * 0.32f, by - H * 0.240f, H * 0.220f, 5.0f, 0.10f, cloakDk, 220, t, 4.1f);

    /* ---- 3. 肩甲 + 长臂 + 五根长爪 ---- */
    for (i = -1; i <= 1; i += 2) {
        float f = (float)i;
        float shx = bx + f * H * 0.222f, shy = by - H * 0.775f;
        float ex  = bx + f * H * 0.340f, ey  = by - H * 0.555f;
        float hx  = bx + f * H * 0.398f + sway, hy = by - H * 0.330f;
        /* 肩甲: 带尖的护肩 */
        pk[0] = shx - f * H * 0.010f; pk[1] = shy - H * 0.050f;
        pk[2] = shx + f * H * 0.150f; pk[3] = shy - H * 0.030f;
        pk[4] = shx + f * H * 0.120f; pk[5] = shy + H * 0.090f;
        pk[6] = shx + f * H * 0.010f; pk[7] = shy + H * 0.060f;
        gfx_poly(pk, 4, cloakHi, 235);
        gfx_line(pk[2], pk[3], pk[4], pk[5], 2.0f, trim, 190);
        /* 上臂 + 前臂(前臂提亮一档, 不然和袍子糊在一起) */
        gfx_line(shx, shy + H * 0.02f, ex, ey, H * 0.062f, cloak, 252);
        gfx_line(ex, ey, hx, hy, H * 0.050f, 0x003A2A6Cu, 252);
        gfx_line(shx, shy + H * 0.02f, ex, ey, 1.6f, cloakHi, 130);
        gfx_line(ex, ey, hx, hy, 1.2f, 0x009884C8u, 150);
        /* 手: 掌 + 五根细长的爪 */
        gfx_circle(hx, hy, H * 0.045f, 0x000D0A18u, 255);
        gfx_circle(hx, hy, H * 0.032f, bone, 205);
        {
            int k;
            for (k = 0; k < 5; k++) {
                float spread = (float)(k - 2) * 0.30f;
                float len = H * (0.105f - 0.012f * (float)abs(k - 2));
                float ax = hx + f * (H * 0.020f + spread * H * 0.045f);
                float ay = hy + H * 0.030f + (float)fabs((double)spread) * H * 0.020f;
                gfx_line(hx, hy, ax, ay, 2.6f, bone, 235);
                gfx_line(ax, ay, ax + f * len * 0.55f, ay + len, 1.8f, bone, 215);
            }
        }
    }

    /* ---- 4. 胸前: 暗金扣 + 垂下的链子 ---- */
    gfx_line(bx, by - H * 0.800f, bx, by - H * 0.600f, 1.4f, trim, 170);
    gfx_diamond(bx, by - H * 0.560f, H * 0.030f, trim, 235);
    gfx_diamond(bx, by - H * 0.560f, H * 0.013f, 0x00F0E0B0u, 245);
    for (i = 0; i < 3; i++) {
        float cy2 = by - H * 0.500f + (float)i * H * 0.055f;
        float cx2 = bx + (float)sin((double)(t * 1.4f + (float)i * 0.8f)) * H * 0.012f;
        gfx_ring(cx2, cy2, H * 0.014f, H * 0.020f, trim, 190);
    }

    /* ---- 5. 兜帽 ---- */
    pk[0] = bx - H * 0.210f; pk[1] = by - H * 0.800f;
    pk[2] = bx - H * 0.185f; pk[3] = by - H * 0.930f;
    pk[4] = bx - H * 0.075f; pk[5] = by - H * 1.030f;
    pk[6] = bx;              pk[7] = by - H * 1.075f;
    pk[8] = bx + H * 0.075f; pk[9] = by - H * 1.030f;
    pk[10] = bx + H * 0.185f; pk[11] = by - H * 0.930f;
    pk[12] = bx + H * 0.210f; pk[13] = by - H * 0.800f;
    pk[14] = bx + H * 0.120f; pk[15] = by - H * 0.845f;
    pk[16] = bx - H * 0.120f; pk[17] = by - H * 0.845f;
    gfx_poly(pk, 9, cloak, 250);
    gfx_line(pk[2], pk[3], pk[4], pk[5], 2.0f, trim, 165);
    gfx_line(pk[4], pk[5], pk[6], pk[7], 2.0f, trim, 165);
    gfx_line(pk[6], pk[7], pk[8], pk[9], 2.0f, trim, 165);
    gfx_line(pk[8], pk[9], pk[10], pk[11], 2.0f, trim, 165);
    /* 兜帽的外轮廓: 一道冷紫边, 让帽子的形状在暗背景里透出来 */
    gfx_line(pk[0], pk[1], pk[2], pk[3], 1.8f, 0x007A5ACC, 190);
    gfx_line(pk[2], pk[3], pk[4], pk[5], 1.8f, 0x007A5ACC, 190);
    gfx_line(pk[4], pk[5], pk[6], pk[7], 2.4f, 0x009070E0, 210);
    gfx_line(pk[6], pk[7], pk[8], pk[9], 2.4f, 0x009070E0, 210);
    gfx_line(pk[8], pk[9], pk[10], pk[11], 1.8f, 0x007A5ACC, 190);
    gfx_line(pk[10], pk[11], pk[12], pk[13], 1.8f, 0x007A5ACC, 190);
    /* 兜帽里的黑 */
    gfx_ellipse(bx, by - H * 0.880f, H * 0.105f, H * 0.095f, 0x00060410u, 250);

    /* ---- 6. 骨面具 + 鹿角冠 ---- */
    draw_mask(bx, by - H * 0.880f, H * 0.200f, 0, glow);
    /* 额外两对分叉角: 让"角冠"像设定图那样铺开 */
    gfx_line(bx - H * 0.055f, by - H * 1.010f, bx - H * 0.145f, by - H * 1.150f, 3.2f, maskC, 240);
    gfx_line(bx - H * 0.145f, by - H * 1.150f, bx - H * 0.230f, by - H * 1.215f, 2.2f, bone, 225);
    gfx_line(bx - H * 0.145f, by - H * 1.150f, bx - H * 0.115f, by - H * 1.245f, 2.0f, bone, 215);
    gfx_line(bx + H * 0.055f, by - H * 1.010f, bx + H * 0.145f, by - H * 1.150f, 3.2f, maskC, 240);
    gfx_line(bx + H * 0.145f, by - H * 1.150f, bx + H * 0.230f, by - H * 1.215f, 2.2f, bone, 225);
    gfx_line(bx + H * 0.145f, by - H * 1.150f, bx + H * 0.115f, by - H * 1.245f, 2.0f, bone, 215);
    /* 面具下方的白发(设定图里从兜帽里漏出来的几缕) */
    for (i = -1; i <= 1; i++) {
        float hx2 = bx + (float)i * H * 0.075f;
        float sw2 = (float)sin((double)(t * 1.5f + (float)i)) * H * 0.016f;
        gfx_line(hx2, by - H * 0.815f, hx2 + sw2, by - H * 0.735f, 2.6f, 0x00DCDAE8u, 200);
    }

    /* ---- 7. 飘起来的紫烬 ---- */
    for (i = 0; i < 9; i++) {
        float px = bx + (float)sin((double)(t * 0.8f + (float)i * 2.1f)) * H * 0.34f;
        float py = by - H * 0.10f - (float)i * H * 0.085f
                 + (float)sin((double)(t * 2.2f + (float)i)) * H * 0.012f;
        float pu = 1.0f + 0.3f * (float)sin((double)(t * 3.0f + (float)i));
        gfx_glow(px, py, H * 0.030f * pu, 0x00A070FFu, 90);
        gfx_circle(px, py, H * 0.010f * pu, 0x00E8D8FFu, 220);
    }
}

/* ---------------- 第二阶段 · 望化: 黑肉块 + 胸腹巨眼 + 触须冠 + 破翼 ---------------- */
void boss_draw_phase2(float bx, float by, float H, float t)
{
    float pk[40];
    int i, k;
    unsigned int dark   = 0x000D0818u;
    unsigned int darkHi = 0x00241846u;
    unsigned int rim    = 0x00704AB0u;
    unsigned int glow   = 0x00A868FFu;
    /* 地面阴影 + 背后透出的气场: 让它"站在场景里"而不是贴上去 */
    gfx_ellipse(bx, by, H * 0.36f, H * 0.080f, 0x00000000u, 90);
    gfx_glow(bx, by - H * 0.50f, H * 0.84f, 0x004A1C96u, 32);


    /* ---- 1. 背后的黑花: 十片细长的花瓣, 长短交替, 慢慢旋转 ---- */
    for (i = 0; i < 10; i++) {
        float a = -1.5708f + (float)i * 0.6283f + (float)sin((double)(t * 0.5f)) * 0.10f;
        float len = H * (0.42f + 0.16f * (float)(i % 3));
        float w = H * 0.075f;
        float ca = (float)cos((double)a), sa = (float)sin((double)a);
        float ox = bx + ca * H * 0.14f, oy = by - H * 0.600f + sa * H * 0.14f;
        float tx = bx + ca * len, ty = by - H * 0.600f + sa * len;
        float nx = -sa * w, ny = ca * w;
        pk[0] = ox + nx * 0.6f; pk[1] = oy + ny * 0.6f;
        pk[2] = tx;             pk[3] = ty;
        pk[4] = ox - nx * 0.6f; pk[5] = oy - ny * 0.6f;
        gfx_poly(pk, 3, 0x000A0614u, 230);
        gfx_line(ox, oy, tx, ty, 1.6f, rim, 70);
    }

    /* ---- 2. 触须: 一圈短而弯的, 末端带光 ---- */
    for (i = 0; i < 12; i++) {
        float ang = -2.90f + (float)i * 0.527f;
        float len = H * (0.34f + 0.10f * (float)sin((double)(t * 1.6f + (float)i * 0.8f)));
        float tipX = bx + (float)sin((double)ang) * len * 0.85f;
        float tipY = by - H * 0.600f - (float)cos((double)ang) * len * 0.85f;
        tendril(bx, by - H * 0.600f, ang, len, 4, 9.0f, 0x000A0614u, 235, 0.42f, t, (float)i);
        gfx_glow(tipX, tipY, H * 0.040f, glow, 70);
        gfx_circle(tipX, tipY, H * 0.013f, 0x00D8C0FFu, 200);
    }

    /* ---- 3. 两片破翼: 外缘做凹口, 不像梯形 ---- */
    for (i = -1; i <= 1; i += 2) {
        float f = (float)i * (1.0f + 0.04f * (float)sin((double)(t * 1.3f)));
        pk[0] = bx;                  pk[1] = by - H * 0.660f;
        pk[2] = bx + f * H * 0.34f;  pk[3] = by - H * 0.940f;
        pk[4] = bx + f * H * 0.50f;  pk[5] = by - H * 0.840f;   /* 凹口 1 */
        pk[6] = bx + f * H * 0.80f;  pk[7] = by - H * 0.900f;
        pk[8] = bx + f * H * 0.93f;  pk[9] = by - H * 0.700f;
        pk[10] = bx + f * H * 0.71f; pk[11] = by - H * 0.640f;  /* 凹口 2 */
        pk[12] = bx + f * H * 1.00f; pk[13] = by - H * 0.500f;
        pk[14] = bx + f * H * 0.68f; pk[15] = by - H * 0.470f;
        pk[16] = bx + f * H * 0.84f; pk[17] = by - H * 0.270f;
        pk[18] = bx + f * H * 0.46f; pk[19] = by - H * 0.350f;
        gfx_poly(pk, 10, dark, 244);
        /* 翼面比身体亮一档, 不然整片糊成黑的, 看不出是"翼" */
        {
            float wx[20];
            int q;
            for (q = 0; q < 20; q++) wx[q] = pk[q];
            for (q = 0; q < 10; q++) { wx[q * 2] = bx + (wx[q * 2] - bx) * 0.86f; wx[q * 2 + 1] = by - H * 0.660f + (wx[q * 2 + 1] - (by - H * 0.660f)) * 0.88f; }
            gfx_poly(wx, 10, 0x001E1440u, 210);
        }
        gfx_line(pk[2], pk[3], pk[4], pk[5], 2.4f, rim, 175);
        gfx_line(pk[4], pk[5], pk[6], pk[7], 2.0f, rim, 150);
        gfx_line(pk[8], pk[9], pk[10], pk[11], 2.0f, rim, 150);
        gfx_line(pk[12], pk[13], pk[14], pk[15], 2.0f, rim, 140);
        gfx_line(pk[16], pk[17], pk[18], pk[19], 2.0f, rim, 120);
        /* 翼膜上的骨架 */
        gfx_line(pk[0], pk[1], pk[12], pk[13], 1.6f, 0x00503488u, 130);
        gfx_line(pk[0], pk[1], pk[16], pk[17], 1.4f, 0x00503488u, 110);
    }

    /* ---- 4. 躯干: 巨眼下面的袍子(下摆撕碎) ---- */
    pk[0] = bx - H * 0.320f; pk[1] = by;
    pk[2] = bx - H * 0.300f; pk[3] = by - H * 0.140f;
    pk[4] = bx - H * 0.200f; pk[5] = by - H * 0.330f;
    pk[6] = bx - H * 0.240f; pk[7] = by - H * 0.560f;
    pk[8] = bx;              pk[9] = by - H * 0.680f;
    pk[10] = bx + H * 0.240f; pk[11] = by - H * 0.560f;
    pk[12] = bx + H * 0.200f; pk[13] = by - H * 0.330f;
    pk[14] = bx + H * 0.300f; pk[15] = by - H * 0.140f;
    pk[16] = bx + H * 0.320f; pk[17] = by;
    gfx_poly(pk, 9, 0x000B0616u, 252);
    /* 下摆的拖地破布 */
    cloth_strip(bx - H * 0.240f, by - H * 0.120f, H * 0.180f, 4.6f, -0.10f, 0x000A0614u, 225, t, 0.2f);
    cloth_strip(bx - H * 0.080f, by - H * 0.080f, H * 0.210f, 4.0f, -0.02f, 0x000A0614u, 215, t, 1.4f);
    cloth_strip(bx + H * 0.090f, by - H * 0.080f, H * 0.200f, 4.0f, 0.04f, 0x000A0614u, 215, t, 2.6f);
    cloth_strip(bx + H * 0.250f, by - H * 0.120f, H * 0.175f, 4.6f, 0.10f, 0x000A0614u, 225, t, 3.8f);

    /* ---- 5. 胸腹巨眼 ---- */
    {
        float cy = by - H * 0.470f;
        float pulse = 1.0f + 0.05f * (float)sin((double)t * 2.6f);
        float R = H * 0.215f * pulse;
        gfx_glow(bx, cy, R * 2.2f, 0x009050E0u, 160);
        gfx_ellipse(bx, cy, R * 1.12f, R * 1.24f, 0x00060410u, 252);
        gfx_ring(bx, cy, R * 0.92f, R * 1.04f, 0x007040C0u, 210);
        gfx_ellipse(bx, cy, R * 0.86f, R * 0.96f, 0x00482880u, 235);
        gfx_ellipse(bx, cy, R * 0.62f, R * 0.70f, 0x008A54E8u, 240);
        gfx_ellipse(bx, cy, R * 0.40f, R * 0.46f, 0x00B078FFu, 240);
        for (k = 0; k < 20; k++) {
            float a = (float)k * 0.3142f + t * 0.30f;
            float ca = (float)cos((double)a), sa = (float)sin((double)a);
            gfx_line(bx + ca * R * 0.34f, cy + sa * R * 0.38f,
                     bx + ca * R * 0.90f, cy + sa * R * 0.98f, 1.6f, 0x00D8C0FFu, 105);
        }
        gfx_ellipse(bx, cy, R * 0.16f, R * 0.36f, 0x00201A38u, 255);
        gfx_ellipse(bx, cy, R * 0.075f, R * 0.24f, 0x00FFFFFFu, 225);
        gfx_circle(bx, cy, R * 0.26f, 0x00F0E4FFu, 55);
        for (k = 0; k < 8; k++) {
            float a = (float)k * 0.7854f + t * 0.25f;
            gfx_line(bx + (float)cos((double)a) * R * 1.05f, cy + (float)sin((double)a) * R * 1.15f,
                     bx + (float)cos((double)a) * R * 1.55f, cy + (float)sin((double)a) * R * 1.70f,
                     3.0f, dark, 215);
        }
    }

    /* ---- 6. 头顶的小面具 ---- */
    draw_mask(bx, by - H * 0.800f, H * 0.150f, 0, glow);

    /* ---- 7. 环绕的碎晶 ---- */
    for (i = 0; i < 9; i++) {
        float a = t * 0.55f + (float)i * 0.6981f;
        float rr = H * (0.52f + 0.06f * (float)sin((double)(t * 1.1f + (float)i)));
        float fx = bx + (float)cos((double)a) * rr;
        float fy = by - H * 0.520f + (float)sin((double)a) * rr * 0.62f;
        gfx_glow(fx, fy, H * 0.055f, glow, 80);
        gfx_diamond(fx, fy, H * 0.026f, 0x00D8C0FFu, 200);
        gfx_diamond(fx, fy, H * 0.011f, 0x00FFFFFFu, 200);
    }
}

/* ---------------- 第三阶段 · 终焉: 多重日轮 + 虚空核 + 两侧月牙刃 ---------------- */
void boss_draw_phase3(float bx, float by, float H, float t)
{
    float pk[32];
    int i, k;
    unsigned int robe = 0x00191238u;
    unsigned int robeHi = 0x00281C4Eu;
    unsigned int rim  = 0x009070E0u;
    unsigned int glow = 0x00B98CFFu;
    float cy = by - H * 0.905f;      /* 日轮圆心 */
    /* 地面阴影 + 背后透出的气场: 让它"站在场景里"而不是贴上去 */
    gfx_ellipse(bx, by, H * 0.36f, H * 0.080f, 0x00000000u, 90);
    gfx_glow(bx, by - H * 0.52f, H * 0.86f, 0x0040208Cu, 30);


    /* ---- 1. 背景的紫色光柱 ---- */
    gfx_rect_a(bx - H * 0.060f, by - H * 2.30f, H * 0.120f, H * 1.52f, 0x008A5CFFu, 20);
    gfx_rect_a(bx - H * 0.024f, by - H * 2.30f, H * 0.048f, H * 1.52f, 0x00C8A8FFu, 28);

    /* ---- 2. 三重日轮 ---- */
    gfx_glow(bx, cy, H * 0.82f, 0x009060E0u, 64);
    gfx_ring(bx, cy, H * 0.300f, H * 0.322f, 0x00B98CFFu, 205);
    gfx_ring(bx, cy, H * 0.410f, H * 0.428f, 0x007A5ACCU, 170);
    gfx_ring(bx, cy, H * 0.520f, H * 0.534f, 0x00543C96u, 135);
    for (i = 0; i < 24; i++) {
        float a = (float)i * 0.2618f + t * 0.30f;
        float r0 = H * 0.548f;
        float r1 = (i % 2) ? H * 0.588f : H * 0.638f;
        gfx_line(bx + (float)cos((double)a) * r0, cy + (float)sin((double)a) * r0,
                 bx + (float)cos((double)a) * r1, cy + (float)sin((double)a) * r1,
                 (i % 2) ? 1.8f : 3.0f, glow, (i % 2) ? 125 : 190);
    }
    for (i = 0; i < 8; i++) {
        float a = -(float)i * 0.7854f - t * 0.55f;
        gfx_line(bx + (float)cos((double)a) * H * 0.150f, cy + (float)sin((double)a) * H * 0.150f,
                 bx + (float)cos((double)a) * H * 0.300f, cy + (float)sin((double)a) * H * 0.300f,
                 2.4f, 0x00E0D0FFu, 160);
    }
    /* 日轮里的虚空核: 竖着的白光裂隙 */
    gfx_ellipse(bx, cy, H * 0.115f, H * 0.150f, 0x00141030u, 250);
    gfx_ellipse(bx, cy, H * 0.070f, H * 0.120f, 0x00C8A8FFu, 200);
    gfx_ellipse(bx, cy, H * 0.026f, H * 0.098f, 0x00FFFFFFu, 240);

    /* ---- 3. 两侧的浮空弯刃: 真正的月牙形, 刃口朝外 ---- */
    for (k = -1; k <= 1; k += 2) {
        float ox = bx + (float)k * H * 0.410f;
        float oy = by - H * 0.545f + (float)sin((double)(t * 1.6f + k)) * H * 0.030f;
        gfx_glow(ox, oy, H * 0.16f, glow, 80);
        if (k > 0)
            crescent(ox, oy, H * 0.170f, H * 0.030f, -1.34f, 1.34f, 0x00E4D8FFu, 235);
        else
            crescent(ox, oy, H * 0.170f, H * 0.030f, 3.14159f - 1.34f, 3.14159f + 1.34f, 0x00E4D8FFu, 235);
        /* 内层的白刃 */
        if (k > 0)
            crescent(ox, oy, H * 0.170f, H * 0.011f, -1.12f, 1.12f, 0x00FFFFFFu, 235);
        else
            crescent(ox, oy, H * 0.170f, H * 0.011f, 3.14159f - 1.12f, 3.14159f + 1.12f, 0x00FFFFFFu, 235);
    }

    /* ---- 4. 腰间的轨道环 ---- */
    gfx_ring(bx, by - H * 0.400f, H * 0.230f, H * 0.252f, 0x00C8A0FFu, 150);
    gfx_ring(bx, by - H * 0.400f, H * 0.265f, H * 0.278f, 0x007A5ACCU, 100);
    for (i = 0; i < 3; i++) {
        float a = t * 1.2f + (float)i * 2.094f;
        float ox = bx + (float)cos((double)a) * H * 0.252f;
        float oy = by - H * 0.400f + (float)sin((double)a) * H * 0.252f * 0.34f;
        gfx_glow(ox, oy, H * 0.070f, 0x00E0D0FFu, 140);
        gfx_circle(ox, oy, H * 0.020f, 0x00FFFFFFu, 235);
    }

    /* ---- 5. 虚空之躯: 上窄下宽, 下摆化成破布 ---- */
    pk[0] = bx - H * 0.165f; pk[1] = by;
    pk[2] = bx - H * 0.150f; pk[3] = by - H * 0.180f;
    pk[4] = bx - H * 0.105f; pk[5] = by - H * 0.400f;
    pk[6] = bx - H * 0.092f; pk[7] = by - H * 0.590f;
    pk[8] = bx - H * 0.058f; pk[9] = by - H * 0.680f;
    pk[10] = bx;              pk[11] = by - H * 0.730f;
    pk[12] = bx + H * 0.058f; pk[13] = by - H * 0.680f;
    pk[14] = bx + H * 0.092f; pk[15] = by - H * 0.590f;
    pk[16] = bx + H * 0.105f; pk[17] = by - H * 0.400f;
    pk[18] = bx + H * 0.150f; pk[19] = by - H * 0.180f;
    pk[20] = bx + H * 0.165f; pk[21] = by;
    gfx_poly(pk, 11, robe, 253);
    /* 中间一道受光的亮面 */
    pk[0] = bx - H * 0.055f; pk[1] = by - H * 0.660f;
    pk[2] = bx + H * 0.030f; pk[3] = by - H * 0.660f;
    pk[4] = bx + H * 0.070f; pk[5] = by - H * 0.060f;
    pk[6] = bx - H * 0.060f; pk[7] = by - H * 0.060f;
    gfx_poly(pk, 4, robeHi, 170);
    /* 两侧的紫边 */
    gfx_line(bx - H * 0.105f, by - H * 0.660f, bx - H * 0.150f, by - H * 0.120f, 2.0f, rim, 175);
    gfx_line(bx + H * 0.105f, by - H * 0.660f, bx + H * 0.150f, by - H * 0.120f, 2.0f, rim, 175);
    /* 下摆: 五条垂进虚空的布 */
    cloth_strip(bx - H * 0.130f, by - H * 0.130f, H * 0.220f, 4.8f, -0.12f, 0x000A0614u, 230, t, 0.3f);
    cloth_strip(bx - H * 0.060f, by - H * 0.060f, H * 0.260f, 4.2f, -0.03f, 0x000A0614u, 220, t, 1.5f);
    cloth_strip(bx + H * 0.010f, by - H * 0.050f, H * 0.280f, 4.2f, 0.02f, 0x000A0614u, 220, t, 2.2f);
    cloth_strip(bx + H * 0.075f, by - H * 0.080f, H * 0.240f, 4.2f, 0.08f, 0x000A0614u, 220, t, 3.3f);
    cloth_strip(bx + H * 0.135f, by - H * 0.140f, H * 0.210f, 4.8f, 0.12f, 0x000A0614u, 230, t, 4.4f);

    /* ---- 6. 胸口的虚空核 ---- */
    gfx_glow(bx, by - H * 0.500f, H * 0.230f, 0x00A070FFu, 140);
    gfx_ring(bx, by - H * 0.500f, H * 0.078f, H * 0.095f, 0x00C8A0FFu, 215);
    gfx_ring(bx, by - H * 0.500f, H * 0.042f, H * 0.055f, 0x00F0E4FFu, 225);
    gfx_circle(bx, by - H * 0.500f, H * 0.022f, 0x00FFFFFFu, 250);
    /* 从核里垂下来的四条光丝 */
    for (i = -1; i <= 2; i++) {
        float sx = bx + (float)i * H * 0.045f;
        gfx_line(bx, by - H * 0.500f, sx, by - H * 0.330f, 1.4f, 0x00C8A8FFu, 110);
    }

    /* ---- 7. 浮空的双手: 掌心朝下, 指尖垂着紫光 ---- */
    for (k = -1; k <= 1; k += 2) {
        float hx = bx + (float)k * H * 0.300f + (float)sin((double)(t * 1.4f + k)) * H * 0.020f;
        float hy = by - H * 0.470f + (float)sin((double)(t * 2.0f + k)) * H * 0.028f;
        gfx_glow(hx, hy, H * 0.160f, 0x009060E0u, 100);
        gfx_circle(hx, hy, H * 0.058f, 0x00140F24u, 252);
        gfx_circle(hx, hy, H * 0.040f, 0x00E8E0F4u, 215);
        for (i = 0; i < 4; i++) {
            float fa = (float)(i - 1.5f) * 0.30f;
            gfx_line(hx, hy, hx + (float)k * H * 0.026f + fa * H * 0.110f, hy + H * 0.105f,
                     2.8f, 0x00D8C0FFu, 215);
            gfx_line(hx + (float)k * H * 0.026f + fa * H * 0.110f, hy + H * 0.105f,
                     hx + (float)k * H * 0.030f + fa * H * 0.120f, hy + H * 0.145f,
                     1.6f, 0x00B98CFFu, 155);
        }
    }

    /* ---- 8. 三眼面具 + 白发 ---- */
    draw_mask(bx, by - H * 0.830f, H * 0.185f, 1, glow);
    draw_hair(bx, by - H * 0.870f, H * 0.230f, t, 0x00E8E6F4u);

    /* ---- 9. 升腾的虚空粒子 ---- */
    for (i = 0; i < 10; i++) {
        float px = bx + (float)sin((double)(t * 0.6f + (float)i * 1.6f)) * H * 0.40f;
        float py = by - H * 0.20f - (float)i * H * 0.090f
                 + (float)cos((double)(t * 1.8f + (float)i)) * H * 0.014f;
        gfx_glow(px, py, H * 0.028f, 0x00A070FFu, 80);
        gfx_circle(px, py, H * 0.008f, 0x00F0E8FFu, 210);
    }
}

/* ---------------- 巨钟(第三阶段过场的布景) ----------------
   by = 钟口(钟的底), H = 钟高, fade = 0 完全可见 / 1 完全沉没。
   青铜黑的钟身 + 钟口金环 + 钟顶吊环 + 一排符文菱 + 钟身光脊。 */
void boss_draw_bell(float bx, float by, float H, float t, float fade)
{
    float pk[16];
    int i;
    int a;
    unsigned int bronze = 0x00241C30u, bronzeHi = 0x004A3A5Eu, rim = 0x00C8A060u;
    if (fade >= 1.0f) return;
    a = (int)(255.0f * (1.0f - fade));

    /* 钟上方的垂直光柱: 降临时的轨迹, 落定后变成淡淡的光晕 */
    gfx_rect_a(bx - H * 0.30f, by - H * 2.4f, H * 0.60f, H * 1.8f, 0x008060E0u,
               (int)(26.0f * (1.0f - fade)));

    /* 钟顶吊环 */
    gfx_ring(bx, by - H * 0.66f, H * 0.09f, H * 0.13f, bronzeHi, a);

    /* 钟身: 穹顶 + 外张的钟口 */
    pk[0] = bx - H * 0.16f;  pk[1] = by - H * 0.62f;
    pk[2] = bx - H * 0.30f;  pk[3] = by - H * 0.34f;
    pk[4] = bx - H * 0.34f;  pk[5] = by - H * 0.10f;
    pk[6] = bx - H * 0.42f;  pk[7] = by;
    pk[8] = bx + H * 0.42f;  pk[9] = by;
    pk[10] = bx + H * 0.34f; pk[11] = by - H * 0.10f;
    pk[12] = bx + H * 0.30f; pk[13] = by - H * 0.34f;
    pk[14] = bx + H * 0.16f; pk[15] = by - H * 0.62f;
    gfx_poly(pk, 8, bronze, a);

    /* 钟面光脊: 左亮右暗两条 */
    gfx_line(bx - H * 0.20f, by - H * 0.54f, bx - H * 0.27f, by - H * 0.10f, 3.0f, bronzeHi, a * 3 / 5);
    gfx_line(bx + H * 0.14f, by - H * 0.56f, bx + H * 0.21f, by - H * 0.12f, 2.0f, bronzeHi, a * 9 / 20);

    /* 钟口金环 + 探出的钟舌 */
    gfx_rect_a(bx - H * 0.42f, by - H * 0.05f, H * 0.84f, H * 0.05f, rim, a * 4 / 5);
    gfx_circle(bx, by + H * 0.02f, H * 0.06f, 0x00100C18u, a);

    /* 钟身符文: 五颗紫光菱, 随时间微微呼吸 */
    for (i = -2; i <= 2; i++) {
        float rx = bx + (float)i * H * 0.13f;
        float ry = by - H * 0.24f + (float)(i * i) * H * 0.014f;
        float pu = 1.0f + 0.15f * (float)sin((double)(t * 2.2f + (float)i));
        gfx_diamond(rx, ry, H * 0.026f * pu, 0x00B080FFu, a * 3 / 4);
    }

    /* 钟口流出的紫晕 */
    gfx_glow(bx, by - H * 0.10f, H * 0.55f, 0x009060E0u, (int)(50.0f * (1.0f - fade)));
}
