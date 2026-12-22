/* prj1: source file "prj1100.cpp"
   contains game_new(), game_step(), game_draw(), game_finish()
   游戏主循环: 固定步长(1/60)累加器 + 状态分发; 房间切换; 结算写入档案。
   横版卷轴核心公式: 屏幕坐标 = 世界坐标 - 相机偏移。
*/
#include "prj1a.h"
#include "prj1b.h"
#include <time.h>

#define STEP (1.0f / 60.0f)

static float accum = 0.0f;
static float bossGhost = 1.0f;   /* BOSS 血条的掉血残影(跟着掉血慢慢落下来) */

static void make_date(char* out)
{
    time_t t;
    struct tm* lt;
    time(&t);
    lt = localtime(&t);
    sprintf(out, "%04d-%02d-%02d", lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday);
}

void game_new(int slot)
{
    g_roomIndex = 0;
    g_deaths = 0;
    g_kills = 0;
    g_hitsDone = 0;
    g_hitsTaken = 0;
    g_parry = 0;
    g_runTime = 0.0f;
    g_runSeed = (int)(g_time * 1000.0f);
    g_result = R_DEAD;
    g_fade = 1.0f;
    g_shake = 0.0f;
    g_quake = 0.0f;
    g_hitstop = 0.0f;
    death_cancel();               /* 清掉上一局可能残留的死亡演出 */
    g_transOn = 0;
    g_bannerT = 0.0f;
    diff_compute();
    room_setup();
    interact_reset();             /* 新的一局: 书台和石碑可以再次互动 */
    room_load(0);
    player_new(g_rooms[0].spawnX, g_rooms[0].spawnY);
    g_state = S_PLAY;
    (void)slot;
    banner_show(0);               /* 开局也亮一次区域标题 */
    set_msg(L"WASD 移动  空格 跳跃  J 挥剑  S+J 下劈  W+J 上挑  L 冲刺  E 回血  ESC 暂停");
}

void game_respawn(void)
{
    Player* p = &g_player;
    int keepHp = p->hpMax;
    int keepSkill = p->skill;
    player_new(g_room->spawnX, g_room->spawnY);
    g_player.hpMax = keepHp;
    g_player.hp = keepHp;
    g_player.skill = keepSkill;   /* 重新开始本局: 已经学会的技能保留 */
    g_deaths++;
    death_cancel();
    g_transOn = 0;
    g_fade = 1.0f;
}

void game_finish(int result)
{
    Record r;
    int roomBest = g_roomIndex + 1;
    int score;

    if (g_state != S_PLAY) return;
    g_result = result;
    g_resultT0 = g_time;          /* 结算界面逐行揭示动画的起点 */
    g_transOn = 0;
    g_dying = 0;

    score = 32 + g_kills * 4 + g_hitsDone + roomBest * 9
            - g_deaths * 6 - (int)(g_runTime / 25.0f);
    if (result == R_WIN) score += 22;
    if (score < 0) score = 0;
    if (score > 100) score = 100;

    memset(&r, 0, sizeof(r));
    strncpy(r.name, g_playerName, sizeof(r.name) - 1);
    make_date(r.date);
    r.slot = 1 + (g_archive.count % 3);
    r.deaths = g_deaths;
    r.time_s = (int)g_runTime;
    r.kill = g_kills;
    r.hits = g_hitsDone;
    r.hits_taken = g_hitsTaken;
    r.room_best = roomBest;
    r.score = score;
    r.valid = 1;
    arc_add(&r);
    file_save(g_archive.path, &g_archive);

    g_pauseSel = 0;
    g_state = S_RESULT;
}

/* 过门: 载入下一间, 并把血量与回响带过去。普通过门和"漫画过场播完"都走这里 */
void game_enter_next_room(void)
{
    int keepHp = g_player.hp;
    int keepHpMax = g_player.hpMax;
    int keepSkill = g_player.skill;
    int keepSoul = g_player.soul;
    room_load(g_roomIndex + 1);
    player_new(g_room->spawnX, g_room->spawnY);
    /* 过房间不回血: 把上一关结束时剩的血带下去 */
    g_player.hpMax = keepHpMax;
    g_player.hp = keepHp;
    g_player.skill = keepSkill;   /* 技能跟着人走 */
    /* 回响也带过去: 只有在"通关"或"死亡重开"时才会清零
       (那两条路走的是 game_new / game_respawn, 那里不会恢复回响) */
    g_player.soul = (keepSoul > 9) ? 9 : keepSoul;
    g_fade = 1.0f;
    banner_show(g_roomIndex);     /* 新区域标题横幅 */
    set_msg(L"进入下一处遗迹");
}

/* 一帧逻辑: 固定步长推进, 与渲染帧率解耦。
   返回本帧真正"推进了世界"的步数 —— 0 表示这一帧的渲染间隔还没攒够一个
   STEP(1/60 秒), 世界一步都没走。主循环据此决定本帧的按键要不要留到下一帧
   (按键是"每次按下只生效一次"的边沿量, 若这一帧没有逻辑步去消费它, 它就会丢)。 */
int game_step(float dt)
{
    int steps = 0;

    if (g_state != S_PLAY || !g_room) return 0;

    accum += dt;
    if (accum > 0.25f) accum = 0.25f;
    for (;;) {
        if (accum < STEP) {
            if (accum >= STEP - 0.0015f) {
                /* 差一点点(小于 1.5ms)也算攒够: 抹掉浮点与计时的边界抖动,
                   否则帧长刚好等于 1/60 时会一直"这帧 0 步 / 下帧 2 步"来回跳 */
                accum -= STEP;
            } else if (steps == 0 && g_hitstop <= 0.0f &&
                       accum >= STEP * 0.4f && plat_game_pending()) {
                /* 补步: 这一帧还没攒够一个 STEP, 但玩家刚按了键 ——
                   提前把这一步走掉, 按键就不必再等下一帧才生效。
                   欠的时间照常从累加器里扣(允许短暂为负), 平均速度仍是 60 步/秒,
                   不会因为"按得勤"就把游戏跑快。 */
                accum -= STEP;
                if (accum < -STEP) accum = -STEP;
            } else {
                break;
            }
        } else {
            accum -= STEP;
        }
        if (g_hitstop > 0.0f) {          /* 顿帧: 整个世界停一拍 */
            g_hitstop -= STEP;
            continue;
        }
        g_runTime += STEP;
        if (g_msgTimer > 0) g_msgTimer--;

        /* 转场幕帘播放中: 世界冻结, 只推进幕帘与粒子 */
        if (trans_busy()) {
            plat_game_consume();          /* 过场里的按键不留到恢复操作之后 */
            trans_step(STEP);
            fx_step(STEP);
            if (g_state != S_PLAY) { accum = 0.0f; return steps; }
            continue;
        }
        /* 死亡演出播放中: 世界冻结, 魂光粒子与相机继续 */
        if (death_active()) {
            plat_game_consume();
            death_step(STEP);
            fx_step(STEP);
            cam_follow(STEP);
            if (g_state != S_PLAY) { accum = 0.0f; return steps; }
            continue;
        }

        steps++;

        if (g_fade > 0.0f) g_fade -= STEP * 2.2f;
        if (g_fade < 0.0f) g_fade = 0.0f;
        banner_step(STEP);

        player_step(STEP);                /* 玩家逻辑读挂起的按键 */
        plat_game_consume();              /* 读完了才清: 一次按下只被一个逻辑步看到
                                             (顿帧分支不消费 —— 顿帧里按的跳跃留到恢复后生效) */
        enemy_step(STEP);
        eproj_step(STEP);
        if (g_room->hasBoss) boss_step(STEP);
        fx_step(STEP);
        /* 本帧若已出胜负结算(BOSS 倒下等), 立即停步, 避免在非游戏状态继续推进世界 */
        if (g_state != S_PLAY) { accum = 0.0f; return steps; }
        if (death_active()) continue;    /* 玩家本帧刚倒下: 下一帧起冻结世界播演出 */
        if (interact_step()) return steps;    /* 碰到书台/石碑: 进入剧情对话 */
        cam_follow(STEP);

        /* 出口: 走到门边进入下一房间(幕帘全遮的瞬间换房间, 再撤开露出) */
        if (g_room->exitX >= 0.0f && g_player.hp > 0 &&
            g_player.x > g_room->exitX && g_player.x < g_room->exitX + 90.0f) {
            if (g_roomIndex < ROOM_MAX - 1) {
                /* 下一间是 BOSS 关: 先播漫画过场, 播完由过场模块调用 game_enter_next_room() */
                if (g_storyOn && g_rooms[g_roomIndex + 1].hasBoss && cutscene_start()) return steps;
                trans_start(TRANS_WIPE, ACT_NEXT_ROOM);
            }
        }
    }
    return steps;
}

/* ---------- 场景绘制 ---------- */
static void draw_platform(Platform* pl)
{
    float x = pl->x - cam_x();
    float y = pl->y - cam_y();
    float w = pl->w, h = pl->h;
    if (x > SCR_W + 40.0f || x + w < -40.0f) return;

    if (pl->kind == 2) {                 /* 单向木栈/断桥 */
        gfx_rect_a(x, y, w, h, 0x00181A26u, 250);
        gfx_rect_a(x, y, w, 3.0f, 0x00706A88u, 240);
        gfx_rect_a(x, y + 3.0f, w, 2.0f, 0x00303444u, 200);
        /* 悬吊铁链 */
        gfx_line(x + 10.0f, y + h, x + 14.0f, y + h + 34.0f, 2.0f, 0x00101218u, 210);
        gfx_line(x + w - 14.0f, y + h, x + w - 20.0f, y + h + 26.0f, 2.0f, 0x00101218u, 210);
        gfx_circle(x + 14.0f, y + h + 36.0f, 2.0f, 0x005A5470u, 180);
        return;
    }

    /* 石台: 深色主体 + 亮顶面 + 底部暗边, 靠明度差把平台从背景里拉出来 */
    /* 贴地的那一段往下多画 44px: 巨钟砸地时镜头会上下晃, 不补这一段,
       屏幕底边就会露出一条天空色 —— 整个世界都在震, 只有地面没跟上就穿帮了。 */
    {
        float ex = (pl->y + pl->h >= 700.0f) ? 44.0f : 0.0f;
        gfx_rect(x, y, w, h + ex, 0x00182038u);
        gfx_rect(x, y + h - 5.0f + ex, w, 5.0f, 0x00070A12u);
        gfx_rect_a(x, y + h - 14.0f + ex, w, 9.0f, 0x00000000u, 70);
    }
    gfx_rect(x, y, w, 9.0f, 0x00323C5Cu);
    gfx_rect(x, y, w, 2.0f, 0x00A6B2DAu);
    gfx_rect(x, y + 9.0f, w, 2.0f, 0x00121828u);

    /* 砖缝 */
    {
        float bx;
        for (bx = x + 20.0f; bx < x + w - 8.0f; bx += 36.0f)
            gfx_rect_a(bx, y + 6.0f, 1.0f, h - 12.0f, 0x00080C16u, 160);
        for (bx = x + 8.0f; bx < x + w - 30.0f; bx += 72.0f) {
            gfx_rect_a(bx, y + 12.0f, 34.0f, 1.0f, 0x00080C16u, 130);
            gfx_rect_a(bx + 34.0f, y + 24.0f, 38.0f, 1.0f, 0x00080C16u, 130);
        }
        /* 斜向裂纹 */
        for (bx = x + 60.0f; bx < x + w - 40.0f; bx += 130.0f) {
            float k = hashf((int)((pl->x + bx) * 0.21f));
            if (k < 0.55f) continue;
            gfx_line(bx, y + 8.0f, bx + 12.0f, y + 20.0f, 1.0f, 0x00070A14u, 150);
            gfx_line(bx + 12.0f, y + 20.0f, bx + 6.0f, y + h - 10.0f, 1.0f, 0x00070A14u, 140);
        }
    }
    /* 断崖断面: 让平台边缘看起来是"岩体", 而不是一块悬空的板 */
    {
        int k;
        for (k = 0; k < 8; k++) {
            int a = 120 - k * 15;
            if (a <= 0) break;
            gfx_rect_a(x + 2.0f, y + h + (float)k * 12.0f, 26.0f, 12.0f, 0x0005070Eu, a);
            gfx_rect_a(x + w - 28.0f, y + h + (float)k * 12.0f, 26.0f, 12.0f, 0x0005070Eu, a);
        }
    }

    /* 苔藓 */
    {
        float gx;
        for (gx = 12.0f; gx < w - 12.0f; gx += 43.0f) {
            float k = hashf((int)((pl->x + gx) * 0.37f) + 7);
            if (k < 0.42f) continue;
            gfx_circle(x + gx, y + 1.0f, 3.0f + k * 4.5f, 0x002C4436u, 190);
            if (k > 0.78f)
                gfx_line(x + gx, y + 2.0f, x + gx + 2.0f, y + 14.0f + k * 22.0f,
                         2.0f, 0x00345040u, 165);
        }
    }
}

void draw_world(void)
{
    int i;
    bg_draw();

    /* 出口之门: 石拱门 + 门内的冷光 */
    if (g_room->exitX >= 0.0f) {
        float ex = g_room->exitX - cam_x();
        float ey = 650.0f - cam_y();
        float pulse = 0.75f + 0.25f * (float)sin((double)(g_time * 1.6f));
        /* 门内光 */
        gfx_glow(ex + 38.0f, ey - 78.0f, 130.0f * pulse, 0x0090B8FFu, 55);
        /* 石框 */
        gfx_rect_a(ex - 14.0f, ey - 176.0f, 104.0f, 176.0f, 0x00101426u, 240);
        gfx_circle(ex + 38.0f, ey - 176.0f, 52.0f, 0x00101426u, 240);
        /* 门洞 */
        gfx_rect_a(ex + 2.0f, ey - 156.0f, 72.0f, 156.0f, 0x00223A6Eu, 220);
        gfx_circle(ex + 38.0f, ey - 156.0f, 36.0f, 0x00223A6Eu, 220);
        /* 门芯亮面 */
        gfx_rect_a(ex + 12.0f, ey - 140.0f, 52.0f, 140.0f, 0x006A90D8u, (int)(110 * pulse));
        gfx_circle(ex + 38.0f, ey - 140.0f, 26.0f, 0x0090B8F0u, (int)(120 * pulse));
        /* 门上拱石 */
        gfx_ring(ex + 38.0f, ey - 156.0f, 38.0f, 50.0f, 0x00262C44u, 200);
        /* 地面反光 */
        gfx_rect_a(ex - 10.0f, ey - 2.0f, 96.0f, 2.0f, 0x00A0C0FFu, 120);
    }

    for (i = 0; i < g_room->plCount; i++) draw_platform(&g_room->pl[i]);
    interact_draw();              /* 场景物件: 书台 / 石碑 */

    enemy_draw();

    /* 玩家在 BOSS 之下, 但小怪之后 */
    player_draw();

    if (g_room->hasBoss) boss_draw();

    fx_draw();
    fg_draw();
}

/* ---------- HUD ---------- */
void game_draw(void)
{
    int i;
    wchar_t buf[128];
    unsigned int gold = 0x00E8D8A8u;
    unsigned int dim  = 0x00A8A8C0u;

    draw_world();
    skill_draw_hud();             /* 左上角: 已习得的技能 */

    /* 左上: 罗盘星 + 生命菱形 */
    gfx_line(44.0f, 26.0f, 44.0f, 62.0f, 2.0f, gold, 200);
    gfx_line(26.0f, 44.0f, 62.0f, 44.0f, 2.0f, gold, 200);
    gfx_diamond(44.0f, 44.0f, 8.0f, gold, 180);
    for (i = 0; i < g_player.hpMax; i++) {
        int c = (i < g_player.hp) ? 0x00F0E8D0u : 0x00404058u;
        gfx_diamond(84.0f + i * 30.0f, 44.0f, 9.0f, 0x00000000u, 120);
        gfx_diamond(84.0f + i * 30.0f, 44.0f, 7.5f, c, 240);
    }

    /* 右上: 回响(能量) */
    gfx_circle(1200.0f, 44.0f, 15.0f, 0x00101830u, 200);
    gfx_ring(1200.0f, 44.0f, 12.0f, 15.0f, 0x00C0B080u, 140);
    for (i = 0; i < 3; i++)
        gfx_circle(1200.0f, 44.0f, 3.0f + (float)i * 3.0f, 0x00A0C8FFu, 40 + g_player.soul * 6);
    swprintf(buf, 128, L"%d", g_player.soul);
    gfx_text(1226.0f, 30.0f, buf, 20, gold, 1);

    /* 顶部中央: 房间名 + 用时 */
    gfx_text_c(SCR_W / 2, 26, room_name_w(g_roomIndex), 22, 0x00E8E0F8u, 0);
    swprintf(buf, 128, L"%d:%02d   死亡 %d", (int)g_runTime / 60, (int)g_runTime % 60, g_deaths);
    gfx_text_c(SCR_W / 2, 56, buf, 15, dim, 0);

    /* BOSS 血条: 分段(三段不等长) + 掉血残影 + 数字, 狂化时整条变红抖动 */
    if (g_room->hasBoss && g_boss.alive) {
        float w = 620.0f;
        float x = (SCR_W - w) * 0.5f;
        float y = 606.0f;
        float r = (float)g_boss.hp / (float)g_boss.hpMax;
        float m2 = (float)g_boss.hpMark2 / (float)g_boss.hpMax;
        float m3 = (float)g_boss.hpMark3 / (float)g_boss.hpMax;
        float seg1 = 1.0f, seg2 = m2, seg3 = m3;       /* 各段右端的比例位置 */
        float jitter = g_boss.rage ? (float)sin((double)g_time * 26.0) * 1.6f : 0.0f;

        if (r > bossGhost) bossGhost = r;              /* 重开/加血: 残影直接对齐 */
        else bossGhost += (r - bossGhost) * 0.08f;     /* 掉血: 白色残影慢慢落下来 */

        gfx_text_c(SCR_W / 2, 552, L"守 钟 人", 19, gold, 1);
        gfx_text_c(SCR_W / 2, 578, L"THE BELL KEEPER", 11, 0x00887A6Cu, 0);

        /* 底槽 */
        gfx_rect_a(x, y, w, 16.0f, 0x00040810u, 235);
        gfx_rect_a(x, y, w, 16.0f, g_boss.rage ? 0x00301418u : 0x00101828u, 120);
        /* 残影(刚掉掉的那一截) */
        gfx_rect(x, y, w * bossGhost, 16.0f, 0x00E8D8B0u);
        /* 主体: 中间一段比首尾暗一档, 一眼能看出三段 */
        gfx_rect(x + jitter, y, w * r, 16.0f, 0x00A83048u);
        gfx_rect(x + jitter, y + 10.0f, w * r, 6.0f, 0x00802038u);
        gfx_rect(x + jitter, y, w * r, 3.0f, g_boss.rage ? 0x00FF9090u : 0x00E06878u);
        /* 分段刻度 */
        gfx_rect(x + w * seg2, y - 2.0f, 2.0f, 20.0f, 0x00D8C090u);
        gfx_rect(x + w * seg3, y - 2.0f, 2.0f, 20.0f, 0x00D8C090u);
        gfx_rect_a(x, y, w, 1.0f, 0x00D8C090u, 90);
        gfx_rect_a(x, y + 15.0f, w, 1.0f, 0x00000000u, 140);

        /* 血量数字 + 阶段标签 */
        swprintf(buf, 128, L"%d / %d", (g_boss.hp > 0) ? g_boss.hp : 0, g_boss.hpMax);
        gfx_text_c(SCR_W / 2, (int)(y + 20.0f), buf, 13, 0x00C8B0A0u, 0);
        swprintf(buf, 128, L"%ls", g_boss.phase == 1 ? L"觉醒 · 半兽化的古神"
                 : (g_boss.phase == 2 ? L"堕化 · 完全黑暗化" : L"终焉 · 虚空之神"));
        gfx_text_r((int)(x + w), 552, buf, 15, dim, 0);
        if (g_boss.rage)
            gfx_text_r((int)(x + w), 578, L"狂 化 · 撞上两格血", 13, 0x00FF7080u, 0);
    }

    /* 区域标题横幅(进新房间时的淡入淡出大字) */
    banner_draw();

    /* 提示语 */
    if (g_msgTimer > 0 && g_msg[0]) {
        int a = (g_msgTimer > 30) ? 210 : (int)(g_msgTimer / 30.0f * 210);
        gfx_rect_a(0, 690, SCR_W, 30, 0x00000000u, a / 3);
        gfx_text_c(SCR_W / 2, 696, g_msg, 16, 0x00D8D8E8u, 0);
    }

    /* 死亡演出压暗 与 转场幕帘: 盖住包括 HUD 在内的一切 */
    death_draw();
    trans_draw();

    /* 转场黑幕 */
    if (g_fade > 0.0f) {
        int a = (int)(g_fade * 255.0f);
        gfx_rect_a(0, 0, SCR_W, SCR_H, 0x00000000u, a);
    }
}

