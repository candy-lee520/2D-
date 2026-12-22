/* prj1: source file "prj1050.cpp"
   contains interact_reset(), interact_step(), interact_draw(), talk_step(), talk_draw(), talk_key()
   场景互动: 关卡里放着书台 / 石碑这样的"场景物件", 旅人一碰到就进入对话(S_TALK):
   先打字机式显示一段剧情文字, 然后给出两个选项, 选哪个就得到哪个,
   习得技能的一瞬间播放与这个技能对应的特效, 对话结束后回到游戏。
   技能本身的操作与判定(蓄力斩 / 二段跳)在 prj1200.cpp, 这里只管"互动与习得"。
*/
#include "prj1a.h"
#include "prj1b.h"

#define SK_HP       4            /* 临时编号: 对话选项"生命上限 +1", 不是技能 */

typedef struct tagSpot {
    int   room;                  /* 在哪个房间 */
    float x, y;                  /* 物件脚底中心(世界坐标) */
    int   kind;                  /* 0 书台  1 石碑 */
} Spot;

/* 物件位置: 都放在高台上。第一关一本手记, 第二关(进 BOSS 之前)一块石碑 */
static const Spot SPOT[2] = {
    { 0, 1340.0f, 545.0f, 0 },
    { 1, 2275.0f, 555.0f, 1 }
};
#define SPOT_N 2

static const wchar_t* TITLE[SPOT_N] = { L"旅人的手记", L"断裂的石碑" };
static const wchar_t* STORY[SPOT_N] = {
    L"高台上有一座石书台，摊开的手记被月光照得发白。封皮上只剩一行字：「真相，在终焉的深渊。」",
    L"回廊尽头立着一块断裂的石碑，碑前插着半截断剑，剑身上的纹章与手记上的一模一样。"
};

static int   g_used[SPOT_N];         /* 已经互动过 */
static int   g_talkSpot = 0;
static int   g_talkResult = 0;       /* 0 = 剧情旁白   1 = 做出选择之后的结果 */
static int   g_talkSel = 0;          /* 当前选中的选项 */
static float g_talkChars = 0.0f;     /* 已经打出来的字数 */
static float g_talkWait = 0.0f;      /* 这段文字显示了多久(刚出现时不响应按键) */
static float g_talkDoneT = 0.0f;     /* 文字全部显示出来之后过了多久 */
static float g_talkFx = 0.0f;        /* 习得特效的计时 */
static int   g_talkFxOn = 0;
static int   g_talkBurst = 0;        /* 特效里的粒子爆发只放一次 */
static int   g_talkSkill = 0;        /* 本次得到的内容 */
static const wchar_t* g_talkOpt[2];
static int   g_talkOptSkill[2];
static const wchar_t* g_talkText;    /* 当前正在显示的整段文字 */
static int   g_lineStart[6];         /* 折行后每一行从第几个字开始 */
static int   g_lineCount = 0;
static int   g_textLen = 0;

void interact_reset(void)
{
    memset(g_used, 0, sizeof(g_used));
}

/* 设定要显示的文字: 按宽度折行(只算一次), 并从第 0 个字开始打 */
static void talk_set_text(const wchar_t* s)
{
    int i, k, start = 0;
    wchar_t buf[200];
    g_talkText = s;
    g_textLen = (int)wcslen(s);
    g_talkChars = 0.0f;
    g_talkWait = 0.0f;
    g_talkDoneT = 0.0f;
    g_lineCount = 0;
    g_lineStart[g_lineCount++] = 0;
    for (i = 0; i < g_textLen; i++) {
        int len = i - start + 1;
        for (k = 0; k < len; k++) buf[k] = s[start + k];
        buf[len] = L'\0';
        if (gfx_text_w(buf, 20, 0) > 940 && i > start && g_lineCount < 5) {
            g_lineStart[g_lineCount++] = i;
            start = i;
        }
    }
    g_lineStart[g_lineCount] = g_textLen;
}

static void talk_open(int idx)
{
    g_talkSpot = idx;
    g_talkResult = 0;
    g_talkSel = 0;
    g_talkFxOn = 0;
    g_talkSkill = 0;
    if (idx == 0) {
        g_talkOpt[0] = L"翻开刻着剑痕的一页";      g_talkOptSkill[0] = SK_CHARGE;
        g_talkOpt[1] = L"翻开画着疾风的一页";      g_talkOptSkill[1] = SK_DJUMP;
    } else {
        /* 第二处的选项看已经会了什么: 没学的那个技能优先, 另一项换成生命上限 */
        int want = (g_player.skill & SK_CHARGE) ? SK_DJUMP : SK_CHARGE;
        g_talkOpt[0] = (want == SK_CHARGE) ? L"握住断剑，承接剑中的记忆"
                                           : L"踏上碑前的风，承接疾风的记忆";
        g_talkOptSkill[0] = want;
        g_talkOpt[1] = L"向石碑低头默哀";
        g_talkOptSkill[1] = SK_HP;
    }
    talk_set_text(STORY[idx]);
    g_state = S_TALK;
}

/* 做出选择: 物件标记为已互动, 发技能, 切换到"结果"那段文字并开始放特效 */
static void talk_confirm(void)
{
    int sk = g_talkOptSkill[g_talkSel];
    g_used[g_talkSpot] = 1;
    g_talkSkill = sk;
    g_talkResult = 1;
    if (sk == SK_HP) {
        if (g_player.hpMax < 9) g_player.hpMax++;
        if (g_player.hp < g_player.hpMax) g_player.hp++;
        talk_set_text(L"他向石碑低了低头。一缕暖光落在肩头，生命上限 +1。");
    } else {
        skill_learn(sk);
        talk_set_text(sk == SK_CHARGE
            ? L"剑意顺着手臂窜上来。旅人学会了【蓄力斩】——按住 K 蓄力，松开即斩。"
            : L"纸页间卷起一阵疾风，托住了他的脚。旅人学会了【二段跳】——空中再按一次空格。");
    }
    g_talkFx = 0.0f;
    g_talkFxOn = 1;
    g_talkBurst = 0;
}

/* 每个逻辑步调用一次: 旅人碰到还没互动过的物件就进入对话。返回 1 = 已进入对话 */
int interact_step(void)
{
    int i;
    const Player* p = &g_player;
    if (g_state != S_PLAY || !g_storyOn || p->hp <= 0) return 0;
    for (i = 0; i < SPOT_N; i++) {
        if (g_used[i] || SPOT[i].room != g_roomIndex) continue;
        /* 触碰: 站到物件左右 44px、上下 96px 的范围里 */
        if (fabsf(p->x - SPOT[i].x) < 44.0f && p->y > SPOT[i].y - 96.0f && p->y < SPOT[i].y + 24.0f) {
            talk_open(i);
            return 1;
        }
    }
    return 0;
}

void interact_draw(void)
{
    int i;
    for (i = 0; i < SPOT_N; i++) {
        float pk[16];
        float x = SPOT[i].x - cam_x();
        float y = SPOT[i].y - cam_y();
        float pulse = 0.5f + 0.5f * (float)sin((double)(g_time * 2.4f + (float)i * 1.7f));
        float bob = g_used[i] ? 0.0f : 3.0f * (float)sin((double)(g_time * 2.0f + (float)i));
        int live = !g_used[i];
        if (SPOT[i].room != g_roomIndex) continue;
        if (x < -140.0f || x > SCR_W + 140.0f) continue;

        gfx_circle(x, y + 2.0f, 26.0f, 0x00000000u, 80);        /* 影子 */
        if (live) gfx_glow(x, y - 40.0f, 84.0f, SPOT[i].kind ? 0x00A070FFu : 0x0080B0FFu,
                           36 + (int)(26.0f * pulse));

        if (SPOT[i].kind == 0) {
            /* 书台: 石座 + 摊开的书(没人读的时候悬在半空) */
            gfx_rect_a(x - 16.0f, y - 22.0f, 32.0f, 22.0f, 0x00242C48u, 255);
            gfx_rect_a(x - 20.0f, y - 27.0f, 40.0f, 6.0f, 0x004A567Cu, 255);
            gfx_rect_a(x - 16.0f, y - 7.0f, 32.0f, 2.0f, 0x00121828u, 255);
            y -= bob;
            pk[0] = x;          pk[1] = y - 28.0f;
            pk[2] = x - 20.0f;  pk[3] = y - 23.0f;
            pk[4] = x - 21.0f;  pk[5] = y - 34.0f;
            pk[6] = x;          pk[7] = y - 40.0f;
            gfx_poly(pk, 4, live ? 0x00EAEAF2u : 0x00585C70u, 255);
            pk[2] = x + 20.0f;  pk[3] = y - 23.0f;
            pk[4] = x + 21.0f;  pk[5] = y - 34.0f;
            gfx_poly(pk, 4, live ? 0x00D8DCEC : 0x004C5064, 255);
            gfx_line(x, y - 28.0f, x, y - 40.0f, 1.5f, 0x00303448u, 255);        /* 书脊 */
            if (live) {
                gfx_line(x - 15.0f, y - 31.0f, x - 5.0f, y - 34.0f, 1.0f, 0x00505878u, 160);   /* 字迹 */
                gfx_line(x + 5.0f, y - 34.0f, x + 15.0f, y - 31.0f, 1.0f, 0x00505878u, 160);
                gfx_diamond(x, y - 70.0f - bob, 6.0f, 0x00F0E4C0u, 170 + (int)(70.0f * pulse)); /* 提示: 这里能互动 */
            }
        } else {
            /* 石碑: 断口参差的石板 + 紫色纹章 + 插在碑前的断剑 */
            pk[0] = x - 22.0f; pk[1]  = y;
            pk[2] = x - 24.0f; pk[3]  = y - 58.0f;
            pk[4] = x - 10.0f; pk[5]  = y - 72.0f;
            pk[6] = x + 6.0f;  pk[7]  = y - 64.0f;
            pk[8] = x + 12.0f; pk[9]  = y - 78.0f;
            pk[10] = x + 24.0f; pk[11] = y - 52.0f;
            pk[12] = x + 22.0f; pk[13] = y;
            gfx_poly(pk, 7, 0x00202844u, 255);
            gfx_line(x - 20.0f, y - 56.0f, x - 8.0f, y - 70.0f, 2.0f, 0x00405278u, 200);
            gfx_line(x + 8.0f, y - 72.0f, x + 21.0f, y - 50.0f, 2.0f, 0x00405278u, 200);
            gfx_ring(x, y - 38.0f, 9.0f, 12.0f, 0x00B080FFu, live ? 200 : 70);
            gfx_circle(x, y - 38.0f, 4.0f, 0x00E0D0FFu, live ? 230 : 60);
            gfx_line(x, y - 50.0f, x, y - 26.0f, 1.5f, 0x00B080FFu, live ? 150 : 50);
            gfx_line(x - 10.0f, y - 38.0f, x + 10.0f, y - 38.0f, 1.5f, 0x00B080FFu, live ? 150 : 50);
            gfx_line(x + 32.0f, y, x + 36.0f, y - 34.0f, 3.0f, 0x00C8C4B8u, 235);   /* 断剑 */
            gfx_line(x + 30.0f, y - 22.0f, x + 42.0f, y - 24.0f, 3.0f, 0x00D0A850u, 235);
            if (live) gfx_diamond(x, y - 100.0f - bob, 6.0f, 0x00E0D0FFu, 170 + (int)(70.0f * pulse));
        }
    }
}

void talk_step(float dt)
{
    int done;
    g_talkWait += dt;
    g_talkChars += dt * 38.0f;                    /* 打字机: 每秒 38 个字 */
    if ((int)g_talkChars > g_textLen) g_talkChars = (float)g_textLen;
    done = ((int)g_talkChars >= g_textLen);
    g_talkDoneT = done ? g_talkDoneT + dt : 0.0f;
    if (g_talkFxOn) {
        g_talkFx += dt;
        if (!g_talkBurst && g_talkFx >= 0.45f) {  /* 特效到最亮的那一下: 放粒子 */
            float wx = g_player.x, wy = g_player.y - 40.0f;
            g_talkBurst = 1;
            if (g_talkSkill == SK_CHARGE) {
                fx_burst(wx, wy, 36, 0x00C0A0FFu, 460.0f);
                fx_ring_burst(wx, wy, 18, 0x00FFFFFFu);
                fx_shake(10.0f);
            } else if (g_talkSkill == SK_DJUMP) {
                fx_burst(wx, wy + 30.0f, 26, 0x00B8E0FFu, 220.0f);
                fx_ring_burst(wx, g_player.y, 14, 0x00D8F0FFu);
            } else {
                fx_burst(wx, wy, 24, 0x00F0C870u, 200.0f);
            }
        }
    }
    fx_step(dt);                                  /* 对话期间粒子也要继续动 */
}

void talk_key(int vk)
{
    if (g_state != S_TALK) return;
    if (g_talkWait < 0.35f) return;               /* 刚碰到物件时的余按不算 */
    if (vk != 'W' && vk != 'S' && vk != VK_UP && vk != VK_DOWN &&
        vk != 'J' && vk != VK_RETURN && vk != VK_SPACE) return;

    if ((int)g_talkChars < g_textLen) {           /* 还没打完: 先把字全部显示出来 */
        g_talkChars = (float)g_textLen;
        return;
    }
    if (g_talkResult == 0) {
        if (g_talkDoneT < 0.25f) return;          /* 选项刚出来时留一点反应时间, 防连按误选 */
        if (vk == 'W' || vk == 'S' || vk == VK_UP || vk == VK_DOWN)
            g_talkSel = 1 - g_talkSel;
        else
            talk_confirm();
    } else if (g_talkFx >= 0.9f) {
        g_state = S_PLAY;                         /* 特效看过一阵, 按键回到游戏 */
    }
}

/* 习得特效: 画在场景上、对话框下。三种结果各有一套 */
static void talk_draw_fx(void)
{
    float px = g_player.x - cam_x();
    float py = g_player.y - cam_y();              /* 脚底(屏幕坐标) */
    float t = g_talkFx, k, r;
    int i, a;
    if (!g_talkFxOn) return;

    if (g_talkSkill == SK_CHARGE) {
        /* 蓄力斩: 剑气从四面八方汇向手心 → 一道白闪 → 紫白色的斩击波荡开 */
        if (t < 0.45f) {
            k = t / 0.45f;
            r = 260.0f * (1.0f - k) + 14.0f;
            for (i = 0; i < 12; i++) {
                float ang = (float)i * 0.5236f + k * 2.4f;
                float ca = (float)cos((double)ang), sa = (float)sin((double)ang);
                gfx_line(px + ca * (r + 46.0f), py - 40.0f + sa * (r + 46.0f),
                         px + ca * r, py - 40.0f + sa * r, 3.0f, 0x00E0D0FFu, (int)(120.0f + 130.0f * k));
            }
        }
        if (t >= 0.40f && t < 1.00f) {
            k = (t - 0.40f) / 0.60f;
            gfx_rect_a(0, 0, (float)SCR_W, (float)SCR_H, 0x00F0E8FFu, (int)(190.0f * (1.0f - k)));
        }
        if (t >= 0.45f) {
            k = clampf((t - 0.45f) / 0.95f, 0.0f, 1.0f);
            a = (int)(230.0f * (1.0f - k));
            r = 30.0f + 330.0f * k;
            gfx_ring(px, py - 40.0f, r, r + 16.0f + 10.0f * k, 0x00C0A0FFu, a);
            gfx_ring(px, py - 40.0f, r * 0.82f, r * 0.82f + 5.0f, 0x00FFFFFFu, a * 3 / 4);
            gfx_line(px - 150.0f - 60.0f * k, py - 190.0f - 50.0f * k,
                     px + 150.0f + 60.0f * k, py + 110.0f + 50.0f * k,
                     14.0f * (1.0f - k) + 2.0f, 0x00E8E0FFu, a);
        }
    } else if (g_talkSkill == SK_DJUMP) {
        /* 二段跳: 一道道风环从脚下往上托, 夹着向上窜的风线 */
        for (i = 0; i < 3; i++) {
            k = clampf((t - 0.10f * (float)i) / 0.90f, 0.0f, 1.0f);
            if (k <= 0.0f || k >= 1.0f) continue;
            r = 22.0f + 70.0f * k;
            gfx_ring(px, py - 150.0f * k, r, r + 7.0f, 0x00B8E0FFu, (int)(220.0f * (1.0f - k)));
        }
        for (i = 0; i < 10; i++) {
            float h = hashf(i * 7 + 3);
            float ox = (hashf(i * 13 + 1) - 0.5f) * 70.0f;
            float ph = fmodf(t * (0.8f + h * 0.6f) + h, 1.0f);
            gfx_line(px + ox, py - 10.0f - ph * 170.0f, px + ox, py - 10.0f - ph * 170.0f - 26.0f * (1.0f - ph),
                     2.0f, 0x00D8F0FFu, (int)(170.0f * (1.0f - ph)));
        }
        if (t < 0.35f) {
            k = t / 0.35f;
            gfx_rect_a(0, 0, (float)SCR_W, (float)SCR_H, 0x00D0F0FFu, (int)(90.0f * (1.0f - k)));
        }
    } else {
        /* 生命上限: 金色的环一层层荡开, 顶上一颗红菱形 */
        k = clampf(t / 1.2f, 0.0f, 1.0f);
        gfx_glow(px, py - 34.0f, 90.0f, 0x00F0C060u, (int)(170.0f * (1.0f - k)));
        gfx_ring(px, py - 34.0f, 20.0f + 150.0f * k, 24.0f + 150.0f * k, 0x00F0D080u, (int)(210.0f * (1.0f - k)));
        gfx_diamond(px, py - 120.0f - 40.0f * k, 10.0f, 0x00F04858u, (int)(230.0f * (1.0f - k)));
    }
}

/* 对话框的边框: 和漫画过场同款 —— 细金线 + 四角菱形 */
static void talk_frame(int x, int y, int w, int h)
{
    unsigned int c = 0x00C0B080u;
    int x0 = x - 10, y0 = y - 10, x1 = x + w + 10, y1 = y + h + 10;
    gfx_rect_a((float)x0, (float)y0, (float)(x1 - x0), 2.0f, c, 220);
    gfx_rect_a((float)x0, (float)(y1 - 2), (float)(x1 - x0), 2.0f, c, 220);
    gfx_rect_a((float)x0, (float)y0, 2.0f, (float)(y1 - y0), c, 220);
    gfx_rect_a((float)(x1 - 2), (float)y0, 2.0f, (float)(y1 - y0), c, 220);
    gfx_diamond((float)(x0 + 1), (float)(y0 + 1), 6.0f, 0x00E8D8A8u, 230);
    gfx_diamond((float)(x1 - 1), (float)(y0 + 1), 6.0f, 0x00E8D8A8u, 230);
    gfx_diamond((float)(x0 + 1), (float)(y1 - 1), 6.0f, 0x00E8D8A8u, 230);
    gfx_diamond((float)(x1 - 1), (float)(y1 - 1), 6.0f, 0x00E8D8A8u, 230);
}

static const wchar_t* skill_tag(int sk)
{
    if (sk == SK_CHARGE) return L"习得【蓄力斩】";
    if (sk == SK_DJUMP)  return L"习得【二段跳】";
    return L"生命上限 +1";
}

void talk_draw(void)
{
    /* 剧情阶段用大对话框; 做出选择之后换成贴底的窄条, 把人物和习得特效让出来 */
    int bx = 120, bw = 1040;
    int by = (g_talkResult == 0) ? 436 : 596;
    int bh = (g_talkResult == 0) ? 256 : 104;
    int i, y, done, vis;
    wchar_t buf[200];

    game_draw();                                  /* 场景停在原地当背景 */
    talk_draw_fx();                               /* 习得特效: 压在场景上、对话框下 */
    gfx_rect_a(0, 0, (float)SCR_W, (float)SCR_H, 0x00000000u, (g_talkResult == 0) ? 150 : 90);   /* 压暗; 放特效时压轻一点 */

    gfx_rect_a((float)bx, (float)by, (float)bw, (float)bh, 0x00070812u, 238);
    talk_frame(bx, by, bw, bh);
    /* 名牌: 挂在对话框上边框的一块小牌(按设定 mockup 的样子),
       牌面深色 + 底下一道细金线 + 左侧一颗小菱形 */
    {
        int tw = gfx_text_w(TITLE[g_talkSpot], 15, 1);
        gfx_rect_a((float)(bx + 24), (float)(by - 24), (float)(tw + 40), 28.0f, 0x000A0C16u, 240);
        gfx_rect_a((float)(bx + 24), (float)(by + 2), (float)(tw + 40), 1.5f, 0x00C0B080u, 200);
        gfx_diamond((float)(bx + 38), (float)(by - 10), 4.0f, 0x00E8D8A8u, 220);
        gfx_text(bx + 52, by - 18, TITLE[g_talkSpot], 15, 0x00C8B888u, 1);
    }

    /* 正文: 打字机效果, 一次只画已经"打出来"的字 */
    vis = (int)g_talkChars;
    for (i = 0; i < g_lineCount; i++) {
        int s0 = g_lineStart[i], s1 = g_lineStart[i + 1], k, n = 0;
        if (s1 > vis) s1 = vis;
        for (k = s0; k < s1; k++) buf[n++] = g_talkText[k];
        if (n == 0) continue;
        buf[n] = L'\0';
        gfx_text(bx + 36, by + ((g_talkResult == 0) ? 50 : 38) + i * 31, buf, 20, 0x00E8E4E0u, 0);
    }
    y = by + 50 + g_lineCount * 31 + 12;
    done = (vis >= g_textLen);

    if (!done) {
        gfx_text_r(bx + bw - 36, by + bh - 32, L"J / ENTER  显示全部", 13, 0x00606070u, 0);
        return;
    }
    if (g_talkResult == 0) {
        for (i = 0; i < 2; i++) {
            int ry = y + i * 40;
            int sel = (i == g_talkSel);
            if (sel) gfx_rect_a((float)(bx + 20), (float)(ry - 7), (float)(bw - 40), 36.0f, 0x00E8D8A0u, 22);
            gfx_diamond((float)(bx + 44), (float)(ry + 10), sel ? 7.0f : 4.5f, 0x00E8D8A8u, sel ? 240 : 90);
            gfx_text(bx + 66, ry, g_talkOpt[i], 20, sel ? 0x00FBF2DCu : 0x0098A0B4u, sel ? 1 : 0);
            gfx_text_r(bx + bw - 36, ry + 4, skill_tag(g_talkOptSkill[i]), 15, sel ? 0x00C8B888u : 0x00686878u, 0);
        }
        gfx_text_r(bx + bw - 36, y + 86, L"↑ ↓ 选择      ENTER / J 确认", 14, 0x00787888u, 0);
    } else if (g_talkFx >= 0.9f) {
        /* ▼ 继续指示: 右下角一颗闪烁的小三角(设定 mockup 同款), 旁边留一行暗字提示按键 */
        float tp[6];
        float tx = (float)(bx + bw - 52);
        float ty = (float)(by + bh - 30);
        gfx_text_r(bx + bw - 64, by + bh - 28, L"J / ENTER", 12, 0x00606070u, 0);
        if ((int)(g_time * 2.5f) % 2 == 0) {
            tp[0] = tx;      tp[1] = ty;
            tp[2] = tx + 16; tp[3] = ty;
            tp[4] = tx + 8;  tp[5] = ty + 10;
            gfx_poly(tp, 3, 0x00E8D8A8u, 230);
        }
    }
}

/* 左上角(生命下面)列出已习得的技能, 让玩家知道自己会什么、按哪个键 */
void skill_draw_hud(void)
{
    int n = 0;
    if (g_player.skill & SK_CHARGE) {
        int x = 64 + n * 132;
        gfx_rect_a((float)x, 66.0f, 124.0f, 24.0f, 0x00080812u, 170);
        gfx_rect_a((float)x, 66.0f, 124.0f, 1.0f, 0x00B080FFu, 150);
        gfx_diamond((float)(x + 12), 78.0f, 5.0f, 0x00C8A0FFu, 230);
        gfx_text(x + 24, 70, L"蓄力斩  K", 13, 0x00D8C8F0u, 0);
        n++;
    }
    if (g_player.skill & SK_DJUMP) {
        int x = 64 + n * 132;
        gfx_rect_a((float)x, 66.0f, 124.0f, 24.0f, 0x00080812u, 170);
        gfx_rect_a((float)x, 66.0f, 124.0f, 1.0f, 0x0080C0FFu, 150);
        gfx_diamond((float)(x + 12), 78.0f, 5.0f, 0x00B8E0FFu, 230);
        gfx_text(x + 24, 70, L"二段跳 空格", 13, 0x00C8E0F8u, 0);
        n++;
    }
}
