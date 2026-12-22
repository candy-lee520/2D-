/* prj1: source file "prj1020.cpp"
   contains menu_draw(), pause_draw(), map_draw(), result_draw()
   界面模块: 主菜单 / 暂停 / 地图 / 操作说明 / 结算。
   全部用绘制基元画出来, 没有一张图片素材。
*/
#include "prj1a.h"
#include "prj1b.h"

static const wchar_t* MENU_ITEM[7] = {
    L"开始试炼", L"继续试炼", L"档案日志", L"荣誉石碑", L"遗迹地图", L"操作说明", L"离开此地"
};
#define MENU_N 7

static const wchar_t* PAUSE_ITEM[3] = { L"继续", L"重新开始本局", L"返回主菜单" };
#define PAUSE_N 3

static const wchar_t* RESULT_ITEM[2] = { L"再试一次", L"返回主菜单" };
#define RESULT_N 2

static const wchar_t* HELP_LINE[] = {
    L"A / D  或  ← / →        左右移动",
    L"空格                     跳跃（按住跳得更高）",
    L"J                        挥剑（连按四段；出刀时剑刃能打碎飞来的骨刺和光球）",
                        L"F11 / Alt + Enter          全屏（切回来后窗口位置和大小不变）",
    L"L                        冲刺（起手 0.1 秒无敌）",
    L"E                        消耗 5 点回响，回复 1 格生命",
    L"ESC                      暂停 / 返回",
    L"",
    L"S + J（空中）            斜下方突进，命中敌人会被弹起来，可以连续踩踏。",
    L"碰到发光的拱门即进入下一处遗迹。",
    L"每一局结束后，成绩会自动写入「档案日志」。"
};
#define HELP_N 11

/* ---------- 主菜单 ---------- */
void menu_draw(void)
{
    int i;
    int w;

    title_bg();
    /* 左侧压暗, 让文字可读 */
    for (i = 0; i < 620; i++)
        gfx_rect_a((float)i, 0, 1.0f, SCR_H, 0x00040812u, (int)(150 * (1.0f - (float)i / 620.0f)));

    /* 标题 */
    gfx_text(64, 96, L"终焉之境", 62, 0x00F0E6D0u, 1);
    gfx_text(68, 176, L"THE  ENDING  LANDS", 15, 0x00A89878u, 0);
    gfx_rect(66, 206, 300, 1, 0x00605648u);

    /* 菜单 */
    for (i = 0; i < MENU_N; i++) {
        int y = 262 + i * 52;
        int sel = (i == g_menuSel);
        unsigned int c = sel ? 0x00FBF2DCu : 0x0090889Cu;
        if (sel) {
            /* 选中项垫一条浅色底板(设定 mockup 的高亮条), 再叠辉光与菱形 */
            gfx_rect_a(96.0f, (float)y - 10.0f, 340.0f, 42.0f, 0x00E8D8A0u, 24);
            gfx_glow(84.0f, (float)y + 12.0f, 42.0f, 0x00E8D8A0u, 55);
            gfx_diamond(84.0f, (float)y + 12.0f, 9.0f, 0x00F0E4C0u, 240);
            gfx_diamond(84.0f, (float)y + 12.0f, 4.0f, 0x00FFF8E8u, 255);
        }
        gfx_text(108, y, MENU_ITEM[i], 24, c, sel ? 1 : 0);
        if (sel) gfx_rect(108, y + 32, (float)gfx_text_w(MENU_ITEM[i], 24, 1), 1, 0x00908070u);
    }

    /* 右下角版本与进度提示 */
    gfx_text_r(SCR_W - 40, SCR_H - 44, L"程序设计基础综合实践 · 物联网 25 级", 14, 0x00807890u, 0);
    w = gfx_text_w(L"THE ENDING LANDS", 15, 0);
    (void)w;

    /* 断崖与站在崖边的主角 —— 让标题画面有人物、有故事 */
    {
        float pk[32];
        float hx = 700.0f, hy = 662.0f;
        float sway = (float)sin((double)(g_time * 1.1f)) * 1.6f;
        int n = 0;
        int k;
        pk[n++] = 520.0f; pk[n++] = SCR_H;
        pk[n++] = 556.0f; pk[n++] = 700.0f;
        pk[n++] = 586.0f; pk[n++] = hy + 6.0f;
        pk[n++] = 606.0f; pk[n++] = hy - 1.0f;
        for (k = 0; k < 4; k++) {
            float gx = 620.0f + (float)k * 62.0f;
            float gy = hy - 1.0f + hashf(k + 31) * 4.0f;
            pk[n++] = gx;        pk[n++] = gy;
            pk[n++] = gx + 30.0f; pk[n++] = gy - 1.5f;
        }
        pk[n++] = 900.0f; pk[n++] = hy + 5.0f;
        pk[n++] = 1010.0f; pk[n++] = SCR_H;
        gfx_poly(pk, n / 2, 0x00060810u, 255);
        gfx_rect_a(596.0f, hy - 2.0f, 306.0f, 1.5f, 0x007080ACu, 110);
        /* 影子 */
        gfx_circle(hx, hy + 1.0f, 14.0f, 0x00000000u, 120);
        /* 站在崖边的人 */
        gfx_line(hx - 2.0f, hy - 14.0f, hx - 3.0f, hy, 4.0f, 0x001A1E34u, 255);
        gfx_line(hx + 3.0f, hy - 14.0f, hx + 4.0f, hy, 4.0f, 0x001A1E34u, 255);
        hero_pose(hx, hy, 58.0f, sway);
        /* 披风被月光打亮的边 */
        gfx_line(hx + 6.0f, hy - 45.0f, hx + 16.0f, hy - 14.0f, 1.5f, 0x00B0C8FFu, 90);
    }

    /* 底部提示 */
    gfx_text(64, SCR_H - 44, L"↑ ↓ 选择      ENTER 确认", 14, 0x00807890u, 0);

    if (g_msgTimer > 0 && g_msg[0]) {
        gfx_text(64, SCR_H - 96, g_msg, 15, 0x00D8C8A8u, 0);
    }
}

void menu_key(int vk)
{
    if (vk == VK_UP)   g_menuSel = (g_menuSel + MENU_N - 1) % MENU_N;
    if (vk == VK_DOWN) g_menuSel = (g_menuSel + 1) % MENU_N;
    if (vk == VK_RETURN || vk == VK_SPACE) {
        switch (g_menuSel) {
        case 0:
            strcpy(g_playerName, "LvRen");
            game_new(1);
            break;
        case 1:
            if (g_archive.count > 0) {
                int best = g_archive.count - 1;
                int room = g_archive.rec[best].room_best;
                strncpy(g_playerName, g_archive.rec[best].name, sizeof(g_playerName) - 1);
                game_new(g_archive.rec[best].slot);
                if (room > 1 && room <= ROOM_MAX) {
                    room_load(room - 1);
                    player_new(g_room->spawnX, g_room->spawnY);
                }
                set_msg(L"从档案记录的地方继续");
            } else {
                set_msg(L"档案里还没有记录, 先开始一次试炼");
            }
            break;
        case 2: g_state = S_LOG;   g_logMode = 0; g_logCursor = 0; break;
        case 3: g_state = S_RANK;  break;
        case 4: g_state = S_MAP;   break;
        case 5: g_state = S_HELP;  break;
        case 6: g_running = 0;     break;
        }
    }
}

/* ---------- 暂停 ---------- */
void pause_draw(void)
{
    int i;
    int dy;
    float u = clampf((g_time - g_pauseT0) / 0.22f, 0.0f, 1.0f);
    unsigned int cTitle, cItem, cDim, cLine;

    /* 进入暂停的 0.22 秒里压暗与文字一起淡入, 不再"啪"地盖一层黑 */
    u = u * u * (3.0f - 2.0f * u);
    dy = (int)((1.0f - u) * 10.0f);
    cTitle = mix_color(0x00101828u, 0x00F0E6D0u, u);
    cDim   = mix_color(0x00101828u, 0x00807890u, u);
    cLine  = mix_color(0x00101828u, 0x00807870u, u);

    game_draw();
    gfx_rect_a(0, 0, SCR_W, SCR_H, 0x00040810u, (int)(190.0f * u));
    gfx_text_c(SCR_W / 2, 200 + dy, L"暂 停", 40, cTitle, 1);
    gfx_rect(SCR_W / 2 - 80, 262 + dy, 160, 1, cLine);
    for (i = 0; i < PAUSE_N; i++) {
        int y = 300 + i * 56 + dy;
        int sel = (i == g_pauseSel);
        cItem = mix_color(0x00101828u, sel ? 0x00FBF2DCu : 0x0090889Cu, u);
        if (sel) gfx_diamond(SCR_W / 2 - 130.0f, (float)y + 12.0f, 8.0f, cItem, (int)(240.0f * u));
        gfx_text_c(SCR_W / 2, y, PAUSE_ITEM[i], 24, cItem, sel ? 1 : 0);
    }
    gfx_text_c(SCR_W / 2, 480 + dy, plat_is_fullscreen() ? L"画面：全屏    F11 / Alt+Enter 切换"
                                                    : L"画面：窗口    F11 / Alt+Enter 切换",
               14, cDim, 1);
    gfx_text_c(SCR_W / 2, 520 + dy, L"ESC 返回游戏", 14, cDim, 0);
}

void pause_key(int vk)
{
    if (vk == VK_UP)   g_pauseSel = (g_pauseSel + PAUSE_N - 1) % PAUSE_N;
    if (vk == VK_DOWN) g_pauseSel = (g_pauseSel + 1) % PAUSE_N;
    if (vk == VK_ESCAPE) { g_state = S_PLAY; return; }
    if (vk == VK_RETURN || vk == VK_SPACE) {
        if (g_pauseSel == 0) g_state = S_PLAY;
        else if (g_pauseSel == 1) { game_respawn(); g_state = S_PLAY; }
        else g_state = S_MENU;
    }
}

/* ---------- 遗迹地图(房间图) ---------- */
static const wchar_t* MAP_NAV[5] = { L"地 图", L"档案日志", L"统计报表", L"荣誉石碑", L"操作说明" };
static int g_mapSel = 0;

void map_draw(void)
{
    int i;
    wchar_t buf[128];
    float bx[ROOM_MAX] = { 320.0f, 560.0f, 800.0f };
    float by[ROOM_MAX] = { 430.0f, 330.0f, 200.0f };
    unsigned int gold = 0x00D8B978u;
    unsigned int dim  = 0x008A8CA8u;

    gfx_rect(0, 0, SCR_W, SCR_H, 0x000A0C18u);
    gfx_vgrad(0, 0, SCR_W, SCR_H, 0x00121630u, 0x00070810u);
    gfx_text(80, 44, L"遗 迹 地 图", 34, gold, 1);
    gfx_text(80, 96, L"房间以邻接矩阵存储, 最短通关路线由广度优先搜索(BFS)求出", 16, dim, 0);
    gfx_rect(80, 128, SCR_W - 160, 1, dim);

    /* 左侧功能侧栏(设定 mockup 同款): 选中项带浅色底板, ↑↓ 选择 ENTER 跳转 */
    gfx_rect_a(48.0f, 168.0f, 208.0f, 356.0f, 0x00101426u, 200);
    gfx_rect_a(48.0f, 168.0f, 208.0f, 2.0f, 0x00706850u, 220);
    for (i = 0; i < 5; i++) {
        int y = 192 + i * 54;
        int sel = (i == g_mapSel);
        unsigned int ic = sel ? gold : dim;
        if (sel) gfx_rect_a(56.0f, (float)y - 10.0f, 192.0f, 42.0f, 0x00E8D8A0u, 26);
        if (i == 0) {          /* 地图: 十字准星 */
            gfx_line(75, y + 3, 75, y + 21, 2.0f, ic, 220);
            gfx_line(66, y + 12, 84, y + 12, 2.0f, ic, 220);
        } else if (i == 1) {   /* 档案: 小册子 */
            gfx_rect(68, y + 4, 14, 16, ic);
            gfx_rect(71, y + 8, 8, 1, 0x000A0C18u);
            gfx_rect(71, y + 12, 8, 1, 0x000A0C18u);
        } else if (i == 2) {   /* 统计: 三根柱子 */
            gfx_rect(68, y + 12, 4, 8, ic);
            gfx_rect(74, y + 6, 4, 14, ic);
            gfx_rect(80, y + 9, 4, 11, ic);
        } else if (i == 3) {   /* 荣誉: 菱形 */
            gfx_diamond(75.0f, (float)y + 12, 7.0f, ic, 220);
        } else {               /* 说明: 圆环 */
            gfx_ring(75.0f, (float)y + 12, 6.0f, 8.0f, ic, 220);
        }
        gfx_text(96, y, MAP_NAV[i], sel ? 19 : 17, sel ? 0x00F0E4C8u : 0x0098A0B4u, sel ? 1 : 0);
    }
    gfx_text(56, 540, L"↑ ↓ 选择    ENTER 进入", 12, 0x00606878u, 0);

    /* 连线 */
    for (i = 0; i + 1 < ROOM_MAX; i++) {
        gfx_line(bx[i] + 85.0f, by[i] + 40.0f, bx[i + 1], by[i + 1] + 40.0f, 2.0f, 0x00606880u, 200);
    }
    /* 房间节点 */
    for (i = 0; i < ROOM_MAX; i++) {
        int cur = (i == g_roomIndex);
        gfx_rect_a(bx[i], by[i], 170.0f, 80.0f, 0x001A2038u, 225);
        gfx_rect_a(bx[i], by[i], 170.0f, 2.0f, cur ? 0x00F0D8A0u : 0x00606880u, 230);
        if (cur) gfx_glow(bx[i] + 85.0f, by[i] + 40.0f, 110.0f, 0x00C0A060u, 40);
        gfx_text_c((int)(bx[i] + 85.0f), (int)(by[i] + 14.0f), room_name_w(i), 17,
                   cur ? 0x00F0E4C8u : 0x00B0B4C8u, cur);
        gfx_text_c((int)(bx[i] + 85.0f), (int)(by[i] + 48.0f),
                   i == 0 ? L"起点" : (i == 2 ? L"BOSS" : L"中段"), 14, dim, 0);
    }

    /* 说明面板: 最短路线 / 当前进度 / 当前区域卡(名字 + 一句副标题 + 剪影缩略图) */
    gfx_rect_a(1000.0f, 200.0f, 220.0f, 400.0f, 0x00121830u, 210);
    gfx_rect_a(1000.0f, 200.0f, 220.0f, 2.0f, 0x00706850u, 220);
    gfx_text(1018, 216, L"最短通关路线", 16, gold, 1);
    swprintf(buf, 128, L"%d 个房间", room_path_len(0, ROOM_MAX - 1));
    gfx_text(1018, 250, buf, 18, 0x00E0E0F0u, 0);
    gfx_text(1018, 290, L"当前进度", 16, gold, 1);
    swprintf(buf, 128, L"第 %d 间", g_roomIndex + 1);
    gfx_text(1018, 320, buf, 18, 0x00E0E0F0u, 0);
    gfx_text(1018, 360, L"当前区域", 16, gold, 1);
    gfx_text(1018, 390, room_name_w(g_roomIndex), 18, 0x00F0E4C8u, 1);
    {
        const wchar_t* sub = room_sub_w(g_roomIndex);
        int n = (int)wcslen(sub);
        int half = n / 2;
        int k;
        for (k = 0; k < half; k++) buf[k] = sub[k];
        buf[half] = L'\0';
        gfx_text(1018, 422, buf, 13, dim, 0);
        for (k = half; k <= n; k++) buf[k - half] = sub[k];
        gfx_text(1018, 442, buf, 13, dim, 0);
    }
    /* 剪影缩略图: 月亮 + 三座尖塔 + 地平线, 几笔勾出当前区域的气氛 */
    gfx_rect_a(1018.0f, 470.0f, 184.0f, 96.0f, 0x000A0E1Cu, 235);
    gfx_circle(1160.0f, 500.0f, 16.0f, 0x00E8E0C8u, 200);
    {
        float sp[6];
        sp[0] = 1030.0f; sp[1] = 566.0f; sp[2] = 1046.0f; sp[3] = 492.0f; sp[4] = 1062.0f; sp[5] = 566.0f;
        gfx_poly(sp, 3, 0x00141A30u, 255);
        sp[0] = 1070.0f; sp[1] = 566.0f; sp[2] = 1090.0f; sp[3] = 478.0f; sp[4] = 1110.0f; sp[5] = 566.0f;
        gfx_poly(sp, 3, 0x00101628u, 255);
        sp[0] = 1116.0f; sp[1] = 566.0f; sp[2] = 1130.0f; sp[3] = 500.0f; sp[4] = 1144.0f; sp[5] = 566.0f;
        gfx_poly(sp, 3, 0x00141A30u, 255);
    }
    gfx_rect(1018, 564, 184, 2, 0x00202A44u);

    gfx_text(80, 660, L"ESC 返回", 15, dim, 0);
}

void map_key(int vk)
{
    if (vk == VK_ESCAPE) { g_state = S_MENU; g_mapSel = 0; return; }
    if (vk == VK_UP)   { g_mapSel = (g_mapSel + 4) % 5; return; }
    if (vk == VK_DOWN) { g_mapSel = (g_mapSel + 1) % 5; return; }
    if (vk == VK_RETURN || vk == VK_SPACE) {
        if (g_mapSel == 1)      { g_state = S_LOG; g_logMode = 0; g_logCursor = 0; }
        else if (g_mapSel == 2)   g_state = S_STATS;
        else if (g_mapSel == 3)   g_state = S_RANK;
        else if (g_mapSel == 4)   g_state = S_HELP;
        g_mapSel = 0;
    }
}

/* ---------- 操作说明 ---------- */
void help_draw(void)
{
    int i;
    unsigned int gold = 0x00D8B978u;
    unsigned int dim  = 0x008A8CA8u;
    gfx_rect(0, 0, SCR_W, SCR_H, 0x000A0C18u);
    gfx_vgrad(0, 0, SCR_W, SCR_H, 0x00121630u, 0x00070810u);
    gfx_text(80, 44, L"操 作 说 明", 34, gold, 1);
    gfx_rect(80, 118, SCR_W - 160, 1, dim);
    for (i = 0; i < HELP_N; i++)
        gfx_text(100, 140 + i * 40, HELP_LINE[i], 18, i < 6 ? 0x00E0DED0u : dim, 0);
    gfx_text(80, 660, L"ESC 返回", 15, dim, 0);
}

void help_key(int vk)
{
    if (vk == VK_ESCAPE || vk == VK_RETURN) g_state = S_MENU;
}

/* ---------- 结算 ---------- */
/* 逐行揭示: u = 进入结算后的秒数, t0 = 这一行的出场时刻 */
static float reveal(float u, float t0)
{
    float k = (u - t0) / 0.35f;
    if (k < 0.0f) k = 0.0f;
    if (k > 1.0f) k = 1.0f;
    return k * k * (3.0f - 2.0f * k);
}

void result_draw(void)
{
    int i;
    wchar_t buf[160];
    int win = (g_result == R_WIN);
    float u = g_time - g_resultT0;
    float e0, e1, e2, e3, e4, e5;
    unsigned int gold = 0x00D8B978u;
    unsigned int dim  = 0x008A8CA8u;
    unsigned int bg   = 0x0002080Cu;

    e0 = reveal(u, 0.05f);      /* 大标题 */
    e1 = reveal(u, 0.30f);      /* 第一行数据 */
    e2 = reveal(u, 0.45f);      /* 第二行数据 */
    e3 = reveal(u, 0.60f);      /* 第三行数据 */
    e4 = reveal(u, 0.85f);      /* 写入档案提示 */
    e5 = reveal(u, 1.05f);      /* 选项 */

    game_draw();
    gfx_rect_a(0, 0, SCR_W, SCR_H, bg, (int)(205.0f * e0));

    gfx_text_c(SCR_W / 2, 132 + (int)((1.0f - e0) * 12.0f),
               win ? L"钟 声 停 止" : L"你 倒 下 了", 46,
               mix_color(bg, win ? 0x00F4E8C8u : 0x00C05868u, e0), 1);
    gfx_text_c(SCR_W / 2, 196, win ? L"THE BELL FALLS SILENT" : L"THE ENDING LANDS",
               14, mix_color(bg, gold, e0), 0);
    gfx_rect(SCR_W / 2 - (int)(180.0f * e0), 226, (int)(360.0f * e0), 1,
             mix_color(bg, 0x00807870u, e0));

    swprintf(buf, 160, L"抵达房间      %ls", room_name_w(g_roomIndex));
    gfx_text_c(SCR_W / 2, 258 + (int)((1.0f - e1) * 8.0f), buf, 19,
               mix_color(bg, 0x00E0DED0u, e1), 0);
    swprintf(buf, 160, L"击杀 %d      死亡 %d      用时 %d 分 %d 秒",
             g_kills, g_deaths, (int)g_runTime / 60, (int)g_runTime % 60);
    gfx_text_c(SCR_W / 2, 292 + (int)((1.0f - e2) * 8.0f), buf, 19,
               mix_color(bg, 0x00E0DED0u, e2), 0);
    swprintf(buf, 160, L"命中 %d      受击 %d      格挡 %d", g_hitsDone, g_hitsTaken, g_parry);
    gfx_text_c(SCR_W / 2, 326 + (int)((1.0f - e3) * 8.0f), buf, 19,
               mix_color(bg, 0x00E0DED0u, e3), 0);

    gfx_text_c(SCR_W / 2, 372, L"成绩已写入档案日志", 15, mix_color(bg, dim, e4), 0);

    for (i = 0; i < RESULT_N; i++) {
        int y = 430 + i * 56 + (int)((1.0f - e5) * 8.0f);
        int sel = (i == g_pauseSel);
        unsigned int cItem = mix_color(bg, sel ? 0x00FBF2DCu : 0x0090889Cu, e5);
        if (sel) gfx_diamond(SCR_W / 2 - 118.0f, (float)y + 12.0f, 8.0f, cItem, (int)(240.0f * e5));
        gfx_text_c(SCR_W / 2, y, RESULT_ITEM[i], 24, cItem, sel ? 1 : 0);
    }
    gfx_text_c(SCR_W / 2, 620, L"↑ ↓ 选择    ENTER 确认", 14, mix_color(bg, dim, e5), 0);
}

void result_key(int vk)
{
    if (vk == VK_UP)   g_pauseSel = (g_pauseSel + RESULT_N - 1) % RESULT_N;
    if (vk == VK_DOWN) g_pauseSel = (g_pauseSel + 1) % RESULT_N;
    if (vk == VK_RETURN || vk == VK_SPACE) {
        if (g_pauseSel == 0) { game_new(1); g_pauseSel = 0; }
        else { g_state = S_MENU; g_pauseSel = 0; }
    }
    if (vk == VK_ESCAPE) { g_state = S_MENU; g_pauseSel = 0; }
}



