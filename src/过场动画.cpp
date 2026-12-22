/* prj1: source file "prj1040.cpp"
   contains cutscene_start(), cutscene_step(), cutscene_draw(), cutscene_key()
   过场动画: 打完第二关、走进通往 BOSS 的门时, 先播三格漫画, 播完再进 BOSS 关。
   画面是"黑框 + 漫画格": 整屏铺黑, 图片装在正中的画框里。
   每一格都停下来等玩家按任意键; 换格时前一张慢慢消失、后一张慢慢显现。
   全工程只有这里用到图片素材: PNG 由平台层 plat_load_png() 解码成像素
   (见 prj1010.cpp), 这里只负责计时、贴像素、画框和按键。
*/
#include "prj1a.h"
#include "prj1b.h"

/* ---------- 可调参数 ---------- */
#define CUT_N         3            /* 一共几格 */
#define CUT_PW        1040         /* 单格画面宽(像素), 16:9 */
#define CUT_PH        585          /* 单格画面高 */
#define CUT_PX        120          /* 画面左上角在屏幕上的位置 */
#define CUT_PY        48
#define CUT_T_FADEIN  0.80f        /* 第一格从黑场慢慢显现 */
#define CUT_T_XFADE   1.20f        /* 换格: 前一张慢慢消失的同时, 后一张慢慢显现 */
#define CUT_T_FADEOUT 0.80f        /* 最后一格慢慢消失, 然后进 BOSS 关 */
#define CUT_T_LOCK    0.35f        /* 开头这段时间不响应按键: 进门时那一两下按键不算 */

#define CUT_FADEIN   0             /* 阶段编号 */
#define CUT_HOLD     1             /* 停在这一格, 等按键 */
#define CUT_XFADE    2
#define CUT_FADEOUT  3

/* 每一格: 图片文件 + 格子下方的旁白。不想要旁白, 把字符串改成 L"" 即可 */
static const char*    CUT_FILE[CUT_N] = {
    "cutscene\\panel1.png", "cutscene\\panel2.png", "cutscene\\panel3.png"
};
static const wchar_t* CUT_TEXT[CUT_N] = {
    L"钟声停在午夜。他踏过碎裂的石阶，走向钟楼之巅。",
    L"掌心贴上古老的符文 —— 门后的东西，醒了。",
    L"石门开启。守钟人，已经在门后等了千年。"
};

/* 三格的像素: 自上而下, 每格 CUT_PH 行 × CUT_PW 列。第一次播放时解码一次, 之后复用 */
static unsigned int g_cutImg[CUT_N][CUT_PH][CUT_PW];
static int   g_cutReady = 0;      /* 1 = 三张图都已解码 */
static int   g_cutNoImg = 0;      /* 1 = 找不到图片, 过场整个跳过 */
static int   g_cutPanel = 0;      /* 正在显现 / 停留的是第几格; 换格时旧的一格是它的前一张 */
static int   g_cutPhase = CUT_FADEIN;
static float g_cutT = 0.0f;       /* 当前阶段已经过了多久 */
static float g_cutAll = 0.0f;     /* 整段过场已经过了多久 */
static int   g_cutArmed[MAX_KEY]; /* 这个键松开过没有: 一直按着不放的键不算"按任意键" */

/* 慢进慢出 */
static float ease(float t)
{
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

/* 当前阶段的进度 0~1 (停留阶段没有进度) */
static float cut_progress(void)
{
    float dur = CUT_T_FADEOUT;
    if (g_cutPhase == CUT_FADEIN) dur = CUT_T_FADEIN;
    else if (g_cutPhase == CUT_XFADE) dur = CUT_T_XFADE;
    return (dur > 0.0f) ? g_cutT / dur : 1.0f;
}

/* 把第 k 格贴到屏幕上。a = 不透明度 0~255:
   a = 255 直接覆盖(整行 memcpy); a 小于 255 时和屏幕上已有的像素混合。
   所以"先画旧的一张, 再用一半透明度画新的一张"就是交叉淡入淡出。
   混色里的 /255 用恒等式 (t + 1 + (t>>8)) >> 8 代替真除法: 结果完全相同,
   但每像素省掉 3 次整数除法, 交叉淡入的 60 万像素/秒因此快了一截。 */
static void cut_blit(int k, int a)
{
    int y, i, n = CUT_PW;
    unsigned int inv;
    unsigned int* dst;
    const unsigned int* src;
    if (k < 0 || k >= CUT_N || a <= 0) return;
    inv = (unsigned int)(255 - a);
    for (y = 0; y < CUT_PH; y++) {
        dst = plat_screen() + (CUT_PY + y) * SCR_W + CUT_PX;
        src = &g_cutImg[k][y][0];
        if (a >= 255) {
            memcpy(dst, src, (size_t)n * sizeof(unsigned int));
        } else {
            for (i = 0; i < n; i++) {
                unsigned int c = src[i], d = dst[i];
                unsigned int t, r, g, b;
                t = ((c >> 16) & 0xFFu) * a + ((d >> 16) & 0xFFu) * inv;
                r = (t + 1u + (t >> 8)) >> 8;
                t = ((c >> 8) & 0xFFu) * a + ((d >> 8) & 0xFFu) * inv;
                g = (t + 1u + (t >> 8)) >> 8;
                t = (c & 0xFFu) * a + (d & 0xFFu) * inv;
                b = (t + 1u + (t >> 8)) >> 8;
                dst[i] = (r << 16) | (g << 8) | b;
            }
        }
    }
}

/* 画框: 图片外侧一圈细金线 + 四角菱形, 像一张装裱好的漫画格 */
static void cut_frame(int a)
{
    unsigned int c = 0x00C0B080u;
    int x0 = CUT_PX - 12, y0 = CUT_PY - 12;
    int x1 = CUT_PX + CUT_PW + 12, y1 = CUT_PY + CUT_PH + 12;
    gfx_rect_a((float)x0, (float)y0, (float)(x1 - x0), 2.0f, c, a);
    gfx_rect_a((float)x0, (float)(y1 - 2), (float)(x1 - x0), 2.0f, c, a);
    gfx_rect_a((float)x0, (float)y0, 2.0f, (float)(y1 - y0), c, a);
    gfx_rect_a((float)(x1 - 2), (float)y0, 2.0f, (float)(y1 - y0), c, a);
    gfx_diamond((float)(x0 + 1), (float)(y0 + 1), 7.0f, 0x00E8D8A8u, a);
    gfx_diamond((float)(x1 - 1), (float)(y0 + 1), 7.0f, 0x00E8D8A8u, a);
    gfx_diamond((float)(x0 + 1), (float)(y1 - 1), 7.0f, 0x00E8D8A8u, a);
    gfx_diamond((float)(x1 - 1), (float)(y1 - 1), 7.0f, 0x00E8D8A8u, a);
}

/* 格子下方的旁白框。底色是纯黑, 用"颜色向黑靠拢"模拟淡入淡出(gfx_text 没有透明度) */
static void cut_caption(int panel, int textA)
{
    int w, bx;
    if (CUT_TEXT[panel][0] == L'\0' || textA <= 8) return;
    w = gfx_text_w(CUT_TEXT[panel], 19, 0);
    bx = SCR_W / 2 - w / 2 - 22;
    gfx_rect_a((float)bx, 659.0f, (float)(w + 44), 1.0f, 0x00787060u, textA);
    gfx_rect_a((float)bx, 698.0f, (float)(w + 44), 1.0f, 0x00787060u, textA);
    gfx_rect_a((float)bx, 659.0f, 1.0f, 40.0f, 0x00787060u, textA);
    gfx_rect_a((float)(bx + w + 43), 659.0f, 1.0f, 40.0f, 0x00787060u, textA);
    gfx_text_c(SCR_W / 2, 667, CUT_TEXT[panel], 19,
               mix_color(0x00000000u, 0x00D8D0C0u, (float)textA / 255.0f), 0);
}

/* 过场结束: 真正进入下一间(BOSS 关) */
static void cut_finish(void)
{
    game_enter_next_room();
    g_state = S_PLAY;
}

/* 进入下一阶段; 返回 1 表示整段过场播完了 */
static int cut_next(void)
{
    g_cutT = 0.0f;
    if (g_cutPhase == CUT_HOLD) {
        if (g_cutPanel < CUT_N - 1) { g_cutPanel++; g_cutPhase = CUT_XFADE; }
        else g_cutPhase = CUT_FADEOUT;
    } else if (g_cutPhase == CUT_FADEOUT) {
        return 1;
    } else {                       /* 淡入 / 交叉淡入的途中按键: 直接切到这一张的完整画面 */
        g_cutPhase = CUT_HOLD;
    }
    return 0;
}

/* 每帧记一下哪些键是松开的。按住不放时系统会连发"按下",
   不做这一步的话, 按着方向键冲进门的瞬间过场就会自己一张张翻过去。 */
static void cut_arm_keys(void)
{
    int i;
    for (i = 0; i < MAX_KEY; i++)
        if (!key_down(i)) g_cutArmed[i] = 1;
}

/* 这些不算"任意键": 游戏自己的热键(F11 / Alt+Enter 全屏、F12 截图)和单独按下的修饰键 */
static int cut_is_hotkey(int vk)
{
    if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU) return 1;
    if (vk == VK_F11 || vk == VK_F12) return 1;
    if (vk == VK_RETURN && key_down(VK_MENU)) return 1;
    return 0;
}

int cutscene_start(void)
{
    int i;
    if (g_cutNoImg) return 0;
    if (!g_cutReady) {
        /* 解码三张图要花零点几秒: 先铺一帧纯黑显示出来再解码, 看不出停顿 */
        gfx_clear(0x00000000u);
        plat_present();
        for (i = 0; i < CUT_N; i++) {
            if (!plat_load_png(CUT_FILE[i], CUT_PW, CUT_PH, &g_cutImg[i][0][0])) {
                g_cutNoImg = 1;
                return 0;
            }
        }
        /* 解码后一次性抹掉 alpha 位: 之后整行覆盖可以直接 memcpy */
        for (i = 0; i < CUT_N; i++) {
            int j, total = CUT_PW * CUT_PH;
            unsigned int* px = &g_cutImg[i][0][0];
            for (j = 0; j < total; j++) px[j] &= 0x00FFFFFFu;
        }
        g_cutReady = 1;
    }
    g_cutPanel = 0;
    g_cutPhase = CUT_FADEIN;
    g_cutT = 0.0f;
    g_cutAll = 0.0f;
    memset(g_cutArmed, 0, sizeof(g_cutArmed));     /* 开头所有键都要先松开一次 */
    g_state = S_CUT;
    return 1;
}

void cutscene_step(float dt)
{
    g_cutAll += dt;
    if (g_state != S_CUT) return;
    cut_arm_keys();
    if (g_cutPhase == CUT_HOLD) return;            /* 停在这一格, 等玩家按键 */
    g_cutT += dt;
    if (cut_progress() < 1.0f) return;
    g_cutT = 0.0f;
    if (g_cutPhase == CUT_FADEOUT) cut_finish();   /* 最后一张淡出完了: 进 BOSS 关 */
    else g_cutPhase = CUT_HOLD;
}

/* 停在某一张时按任意键 → 下一张(最后一张 → 淡出后进 BOSS 关) */
void cutscene_key(int vk)
{
    if (g_state != S_CUT || vk <= 0) return;
    if (g_cutAll < CUT_T_LOCK) return;
    if (!g_cutArmed[vk] || cut_is_hotkey(vk)) return;
    g_cutArmed[vk] = 0;                            /* 要再松开一次才能再算数 */
    if (cut_next()) cut_finish();
}

void cutscene_draw(void)
{
    int   i, a = 255;
    int   cur = g_cutPanel, old = g_cutPanel - 1;  /* 换格时: cur = 正在显现的新一格, old = 正在消失的旧一格 */
    float k, u;

    gfx_clear(0x00000000u);                        /* 黑框: 整屏铺黑, 漫画格放在正中 */

    k = ease(cut_progress());
    switch (g_cutPhase) {
    case CUT_FADEIN:                               /* 第一格: 从黑场慢慢显现 */
        cut_blit(cur, (int)(k * 255.0f));
        a = (int)(k * 255.0f);
        break;
    case CUT_XFADE:                                /* 换格: 旧的一张留在下面, 新的一张带着透明度盖上来 */
        cut_blit(old, 255);
        cut_blit(cur, (int)(k * 255.0f));
        break;
    case CUT_FADEOUT:                              /* 最后一张: 慢慢隐入黑场 */
        cut_blit(cur, 255);
        gfx_rect_a((float)CUT_PX, (float)CUT_PY, (float)CUT_PW, (float)CUT_PH,
                   0x00000000u, (int)(k * 255.0f));
        a = (int)((1.0f - k) * 255.0f);
        break;
    default:                                       /* CUT_HOLD: 完整显示, 等按键 */
        cut_blit(cur, 255);
        break;
    }
    cut_frame(a);

    /* 旁白: 换格时旧旁白在前半段淡出, 新旁白在后半段淡入 */
    {
        int textPanel = cur, textA = a;
        if (g_cutPhase == CUT_XFADE) {
            if (k < 0.5f) { textPanel = old; textA = (int)((1.0f - k * 2.0f) * 255.0f); }
            else          { textPanel = cur; textA = (int)((k * 2.0f - 1.0f) * 255.0f); }
        }
        cut_caption(textPanel, textA);
    }

    /* 顶部一栏: 左边目的地, 中间页码(三个菱形, 当前格亮), 右边按键提示 */
    gfx_text(CUT_PX - 12, 10, L"钟 楼 之 巅", 14,
             mix_color(0x00000000u, 0x00888070u, (float)a / 255.0f), 0);
    for (i = 0; i < CUT_N; i++) {
        int on = (i == cur);
        gfx_diamond((float)(SCR_W / 2 + (i - (CUT_N - 1) / 2) * 26), 21.0f,
                    on ? 7.0f : 4.5f, 0x00E8D8A8u, (on ? 235 : 90) * a / 255);
    }
    u = ease((g_cutAll - CUT_T_LOCK) / 0.40f) * (float)a / 255.0f;
    if (u > 0.03f)
        gfx_text_r(CUT_PX + CUT_PW + 12, 11,
                   (cur >= CUT_N - 1) ? L"按任意键  进入钟楼之巅" : L"按任意键  显示下一张",
                   13, mix_color(0x00000000u, 0x00787888u, u), 0);
}
