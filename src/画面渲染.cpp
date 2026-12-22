/* prj1: source file "prj1120.cpp"
   contains cam_follow(), bg_draw(), fg_draw()
   相机与背景: 世界坐标 = 逻辑坐标 + 相机偏移(横版卷轴的核心公式);
   背景按不同视差系数分层(0.04 ~ 1.25), 形成纵深。
   全部程序化绘制, 不用一张图片素材。
*/
#include "prj1a.h"
#include "prj1b.h"

static float camX = 0.0f;
static float camY = 0.0f;
static float shakeX = 0.0f;
static float shakeY = 0.0f;

float cam_x(void) { return camX + shakeX; }
float cam_y(void) { return camY + shakeY; }

void cam_set(float x, float y)
{
    camX = x; camY = y;
}

void cam_follow(float dt)
{
    Player* p = &g_player;
    float targetX;
    float lookahead;
    float k;
    float maxX;

    lookahead = (float)p->face * 100.0f + clampf(p->vx * 0.15f, -46.0f, 46.0f);   /* 速度前瞻封顶, 免得连冲时镜头来回甩 */
    targetX = p->x - SCR_W * 0.5f + lookahead;
    maxX = g_room->width - SCR_W;
    if (maxX < 0.0f) maxX = 0.0f;
    targetX = clampf(targetX, 0.0f, maxX);

    k = 1.0f - (float)pow(0.0025, (double)dt);   /* 帧率无关的指数平滑 */
    camX += (targetX - camX) * k;
    camX = clampf(camX, 0.0f, maxX);

    if (g_shake > 0.0f) {
        g_shake -= dt * 42.0f;
        if (g_shake < 0.0f) g_shake = 0.0f;
    }
    shakeX = (rnd01() - 0.5f) * g_shake;
    shakeY = (rnd01() - 0.5f) * g_shake * 0.7f;

    /* 低频震屏(巨钟砸地): 两条不同频率的正弦叠加 —— 噪点式的 g_shake 像"手抖",
       正弦才像"地在晃"; 两者叠在一起, 砸下去那一刻既有冲击又有余震。 */
    if (g_quake > 0.0f) {
        g_quake -= dt * 4.2f;
        if (g_quake < 0.0f) g_quake = 0.0f;
        shakeX += (float)sin((double)g_time * 31.0) * g_quake;
        shakeY += (float)sin((double)g_time * 43.0 + 1.1) * g_quake * 0.85f;
    }
}

/* 确定性伪随机, 保证背景每次运行长得一样 */
float hashf(int i)
{
    unsigned int x = (unsigned int)i * 2654435761u;
    x ^= x >> 15;
    x *= 2246822519u;
    x ^= x >> 13;
    return (float)(x & 0xFFFF) / 65535.0f;
}

/* 一座钟楼剪影: 主塔 + 双侧塔 + 尖顶 + 城垛 + 拱窗 + 窗火 */
static void castle_cluster(float sx, float baseY, float sc, unsigned int col, int a, int seed)
{
    float w = (110.0f + hashf(seed) * 60.0f) * sc;
    float h = (250.0f + hashf(seed + 1) * 170.0f) * sc;
    float tw = w * 0.30f;
    float th = h * 1.30f;
    float pk[8];
    int i;

    /* 主塔 */
    gfx_rect_a(sx - w * 0.5f, baseY - h, w, h, col, a);
    /* 屋顶: 尖顶 / 平顶城垛 / 圆穹 三种变化, 避免一排三角形 */
    {
        float kind = hashf(seed + 5);
        if (kind < 0.62f) {
            pk[0] = sx - w * 0.56f; pk[1] = baseY - h;
            pk[2] = sx;             pk[3] = baseY - h - (110.0f + hashf(seed + 4) * 60.0f) * sc;
            pk[4] = sx + w * 0.56f; pk[5] = baseY - h;
            gfx_poly(pk, 3, col, a);
            gfx_line(sx, pk[3], sx, pk[3] - 40.0f * sc, 2.5f * sc, col, a);
        } else if (kind < 0.85f) {
            int k;
            for (k = 0; k < 4; k++)
                gfx_rect_a(sx - w * 0.5f + (float)k * w / 3.6f, baseY - h - 16.0f * sc,
                           w / 7.2f, 16.0f * sc, col, a);
        } else {
            gfx_circle(sx, baseY - h, w * 0.40f, col, a);
            gfx_line(sx, baseY - h - w * 0.40f, sx, baseY - h - w * 0.62f, 2.5f * sc, col, a);
        }
    }

    /* 双侧塔 */
    gfx_rect_a(sx - w * 0.5f - tw * 0.9f, baseY - th * 0.92f, tw, th * 0.92f, col, a);
    gfx_rect_a(sx + w * 0.5f - tw * 0.1f, baseY - th * 0.78f, tw, th * 0.78f, col, a);
    pk[0] = sx - w * 0.5f - tw * 0.9f; pk[1] = baseY - th * 0.92f;
    pk[2] = sx - w * 0.5f - tw * 0.4f; pk[3] = baseY - th * 1.04f;
    pk[4] = sx - w * 0.5f + tw * 0.1f; pk[5] = baseY - th * 0.92f;
    gfx_poly(pk, 3, col, a);
    pk[0] = sx + w * 0.5f - tw * 0.1f; pk[1] = baseY - th * 0.78f;
    pk[2] = sx + w * 0.5f + tw * 0.4f; pk[3] = baseY - th * 0.90f;
    pk[4] = sx + w * 0.5f + tw * 0.9f; pk[5] = baseY - th * 0.78f;
    gfx_poly(pk, 3, col, a);

    /* 城垛 */
    for (i = 0; i < 6; i++)
        gfx_rect_a(sx - w * 0.5f + (float)i * w / 5.4f, baseY - h - 10.0f * sc,
                   w / 10.0f, 10.0f * sc, col, a);

    /* 飞扶壁(斜撑), 拉出哥特感 */
    for (i = 0; i < 3; i++) {
        float fx = sx - w * 0.5f + (float)i * w * 0.34f;
        gfx_line(fx, baseY - h * 0.22f, fx + 26.0f * sc, baseY - h * 0.62f, 3.0f * sc, col, a);
    }

    /* 窗火: 细长竖条, 成列分布, 亮度压低 —— 太亮会变成飘着的碎片 */
    for (i = 0; i < 6; i++) {
        float wx = sx - w * 0.30f + hashf(seed + 10 + i) * w * 0.60f;
        float wy = baseY - h * (0.28f + hashf(seed + 20 + i) * 0.55f);
        float ww = (2.0f + hashf(seed + 30 + i) * 1.6f) * sc;
        gfx_rect_a(wx, wy, ww, ww * 2.6f, 0x00FFB060u, 62 + (int)(hashf(seed + i) * 40));
    }
}

/* 尖塔群: 远景的竖直节奏 */
static void spire_band(float parallax, float baseY, float sc, unsigned int col, int a, int step, int seed)
{
    int c;
    for (c = 0; c < 16; c++) {
        int id = seed + c;
        float wx = -300.0f + (float)c * (float)step + hashf(id) * 130.0f;
        float sx = wx - camX * parallax;
        float w = (30.0f + hashf(id + 3) * 40.0f) * sc;
        float h = (110.0f + hashf(id + 7) * 300.0f) * sc;
        float pk[6];
        if (sx < -220.0f || sx > SCR_W + 220.0f) continue;
        gfx_rect_a(sx - w * 0.5f, baseY - h, w, h, col, a);
        pk[0] = sx - w * 0.55f; pk[1] = baseY - h;
        pk[2] = sx;             pk[3] = baseY - h - (40.0f + hashf(id + 9) * 80.0f) * sc;
        pk[4] = sx + w * 0.55f; pk[5] = baseY - h;
        gfx_poly(pk, 3, col, a);
    }
}

/* 柔和雾带: 逐行 alpha, 三角波衰减, 没有硬边 */
static void fog_band(float y, float h, int aMax, float off)
{
    int row;
    for (row = 0; row < (int)h; row++) {
        float k = 1.0f - fabsf((float)row - h * 0.5f) / (h * 0.5f);
        int a = (int)(aMax * k * k);
        if (a > 0) gfx_rect_a(off - 160.0f, y + (float)row, SCR_W + 420.0f, 1.0f, 0x00B4C0E4u, a);
    }
}

void bg_draw(void)
{
    Room* r = g_room;
    int i;
    float moonX = 1040.0f - camX * 0.04f;
    float moonY = 150.0f;
    /* 1. 天空渐变 */
    gfx_vgrad(0, 0, SCR_W, SCR_H, r->skyTop, r->skyBot);

    /* 2. 星尘 */
    for (i = 0; i < 150; i++) {
        float sx = hashf(i) * 1600.0f - camX * 0.02f;
        float sy = hashf(i + 500) * 430.0f;
        float tw = 0.45f + 0.55f * (float)sin((double)(g_time * 1.4f + (float)i));
        int a = (int)(tw * (r->dark ? 110 : 155));
        if (sx < 0.0f || sx > SCR_W) continue;
        gfx_circle(sx, sy, hashf(i + 900) * 1.7f + 0.4f, 0x00E8ECFFu, a);
    }

    /* 3. 远景尖塔(视差 0.10): 压得很低, 把月亮让出来 */
    spire_band(0.10f, 700.0f, 1.20f, 0x000E1530u, 190, 200, 11);
    fog_band(240.0f, 90.0f, 10, -camX * 0.12f);

    /* 4. 月亮与光晕(画在远景之上, 保证圆盘完整) */
    gfx_glow(moonX, moonY, 330.0f, 0x00FFE0B0u, 26);
    gfx_glow(moonX, moonY, 200.0f, 0x00FFE8C8u, 36);
    gfx_circle(moonX, moonY, 84.0f, 0x00FBF0D8u, 250);
    gfx_circle(moonX - 20.0f, moonY - 16.0f, 28.0f, 0x00F0E4C4u, 45);
    gfx_circle(moonX + 26.0f, moonY + 20.0f, 19.0f, 0x00EADCB8u, 38);
    gfx_ring(moonX, moonY, 88.0f, 92.0f, 0x00FFE8C0u, 30);

    /* 5. 中景钟楼(视差 0.22): 实心剪影, 才镇得住画面 */
    for (i = 0; i < 9; i++) {
        float wx = -260.0f + (float)i * 430.0f;
        float sx = wx - camX * 0.22f;
        if (sx < -300.0f || sx > SCR_W + 300.0f) continue;
        castle_cluster(sx, 672.0f, 1.05f, 0x00080D1Cu, 250, i * 17 + 3);
    }
    /* 6. 近景废墟(视差 0.45) */
    for (i = 0; i < 8; i++) {
        float wx = -220.0f + (float)i * 480.0f;
        float sx = wx - camX * 0.45f;
        if (sx < -280.0f || sx > SCR_W + 280.0f) continue;
        castle_cluster(sx, 724.0f, 0.80f, 0x00040710u, 255, i * 29 + 41);
    }

    /* 7. 雾 */
    fog_band(320.0f, 140.0f, 16, (float)sin((double)(g_time * 0.18f)) * 60.0f - camX * 0.30f);
    fog_band(470.0f, 170.0f, 22, (float)sin((double)(g_time * 0.13f + 2.0f)) * 90.0f - camX * 0.42f);
    fog_band(610.0f, 110.0f, 26, -camX * 0.55f);

    /* 8. 空气中的浮尘 */
    for (i = 0; i < 40; i++) {
        float dx = hashf(i + 700) * 1400.0f - camX * 0.8f;
        float dy = hashf(i + 800) * 640.0f + 40.0f;
        float drift = (float)sin((double)(g_time * 0.6f + (float)i)) * 10.0f;
        if (dx < -20.0f || dx > SCR_W + 20.0f) continue;
        gfx_circle(dx + drift, dy, 1.2f, 0x00DCE4FFu, 40 + (int)(hashf(i) * 40));
    }

    /* 9. BOSS 房间: 悬在空中的巨钟, 这是"钟楼"的戏眼 */
    if (r->hasBoss) {
        float bx = 800.0f - camX * 0.80f;
        float topY = 8.0f;
        float botY = 296.0f;
        float t = g_time;
        float pk[10];
        /* 吊链 */
        gfx_line(bx - 46.0f, -20.0f, bx - 46.0f, topY + 6.0f, 3.0f, 0x00141822u, 240);
        gfx_line(bx + 46.0f, -20.0f, bx + 46.0f, topY + 6.0f, 3.0f, 0x00141822u, 240);
        /* 钟体: 上窄下宽 */
        pk[0] = bx - 44.0f; pk[1] = topY;
        pk[2] = bx - 86.0f; pk[3] = botY - 18.0f;
        pk[4] = bx + 86.0f; pk[5] = botY - 18.0f;
        pk[6] = bx + 44.0f; pk[7] = topY;
        gfx_poly(pk, 4, 0x000C0A18u, 252);
        /* 钟腰箍 */
        gfx_rect_a(bx - 70.0f, topY + 96.0f, 140.0f, 7.0f, 0x00323A58u, 200);
        /* 钟口(加厚的沿) */
        gfx_rect_a(bx - 92.0f, botY - 18.0f, 184.0f, 20.0f, 0x000C0A18u, 252);
        gfx_rect_a(bx - 92.0f, botY - 18.0f, 184.0f, 4.0f, 0x00464E70u, 225);
        /* 左侧月光轮廓 */
        gfx_line(bx - 44.0f, topY + 4.0f, bx - 84.0f, botY - 22.0f, 2.0f, 0x004E5C84u, 130);
        /* 钟口内的微光 */
        gfx_glow(bx, botY, 80.0f, 0x00C08040u, (int)(26 + 10.0f * sin((double)(t * 1.2f))));
        /* 钟舌 */
        gfx_line(bx, botY - 2.0f, bx + (float)sin((double)(t * 0.8f)) * 10.0f, botY + 34.0f,
                 5.0f, 0x001A1622u, 245);
        gfx_circle(bx + (float)sin((double)(t * 0.8f)) * 10.0f, botY + 36.0f, 10.0f, 0x001A1622u, 245);
    }
}

/* 主菜单背景: 相机固定在城外, 只画背景层 */
void title_bg(void)
{
    camX = 300.0f;
    camY = 0.0f;
    shakeX = 0.0f;
    shakeY = 0.0f;
    bg_draw();
    fg_draw();
}

/* 前景: 枯藤、垂帘、暗角 —— 把画面"框"起来 */
static void vine(float x0, float len, float ph, float dir)
{
    float y = -12.0f;
    float x = x0;
    float sway = (float)sin((double)(g_time * 0.7f + ph)) * 9.0f;
    int seg;
    for (seg = 0; seg < 7; seg++) {
        float y2 = y + len / 7.0f;
        float x2 = x0 + sway * (float)seg / 7.0f + (float)sin((double)(seg * 0.9f + ph)) * 3.0f * dir;
        gfx_line(x, y, x2, y2, 5.0f - (float)seg * 0.45f, 0x0003080Eu, 240);
        if (seg == 3 || seg == 5) {
            gfx_line(x2, y2, x2 + 16.0f * dir, y2 + 12.0f, 1.5f, 0x0003080Eu, 200);
            gfx_circle(x2 + 18.0f * dir, y2 + 14.0f, 3.5f, 0x0003080Eu, 190);
        }
        x = x2; y = y2;
    }
    gfx_circle(x, y + 4.0f, 5.0f, 0x0003080Eu, 210);
}

void fg_draw(void)
{
    int i;

    /* 左右垂下的枯藤(只用 3 根, 贴在画面最外侧) */
    vine(14.0f, 210.0f, 0.0f, 1.0f);
    vine(46.0f, 150.0f, 1.7f, 1.0f);
    vine(SCR_W - 26.0f, 190.0f, 0.9f, -1.0f);
    vine(SCR_W - 58.0f, 130.0f, 2.4f, -1.0f);

    /* 画面暗角 */
    for (i = 0; i < 70; i++) {
        int a = (int)((70 - i) * 2.2f);
        gfx_rect_a(0, (float)i, SCR_W, 1.0f, 0x00000000u, a);
        gfx_rect_a(0, (float)(SCR_H - 1 - i), SCR_W, 1.0f, 0x00000000u, a);
        gfx_rect_a((float)i, 0, 1.0f, SCR_H, 0x00000000u, a);
        gfx_rect_a((float)(SCR_W - 1 - i), 0, 1.0f, SCR_H, 0x00000000u, a);
    }
}
