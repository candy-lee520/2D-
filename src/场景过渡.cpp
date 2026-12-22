/* prj1130.cpp —— 转场演出模块
   《终焉之境》THE ENDING LANDS
   把"场景与场景之间怎么过渡"集中到一个文件里, 共四组功能:

   1. 转场幕帘 trans_*   过门换房间时不再"啪"地一下换图:
        幕帘从左侧扫过来盖住全屏 -> 在全遮的瞬间切换房间 ->
        幕帘继续向右撤开, 露出新房间。幕帘前缘带一条金色细线和
        几级羽化, 看起来像一层黑纱扫过。
   2. 死亡演出 death_*   玩家倒下不再瞬间跳结算界面:
        先白闪 + 震屏 + 魂光粒子从遗体升起, 世界冻结,
        画面在约 1 秒内压暗, 然后才进结算。
   3. 区域标题 banner_*  进入新区域时, 屏幕中部淡入区域名 +
        一句副标题, 字距由松到紧, 停留后淡出(空洞骑士式)。
   4. 界面淡入 ui_fade_* 任何界面状态切换(菜单/档案/排行/地图/
        结算/游戏...)都从黑幕快速淡入, 避免生硬跳变。

   全部为结构化 C 风格, 兼容 VC++ 2010 Express。
*/
#include "prj1a.h"
#include "prj1b.h"

/* ---------- 时间常量(秒) ---------- */
#define TRANS_T_COVER   0.30f      /* 幕帘盖满全屏所需时间 */
#define TRANS_T_REVEAL  0.34f      /* 幕帘撤开所需时间 */
#define DEATH_DUR       1.05f      /* 死亡演出总时长 */
#define BANNER_DUR      3.40f      /* 区域标题停留总时长 */
#define UIFADE_SPEED    4.6f       /* 界面淡入速度: 约 0.22s 淡完 */

/* smoothstep: 起步和收尾都慢, 中段快 —— 幕帘/淡入共用 */
static float ease_ss(float t)
{
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

/* 区域标题的副标题(宽字符常量, 与 room_name_w 同一做法, 避免窄字符编码问题) */
static const wchar_t* BANNER_SUB[ROOM_MAX] = {
    L"曾经繁华的古城, 如今只剩残垣与回声。",
    L"钟声从长廊尽头传来, 一声比一声近。",
    L"守钟人在这里, 等了很多很多年。"
};

/* ================= 1. 转场幕帘 ================= */

void trans_start(int kind, int act)
{
    if (g_transOn) return;                 /* 一次只播一条幕帘 */
    g_transOn   = 1;
    g_transKind = kind;
    g_transAct  = act;
    g_transT    = 0.0f;
}

int trans_busy(void)
{
    return g_transOn;
}

/* 幕帘全遮的瞬间执行挂起的动作 */
static void trans_run_action(void)
{
    switch (g_transAct) {
    case ACT_NEXT_ROOM:
        game_enter_next_room();
        g_fade = 0.0f;      /* 露出过程交给幕帘, 不再叠加黑幕淡入 */
        break;
    default:
        break;
    }
    g_transAct = ACT_NONE;
}

void trans_step(float dt)
{
    if (!g_transOn) return;
    g_transT += dt;
    if (g_transKind == TRANS_BLACK) {
        /* 黑幕: 淡到全黑后执行动作, 再由 g_fade 负责淡入 */
        if (g_transT >= TRANS_T_COVER) {
            if (g_transAct != ACT_NONE) { trans_run_action(); g_fade = 1.0f; }
            g_transOn = 0;
        }
        return;
    }
    /* 幕帘横扫: 盖满时切房间, 然后继续向右撤开 */
    if (g_transAct != ACT_NONE && g_transT >= TRANS_T_COVER)
        trans_run_action();
    if (g_transT >= TRANS_T_COVER + TRANS_T_REVEAL)
        g_transOn = 0;
}

void trans_draw(void)
{
    float k, edge;
    int i;
    if (!g_transOn) return;

    if (g_transKind == TRANS_BLACK) {
        k = ease_ss(g_transT / TRANS_T_COVER);
        gfx_rect_a(0.0f, 0.0f, (float)SCR_W, (float)SCR_H, 0x00000000u, (int)(k * 255.0f));
        return;
    }

    if (g_transT < TRANS_T_COVER) {
        /* 覆盖阶段: 黑幕从左往右长出来, 前缘羽化 + 金线 */
        k = ease_ss(g_transT / TRANS_T_COVER);
        edge = k * ((float)SCR_W + 160.0f);
        gfx_rect_a(0.0f, 0.0f, edge, (float)SCR_H, 0x00000000u, 255);
        for (i = 0; i < 8; i++)
            gfx_rect_a(edge + (float)i * 8.0f, 0.0f, 8.0f, (float)SCR_H,
                       0x00000000u, (8 - i) * 26);
        gfx_rect_a(edge - 2.0f, 0.0f, 2.0f, (float)SCR_H, 0x00C8B488u, 130);
    } else {
        /* 撤开阶段: 黑幕整体继续右移, 左缘羽化 + 金线 */
        k = ease_ss((g_transT - TRANS_T_COVER) / TRANS_T_REVEAL);
        edge = k * ((float)SCR_W + 160.0f) - 160.0f;
        gfx_rect_a(edge, 0.0f, (float)SCR_W - edge + 4.0f, (float)SCR_H, 0x00000000u, 255);
        for (i = 0; i < 8; i++)
            gfx_rect_a(edge - (float)(i + 1) * 8.0f, 0.0f, 8.0f, (float)SCR_H,
                       0x00000000u, (8 - i) * 26);
        gfx_rect_a(edge, 0.0f, 2.0f, (float)SCR_H, 0x00C8B488u, 130);
    }
}

/* ================= 2. 死亡演出 ================= */

void death_start(void)
{
    if (g_dying) return;
    g_dying  = 1;
    g_deathT = 0.0f;
    fx_hitstop(0.22f);                     /* 先顿一下, 让"倒下"这一刻被看见 */
    fx_shake(16.0f);
    fx_burst(g_player.x, g_player.y - g_player.h * 0.5f, 26, 0x00E8F0FFu, 300.0f);
    fx_ring_burst(g_player.x, g_player.y - g_player.h * 0.5f, 14, 0x00C0D8FFu);
}

int death_active(void)
{
    return g_dying;
}

void death_cancel(void)
{
    g_dying  = 0;
    g_deathT = 0.0f;
}

void death_step(float dt)
{
    if (!g_dying) return;
    g_deathT += dt;
    /* 前 0.55 秒: 魂光粒子不断从倒下的位置升起 */
    if (g_deathT < 0.55f && rnd01() < 0.55f)
        fx_burst(g_player.x + (rnd01() - 0.5f) * 26.0f,
                 g_player.y - 20.0f - rnd01() * 30.0f,
                 2, 0x00DCE8FFu, 90.0f);
    if (g_deathT >= DEATH_DUR) {
        g_dying = 0;
        game_finish(R_DEAD);               /* 演出结束才写档案、进结算 */
    }
}

void death_draw(void)
{
    float k;
    if (!g_dying) return;
    /* 倒下瞬间的白闪 */
    if (g_deathT < 0.07f)
        gfx_rect_a(0.0f, 0.0f, (float)SCR_W, (float)SCR_H, 0x00FFFFFFu,
                   (int)(160.0f * (1.0f - g_deathT / 0.07f)));
    /* 紧随其后的一抹暗红余韵 */
    if (g_deathT < 0.35f)
        gfx_rect_a(0.0f, 0.0f, (float)SCR_W, (float)SCR_H, 0x00A02030u,
                   (int)(70.0f * (1.0f - g_deathT / 0.35f)));
    /* 画面缓缓沉入黑暗 */
    k = ease_ss(g_deathT / 0.85f);
    gfx_rect_a(0.0f, 0.0f, (float)SCR_W, (float)SCR_H, 0x00000000u, (int)(k * 245.0f));
}

/* ================= 3. 区域标题横幅 ================= */

/* 区域副标题也供地图界面的"当前区域卡"使用, 开一个只读入口 */
const wchar_t* room_sub_w(int idx)
{
    if (idx < 0 || idx >= ROOM_MAX) return L"";
    return BANNER_SUB[idx];
}

void banner_show(int roomIdx)
{
    if (roomIdx < 0 || roomIdx >= ROOM_MAX) return;
    g_bannerRoom = roomIdx;
    g_bannerT    = BANNER_DUR;
}

void banner_step(float dt)
{
    if (g_bannerT > 0.0f) {
        g_bannerT -= dt;
        if (g_bannerT < 0.0f) g_bannerT = 0.0f;
    }
}

void banner_draw(void)
{
    const wchar_t* nm;
    wchar_t ch[2];
    float life, u, y, gap, total, x;
    unsigned int col, sub;
    int i, n, cw;

    if (g_bannerT <= 0.0f) return;
    life = BANNER_DUR - g_bannerT;                 /* 已播放时间 */
    u = ease_ss(life / 0.55f);                     /* 淡入 */
    if (g_bannerT < 0.90f) u = ease_ss(g_bannerT / 0.90f);   /* 淡出 */
    if (u <= 0.02f) return;

    nm  = room_name_w(g_bannerRoom);
    n   = (int)wcslen(nm);
    y   = 252.0f - (1.0f - u) * 14.0f;             /* 淡入时从下往上浮一点 */
    gap = 8.0f + (1.0f - u) * 26.0f;               /* 字距由松到紧 */
    col = mix_color(0x00060A14u, 0x00F2E8D2u, u);
    sub = mix_color(0x00060A14u, 0x009AA0B8u, u);

    /* 量总宽: 逐字宽 + 字距 */
    total = 0.0f;
    for (i = 0; i < n; i++) {
        ch[0] = nm[i]; ch[1] = 0;
        total += (float)gfx_text_w(ch, 40, 1);
    }
    total += gap * (float)(n - 1);
    x = (float)SCR_W * 0.5f - total * 0.5f;

    /* 顶部的菱形徽记 + 两侧细线 */
    gfx_diamond((float)SCR_W * 0.5f, y - 30.0f, 6.0f, col, (int)(200.0f * u));
    gfx_rect_a((float)SCR_W * 0.5f - 330.0f * u, y + 62.0f, 260.0f * u, 1.5f, col, (int)(110.0f * u));
    gfx_rect_a((float)SCR_W * 0.5f + 70.0f * u, y + 62.0f, 260.0f * u, 1.5f, col, (int)(110.0f * u));

    /* 区域名: 逐字绘制以做出字距动画 */
    for (i = 0; i < n; i++) {
        ch[0] = nm[i]; ch[1] = 0;
        cw = gfx_text_w(ch, 40, 1);
        gfx_text((int)x, (int)y, ch, 40, col, 1);
        x += (float)cw + gap;
    }

    /* 副标题 */
    gfx_text_c(SCR_W / 2, (int)(y + 76.0f), BANNER_SUB[g_bannerRoom], 16, sub, 0);
}

/* ================= 4. 界面切换淡入 ================= */

void ui_fade_frame(float dt)
{
    if (g_state != g_uiLastState) {
        /* 暂停/对话有自己的开合动画, 不叠加黑幕, 避免闪一下 */
        int skip = (g_state == S_PAUSE || g_uiLastState == S_PAUSE ||
                    g_state == S_TALK  || g_uiLastState == S_TALK);
        g_uiLastState = g_state;
        if (!skip) g_uiFade = 1.0f;
    }
    if (g_uiFade > 0.0f) {
        g_uiFade -= dt * UIFADE_SPEED;
        if (g_uiFade < 0.0f) g_uiFade = 0.0f;
    }
}

void ui_fade_draw(void)
{
    if (g_uiFade > 0.0f)
        gfx_rect_a(0.0f, 0.0f, (float)SCR_W, (float)SCR_H, 0x00000000u,
                   (int)(g_uiFade * g_uiFade * 255.0f));
}
