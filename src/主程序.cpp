/* prj1: source file "prj1000.cpp"
   contains WinMain()  —— 程序入口
   主函数只做三件事: 初始化、按状态分发输入、按状态分发绘制与逻辑推进。
   这就是任务书所说的"主菜单 + 单入口单出口"的结构化程序框架。
*/
#include "prj1a.h"
#include "prj1b.h"

static int any_key(void)
{
    int i;
    for (i = 0; i < MAX_KEY; i++)
        if (key_press(i)) return i;
    return 0;
}

static void dispatch_key(int k)
{
    if (k == 0) return;
    switch (g_state) {
    case S_MENU:   menu_key(k);   break;
    case S_PAUSE:  pause_key(k);  break;
    case S_MAP:    map_key(k);    break;
    case S_HELP:   help_key(k);   break;
    case S_LOG:    arc_key(k);    break;
    case S_STATS:  stats_key(k);  break;
    case S_RANK:   rank_key(k);   break;
    case S_RESULT: result_key(k); break;
    case S_CUT:    cutscene_key(k); break;
    case S_TALK:   talk_key(k);   break;
    case S_PLAY:
        /* 死亡演出播放的 1 秒里不允许暂停, 保证演出完整 */
        if (k == VK_ESCAPE && !death_active()) {
            g_state = S_PAUSE;
            g_pauseSel = 0;
            g_pauseT0 = g_time;     /* 暂停界面压暗动画的起点 */
        }
        break;
    }
}

static void dispatch_draw(void)
{
    switch (g_state) {
    case S_MENU:   menu_draw();   break;
    case S_PLAY:   game_draw();   break;
    case S_PAUSE:  pause_draw();  break;
    case S_MAP:    map_draw();    break;
    case S_HELP:   help_draw();   break;
    case S_LOG:    arc_draw();    break;
    case S_STATS:  stats_draw();  break;
    case S_RANK:   rank_draw();   break;
    case S_RESULT: result_draw(); break;
    case S_CUT:    cutscene_draw(); break;
    case S_TALK:   talk_draw();   break;
    }
}

/* ---------- 自动化验收: 渲染若干帧并抓图 ---------- */
static void sim(int frames)
{
    int i;
    for (i = 0; i < frames; i++) {
        g_time += 1.0f / 60.0f;
        if (g_msgTimer > 0) g_msgTimer--;
        game_step(1.0f / 60.0f);
        if (g_state == S_CUT) cutscene_step(1.0f / 60.0f);
        if (g_state == S_TALK) talk_step(1.0f / 60.0f);
        dispatch_draw();
    }
}

static void shot_mode(void)
{
    g_storyOn = 0;               /* 过场和互动都由下面的脚本自己安排 */

    /* 1. 主菜单 */
    g_state = S_MENU;
    g_menuSel = 0;
    sim(4);
    plat_shot("shot_1_menu.bmp");

    /* 2. 第一房间: 跑动 + 跳跃 + 攻击 */
    game_new(1);
    g_fade = 0.0f;
    plat_set_key('D', 1);
    sim(40);
    plat_set_key(VK_SPACE, 1);
    sim(6);
    plat_set_key(VK_SPACE, 0);
    sim(10);
    plat_shot("shot_2_room1.bmp");
    plat_set_key('J', 1);
    sim(6);
    plat_set_key('J', 0);
    sim(2);
    plat_shot("shot_3_attack.bmp");
    /* 下劈突进: 直接抬到空中, 按住 S 再挥剑, 抓突进的那两帧 */
    plat_set_key('D', 0);
    sim(6);
    g_player.y -= 190.0f;
    g_player.vy = 0.0f;
    g_player.onGround = 0;
    g_player.face = 1;
    sim(1);
    plat_set_key('S', 1);
    plat_set_key('J', 1);
    sim(2);
    plat_shot("shot_3b_dive.bmp");
    plat_set_key('J', 0);
    plat_set_key('S', 0);
    sim(40);

    /* 四段连击各抓一帧 */
    {
        static const char* NM[4] = { "shot_3c_combo1.bmp", "shot_3d_combo2.bmp",
                                     "shot_3e_combo3.bmp", "shot_3f_combo4.bmp" };
        int k;
        g_player.y = 650.0f;
        g_player.vy = 0.0f;
        g_player.onGround = 1;
        g_player.face = 1;
        sim(4);
        enemy_clear();
        enemy_spawn(E_WRAITH, g_player.x + 54.0f, 646.0f);
        for (k = 0; k < 4; k++) {
            g_enemies[0].x = g_player.x + 54.0f;
            g_enemies[0].timer = 0.0f;
            g_player.iframe = 9.0f;
            plat_set_key('J', 0);
            sim(2);
            plat_set_key('J', 1);
            sim(1);
            plat_set_key('J', 0);
            sim(3);
            plat_shot(NM[k]);
            sim(9);
        }
    }

    /* 2b. 场景互动: 走到书台前 → 剧情对话(打字机) → 二选一 → 习得技能的特效 */
    g_storyOn = 1;
    g_player.x = 1340.0f;
    g_player.y = 545.0f;
    g_player.vy = 0.0f;
    g_player.onGround = 1;
    sim(2);
    sim(44);
    plat_shot("shot_talk_1.bmp");
    talk_key(VK_RETURN);
    sim(20);
    plat_shot("shot_talk_2.bmp");
    talk_key('J');
    sim(40);
    plat_shot("shot_talk_fx.bmp");
    g_state = S_PLAY;
    g_storyOn = 0;

    /* 3. 第二房间 */
    room_load(1);
    player_new(240.0f, 648.0f);
    g_player.face = 1;
    g_fade = 0.0f;
    sim(20);
    plat_set_key('D', 0);
    sim(20);
    /* 格挡: 一根骨刺飞过来, 用剑刃打碎它 */
    enemy_clear();
    g_player.x = 420.0f;
    g_player.y = 650.0f;
    g_player.vy = 0.0f;
    g_player.onGround = 1;
    g_player.face = 1;
    g_player.hp = 5;
    sim(4);
    eproj_spawn(EP_SPIKE, g_player.x + 112.0f, g_player.y - 30.0f, -420.0f, -20.0f, 1, 2.0f);
    plat_set_key('J', 1);
    sim(8);
    plat_set_key('J', 0);
    plat_shot("shot_3g_parry.bmp");
    sim(16);

    /* 3h. 上挑(W+J): 把钟仆挑到空中, 抓"已经离地、还没落地"的那一帧 */
    enemy_clear();
    player_new(260.0f, 650.0f);
    g_player.face = 1;
    g_player.hp = g_player.hpMax;
    enemy_spawn(E_SERVANT, 300.0f, 650.0f);
    sim(3);
    plat_set_key('W', 1);
    plat_set_key('J', 1);
    sim(2);
    plat_set_key('J', 0);
    sim(10);
    plat_set_key('W', 0);
    plat_shot("shot_3h_upper.bmp");
    sim(30);
    /* 3b. 进 BOSS 关之前的漫画过场: 三格各抓一帧, 再抓一帧换格到一半(交叉淡入淡出) */
    cutscene_start();
    sim(60);
    plat_shot("shot_cut_1.bmp");
    cutscene_key('J');
    sim(36);
    plat_shot("shot_cut_xfade.bmp");
    sim(40);
    plat_shot("shot_cut_2.bmp");
    cutscene_key('J');
    sim(80);
    plat_shot("shot_cut_3.bmp");
    g_state = S_PLAY;

    /* 4. BOSS 房间 */
    room_load(2);
    player_new(260.0f, 648.0f);
    g_fade = 0.0f;
    g_player.hp = 8;
    g_player.hpMax = 8;
    sim(70);
    g_boss.x = 900.0f;
    plat_shot("shot_5_boss.bmp");
    /* 阶段变身: 过场 / 第二阶段 / 第三阶段 */
    g_player.hp = 8;
    g_player.hpMax = 8;
    g_player.x = 120.0f;
    g_boss.hp = g_boss.hpMax / 2;
    boss_step(1.0f / 60.0f);
    sim(12);
    g_boss.x = 900.0f;
    plat_shot("shot_5b_trans.bmp");
    sim(100);
    g_boss.x = 900.0f;
    plat_shot("shot_5c_phase2.bmp");
    g_boss.hp = g_boss.hpMax / 5;
    boss_step(1.0f / 60.0f);
    sim(110);
    g_boss.x = 900.0f;
    plat_shot("shot_5d_phase3.bmp");

    /* 4b. 巨钟砸地那一下: 整个世界都在震(镜头摇晃) */
    g_player.hp = 8;
    g_player.x = 300.0f;
    g_boss.hp = g_boss.hpMark3;      /* 压到三阶段线, 触发巨钟降临 */
    {
        int k;
        for (k = 0; k < 220; k++) { sim(1); if (g_quake > 12.0f) break; }
        plat_shot("shot_5e_bellquake.bmp");
    }

    /* 4c. 三阶段招牌技特写: 地面预警柱 / 落雷 / 旋涡弹幕 / 弹跳球 */
    boss_reset();
    g_boss.phase = 3;
    g_boss.x = 900.0f;
    g_boss.y = 620.0f;
    g_boss.invuln = 0;
    g_boss.hp = g_boss.hpMark3;
    g_player.hp = 8;
    g_player.hpMax = 8;
    g_player.x = 320.0f;

    boss_force_summon(BATK_PILLAR);
    sim(26);
    g_boss.x = 900.0f;
    plat_shot("shot_5f_pillar.bmp");

    boss_force_summon(BATK_FALL);
    sim(26);
    g_boss.x = 900.0f;
    plat_shot("shot_5g_fall.bmp");

    boss_force_summon(BATK_SPIRAL);
    sim(36);
    g_boss.x = 900.0f;
    plat_shot("shot_5h_spiral.bmp");

    boss_force_summon(BATK_BOUNCE);
    sim(32);
    g_boss.x = 900.0f;
    plat_shot("shot_5i_bounce.bmp");

    /* 4d. 这一版新加的四个招式 + 新血条 */
    boss_reset();
    g_boss.phase = 3;
    g_boss.x = 1000.0f;
    g_boss.y = 620.0f;
    g_boss.invuln = 0;
    g_boss.hp = g_boss.hpMark3 + 20;
    g_player.hp = 8;
    g_player.hpMax = 8;
    g_player.x = 260.0f;

    boss_force_summon(BATK_FISSURE);
    sim(22);
    g_boss.x = 1000.0f;
    plat_shot("shot_5j_fissure.bmp");

    boss_force_summon(BATK_WAVE3);
    sim(22);
    g_boss.x = 1000.0f;
    plat_shot("shot_5k_wave3.bmp");

    boss_force_summon(BATK_MINION);
    sim(30);
    g_boss.x = 1000.0f;
    plat_shot("shot_5l_minion.bmp");

    /* 狂化血条: 血量压到 20% 以下, 血条变红并标出"狂化" */
    g_boss.hp = g_boss.hpMax / 6;
    sim(6);
    g_boss.x = 1000.0f;
    plat_shot("shot_5m_rage.bmp");

    boss_force_summon(BATK_PULL);
    sim(14);
    g_boss.x = 1000.0f;
    plat_shot("shot_5n_pull.bmp");



    /* 5. 档案界面 */
    g_state = S_LOG;
    g_logMode = 0;
    g_logCursor = 0;
    sim(2);
    plat_shot("shot_6_archive.bmp");

    /* 6. 统计报表 */
    g_state = S_STATS;
    sim(2);
    plat_shot("shot_7_stats.bmp");

    /* 7. 排行榜 */
    g_state = S_RANK;
    sim(2);
    plat_shot("shot_8_rank.bmp");

    /* 8. 地图 */
    g_state = S_MAP;
    sim(2);
    plat_shot("shot_9_map.bmp");

    /* 9. 结算: 逐行揭示动画播完再抓; 暂停界面单独画一帧再抓 */
    g_state = S_PLAY;
    game_finish(R_WIN);
    g_pauseSel = 0;
    sim(100);
    plat_shot("shot_10_result.bmp");
    g_state = S_PAUSE;
    g_pauseSel = 0;
    g_pauseT0 = g_time - 1.0f;      /* 让暂停压暗动画直接播完 */
    pause_draw();
    plat_shot("shot_11_pause.bmp");

    /* 10. 转场动画专拍: 区域标题横幅 + 过门幕帘的三个阶段 */
    g_state = S_PLAY;
    game_new(1);
    g_fade = 0.0f;
    sim(50);
    plat_shot("shot_t_banner.bmp");       /* 区域标题淡入 */
    sim(80);
    trans_start(TRANS_WIPE, ACT_NEXT_ROOM);
    sim(12);
    plat_shot("shot_t_wipe1.bmp");        /* 幕帘盖到一半 */
    sim(14);
    plat_shot("shot_t_wipe2.bmp");        /* 换完房间, 幕帘开始撤开 */
    sim(40);
    plat_shot("shot_t_wipe3.bmp");        /* 新房间露出 + 新区域标题 */

    /* 11. 死亡演出专拍: 白闪 -> 压暗 -> 结算 */
    g_state = S_PLAY;
    game_new(1);
    g_fade = 0.0f;
    sim(20);
    g_player.hp = 1;
    g_player.iframe = 0.0f;
    player_hurt(1, 1);
    sim(20);
    plat_shot("shot_t_death1.bmp");       /* 白闪与魂光粒子 */
    sim(40);
    plat_shot("shot_t_death2.bmp");       /* 画面沉入黑暗 */
    sim(110);
    plat_shot("shot_t_death3.bmp");       /* 结算界面揭示完毕 */

    /* 12. 巨钟降临过场专拍: 钟降 -> 接触变身 -> 空中大招 */
    g_state = S_PLAY;
    game_new(1);
    room_load(2);
    boss_reset();
    g_fade = 0.0f;
    sim(20);
    sim(190);                              /* 等区域标题横幅播完再开拍 */
    g_boss.hp = g_boss.hpMax * 20 / 100;
    sim(45);
    plat_shot("shot_t_bell1.bmp");        /* 巨钟降到半空, BOSS 升起迎钟 */
    sim(120);
    plat_shot("shot_t_bell2.bmp");        /* 落到钟顶接触, 变身白闪 */
    sim(150);
    plat_shot("shot_t_bell3.bmp");        /* 空中大招: 虚空弹放射 + 冲击波 */

    g_running = 0;
}

/* ---------- 自检: 档案系统 7 项功能逐条验证 ---------- */
static void selftest_mode(void)
{
    FILE* fp;
    Record r;
    int ok = 0, fail = 0;
    int hit[8];
    int n;
    int i, total = 0, sd = 0, st = 0;
    float avg = 0, hr = 0;
    float rate[ROOM_MAX];
    int seg[5];

    fp = fopen("selftest.txt", "w");
    if (!fp) { g_running = 0; return; }

    fprintf(fp, "==== 终焉之境 自检报告 ====\n");
    fprintf(fp, "功能1 数据文件管理\n");
    g_archive.count = 0;
    fprintf(fp, "  新建档案库: %s\n", arc_open_new() ? "通过" : "失败");
    fprintf(fp, "  打开档案库: %s\n", arc_open_old() ? "通过" : "失败");

    fprintf(fp, "功能2 增加记录\n");
    for (i = 0; i < 4; i++) {
        memset(&r, 0, sizeof(r));
        sprintf(r.name, "Tester%d", i);
        strcpy(r.date, "2026-12-14");
        r.slot = 1 + i % 3;
        r.deaths = i;
        r.time_s = 60 + i * 30;
        r.kill = i * 2;
        r.hits = 10 + i * 5;
        r.hits_taken = 3 + i;
        r.room_best = 1 + i % 3;
        r.score = 50 + i * 15;
        r.valid = 1;
        if (arc_add(&r)) ok++; else fail++;
    }
    fprintf(fp, "  插入 4 条: %d 成功 / %d 失败\n", ok, fail);

    fprintf(fp, "功能3 显示与查询\n");
    n = arc_query("Tester2", hit, 8);
    fprintf(fp, "  按代号查询 'Tester2': 命中 %d 条\n", n);
    n = arc_query("2026-12", hit, 8);
    fprintf(fp, "  按日期查询 '2026-12': 命中 %d 条\n", n);

    fprintf(fp, "功能4 修改\n");
    fprintf(fp, "  改 Tester0 -> Hero: %s\n", arc_modify(0, "Hero") ? "通过" : "失败");
    fprintf(fp, "  当前代号: %s\n", g_archive.rec[0].name);

    fprintf(fp, "功能5 逻辑删除与物理删除\n");
    fprintf(fp, "  逻辑删除第 2 条: %s, valid=%d\n",
            arc_del_logic(1) ? "通过" : "失败", g_archive.rec[1].valid);
    fprintf(fp, "  恢复第 2 条: %s, valid=%d\n",
            arc_restore(1) ? "通过" : "失败", g_archive.rec[1].valid);
    {
        int before = g_archive.count;
        arc_del_phys(3);
        fprintf(fp, "  物理删除第 4 条: 条数 %d -> %d\n", before, g_archive.count);
    }

    fprintf(fp, "功能6 统计\n");
    stat_overview(&total, &sd, &st, &avg, &hr, NULL);
    stat_room_rate(rate);
    stat_score_seg(seg, &total);
    fprintf(fp, "  有效记录 %d, 累计死亡 %d, 累计时长 %d s, 平均分 %.1f, 命中率 %.1f%%\n",
            total, sd, st, (double)avg, (double)hr);
    fprintf(fp, "  各房间通过率: %.0f%% %.0f%% %.0f%%\n",
            (double)rate[0], (double)rate[1], (double)rate[2]);
    fprintf(fp, "  分数分段: ");
    for (i = 0; i < 5; i++) fprintf(fp, "%d ", seg[i]);
    fprintf(fp, "\n");

    fprintf(fp, "功能7 排序\n");
    {
        Record top[8];
        int tn = 0;
        g_rankBy = 0;
        build_rank(top, &tn, 0);
        fprintf(fp, "  按得分前 %d 名: ", tn);
        for (i = 0; i < tn; i++) fprintf(fp, "%s(%d) ", top[i].name, top[i].score);
        fprintf(fp, "\n");
        build_rank(top, &tn, 1);
        fprintf(fp, "  按用时前 %d 名: ", tn);
        for (i = 0; i < tn; i++) fprintf(fp, "%s(%ds) ", top[i].name, top[i].time_s);
        fprintf(fp, "\n");
    }

    fprintf(fp, "房间图 BFS 最短路线: 0->2 = %d 个房间\n", room_path_len(0, 2));

    fprintf(fp, "物理常数: 重力 %.0f, 跳跃 %.0f, 冲刺 %.0f x %.2fs = %.0f px\n",
            (double)GRAVITY, (double)JUMP_V, (double)DASH_SPEED, (double)DASH_TIME,
            (double)(DASH_SPEED * DASH_TIME));

    fclose(fp);
    g_running = 0;
}

/* ---------- 机制验收: 逐条验证物理与战斗数值 ---------- */
static float run_frames(int n)
{
    int i;
    for (i = 0; i < n; i++) {
        g_time += 1.0f / 60.0f;
        g_hitstop = 0.0f;
        game_step(1.0f / 60.0f);
        plat_end_frame();
    }
    return g_player.x;
}

static void mech_mode(void)
{
    FILE* fp = fopen("mech.txt", "w");
    float x0, x1, y0, y1;
    Player* p = &g_player;
    int i;
    if (!fp) { g_running = 0; return; }

    g_storyOn = 0;               /* 自检不走剧情, 只测数值 */

    fprintf(fp, "==== 终焉之境 机制自检 ====\n");

    /* 1 水平移动 */
    game_new(1);
    g_fade = 0.0f;
    plat_set_key('D', 1);
    run_frames(40);
    x1 = p->x;
    fprintf(fp, "1 移动: 40 帧后 x = %.1f (初速峰值 %.0f, 上限 %.0f)  %s\n",
            (double)x1, (double)p->vx, (double)RUN_SPEED, x1 > 260.0f ? "通过" : "失败");
    plat_set_key('D', 0);
    run_frames(20);

    /* 2 跳跃高度(按住不放, 跳满) */
    y0 = p->y;
    plat_set_key(VK_SPACE, 1);
    {
        float minY = y0;
        for (i = 0; i < 90; i++) {
            run_frames(1);
            if (p->y < minY) minY = p->y;
        }
        plat_set_key(VK_SPACE, 0);
        fprintf(fp, "2 跳跃: 最高上升 %.1f px (理论 %.1f)  %s\n",
                (double)(y0 - minY), (double)(JUMP_V * JUMP_V / (2.0f * GRAVITY)),
                (y0 - minY) > 110.0f ? "通过" : "失败");
    }
    run_frames(30);

    /* 3 冲刺位移 */
    x0 = p->x;
    plat_set_key('L', 1);
    run_frames(2);
    plat_set_key('L', 0);
    run_frames(12);
    x1 = p->x;
    fprintf(fp, "3 冲刺: 位移 %.1f px (理论 %.1f)  %s\n",
            (double)(x1 - x0), (double)(DASH_SPEED * DASH_TIME),
            (x1 - x0) > 110.0f ? "通过" : "失败");
    run_frames(30);

    /* 4 攻击命中与击杀 */
    {
        int aliveBefore, aliveAfter, k;
        enemy_clear();
        enemy_spawn(E_WRAITH, p->x + 40.0f, p->y);
        g_enemies[0].hp = 6;
        aliveBefore = enemy_count_alive();
        for (k = 0; k < 2; k++) {
            g_enemies[0].x = p->x + 40.0f;          /* 固定靶位, 只看判定 */
            plat_set_key('J', 1);
            run_frames(3);
            plat_set_key('J', 0);
            run_frames(18);
        }
        fprintf(fp, "4 攻击: 敌人血量 6 -> %d (每刀 3 点)   命中次数 %d\n",
                g_enemies[0].alive ? g_enemies[0].hp : 0, g_hitsDone);
        aliveAfter = enemy_count_alive();
        fprintf(fp, "   两刀后存活数 %d -> %d  击杀数 %d  %s\n",
                aliveBefore, aliveAfter, g_kills, aliveAfter < aliveBefore ? "通过" : "失败");
    }

    /* 5 下劈弹跳 */
    {
        enemy_clear();
        plat_set_key('D', 1);
        run_frames(10);
        plat_set_key('D', 0);
        p->y -= 60.0f;                              /* 抬到空中 */
        run_frames(1);                              /* 让 onGround 刷新 */
        enemy_spawn(E_WRAITH, p->x + 4.0f, p->y + 70.0f);
        p->vy = 200.0f;                             /* 正在下落 */
        p->iframe = 9.0f;                           /* 别让接触伤害顶掉弹起速度 */
        plat_set_key('S', 1);
        plat_set_key('J', 1);
        {
            float minVy = 0.0f, yAtHit = 0.0f;
            int hitHp = 0;
            for (i = 0; i < 26; i++) {
                if (i == 3) plat_set_key('J', 0);
                run_frames(1);
                if (p->vy < minVy) minVy = p->vy;

                if (hitHp == 0 && g_enemies[0].hp < 6) { hitHp = 1; yAtHit = p->y; }
            }
            plat_set_key('S', 0);
            fprintf(fp, "5 下劈: 弹起峰值 vy = %.0f (应为 %.0f), 弹起高度约 %.0f px  %s\n",
                    (double)minVy, (double)POGO_V,
                    (double)(POGO_V * POGO_V / (2.0f * GRAVITY)),
                    minVy < -400.0f ? "通过" : "失败");
            (void)yAtHit;
        }
    }
    run_frames(40);

    /* 6 BOSS 阶段 */
    {
        room_load(2);
        player_new(200.0f, 648.0f);
        g_fade = 0.0f;
        fprintf(fp, "6 BOSS: 初始血量 %d, 阶段 %d\n", g_boss.hp, g_boss.phase);
        g_boss.hp = g_boss.hpMax * 50 / 100;
        boss_step(1.0f / 60.0f);
        for (i = 0; i < 100; i++) boss_step(1.0f / 60.0f);   /* 等 1.5 秒变身过场走完 */
        fprintf(fp, "   血量降到 50%% -> 阶段 %d  %s\n", g_boss.phase, g_boss.phase == 2 ? "通过" : "失败");
        g_boss.hp = g_boss.hpMax * 20 / 100;
        boss_step(1.0f / 60.0f);
        fprintf(fp, "   血量降到 20%% -> 阶段 %d  %s\n", g_boss.phase, g_boss.phase == 3 ? "通过" : "失败");
        /* 跑 3 秒观察状态机是否在转 */
        {
            int seen[8];
            memset(seen, 0, sizeof(seen));
            for (i = 0; i < 180; i++) {
                boss_step(1.0f / 60.0f);
                if (g_boss.state >= 0 && g_boss.state < 8) seen[g_boss.state] = 1;
            }
            fprintf(fp, "   3 秒内出现过的状态: ");
            for (i = 0; i < 8; i++) if (seen[i]) fprintf(fp, "%d ", i);
            fprintf(fp, "\n");
        }
    }

    /* 7 死亡 -> 死亡演出 -> 结算 -> 写档案 */
    {
        int before;
        int midState;
        arc_open_new();                     /* 先清空, 保证条数可数 */
        arc_init();
        before = g_archive.count;
        game_new(1);
        g_fade = 0.0f;
        p->hp = 1;
        p->iframe = 0.0f;
        player_hurt(1, 1);
        run_frames(10);
        midState = g_state;                 /* 演出期间应仍停留在游戏状态 */
        run_frames(90);                     /* 演出 1.05s ≈ 63 帧 + 顿帧, 90 帧后必已结算 */
        fprintf(fp, "7 死亡: 演出中状态 = %d (S_PLAY=%d), 演出后状态 = %d (S_RESULT=%d)  档案 %d -> %d 条  %s\n",
                midState, S_PLAY, g_state, S_RESULT, before, g_archive.count,
                (midState == S_PLAY && g_state == S_RESULT && g_archive.count == before + 1) ? "通过" : "失败");
        if (g_archive.count > 0)
            fprintf(fp, "   最后一条: %s 得分 %d 用时 %ds 抵达房间 %d\n",
                    g_archive.rec[g_archive.count - 1].name,
                    g_archive.rec[g_archive.count - 1].score,
                    g_archive.rec[g_archive.count - 1].time_s,
                    g_archive.rec[g_archive.count - 1].room_best);
    }

    /* 8 通关 -> 胜利结算 */
    {
        game_new(1);
        g_fade = 0.0f;
        room_load(2);
        player_new(200.0f, 648.0f);
        g_boss.hp = 0;
        boss_step(1.0f / 60.0f);            /* 触发死亡 */
        for (i = 0; i < 120; i++) {
            g_time += 1.0f / 60.0f;
            boss_step(1.0f / 60.0f);
        }
        fprintf(fp, "8 通关: 结果 = %d (R_WIN=%d)  状态 = %d  %s\n",
                g_result, R_WIN, g_state, g_result == R_WIN ? "通过" : "失败");
    }

    /* 9 BOSS 接触伤害只在冲撞时生效 */
    {
        int hpBefore, hpIdle, hpDash;
        game_new(1);
        g_fade = 0.0f;
        room_load(2);
        player_new(200.0f, 648.0f);
        g_player.hp = 5;
        g_player.hpMax = 5;
        p->iframe = 0.0f;
        /* 把玩家硬塞进 BOSS 身体里, BOSS 处于待机 */
        g_boss.x = p->x;
        g_boss.state = B_IDLE;
        g_boss.timer = 99.0f;
        hpBefore = p->hp;
        for (i = 0; i < 30; i++) { p->iframe = 0.0f; boss_step(1.0f / 60.0f); g_boss.state = B_IDLE; g_boss.timer = 99.0f; g_boss.x = p->x; }
        hpIdle = p->hp;
        fprintf(fp, "9 BOSS 接触: 待机 30 帧贴脸 血量 %d -> %d  %s\n",
                hpBefore, hpIdle, hpIdle == hpBefore ? "通过(不掉血)" : "失败(仍在掉血)");
        /* 改成冲撞状态, 同一位置应该立刻掉血 */
        g_boss.state = B_DASH;
        g_boss.timer = 0.30f;
        g_boss.x = p->x;
        p->iframe = 0.0f;
        boss_step(1.0f / 60.0f);
        fprintf(fp, "   冲撞 1 帧后 血量 %d -> %d  %s\n",
                hpIdle, p->hp, p->hp < hpIdle ? "通过(有伤害)" : "失败(没伤害)");
    }

    /* 10 跳跃不卡头: 站在(560,560)台子的正下方起跳, 应该穿过去并落到台面上 */
    {
        float landY;
        game_new(1);
        g_fade = 0.0f;
        player_new(720.0f, 650.0f);
        enemy_clear();   /* 别让台子上的弓手把起跳打断 */
        p->onGround = 1;
        plat_set_key(VK_SPACE, 1);
        run_frames(60);
        plat_set_key(VK_SPACE, 0);
        run_frames(10);
        landY = p->y;
        fprintf(fp, "10 跳跃不卡头: 从台子下方起跳, 落点 y=%.0f (台面 560, 地面 650)  %s\n",
                (double)landY, (landY < 570.0f) ? "通过(站上台面)" : "失败(没落上去)");
    }

    /* 11 下劈穿台: 从台子上方突进, 应该穿过台面直接落到地面 */
    {
        float landY;
        enemy_clear();
        player_new(660.0f, 520.0f);
        p->onGround = 0;
        p->face = 1;
        plat_set_key('S', 1);
        plat_set_key('J', 1);
        run_frames(3);
        plat_set_key('J', 0);
        run_frames(40);
        plat_set_key('S', 0);
        landY = p->y;
        fprintf(fp, "11 下劈穿台: 穿过 560 的台面, 落点 y=%.0f (地面 650)  %s\n",
                (double)landY, (landY > 640.0f) ? "通过(一直落到地面)" : "失败(被台面接住)");
    }

    /* 12 空中挥剑滞空: 同样起跳, 空中挥剑应比不挥剑飞得更久 */
    {
        float airA, airB;
        game_new(1);
        g_fade = 0.0f;
        player_new(300.0f, 650.0f);
        p->onGround = 1;
        plat_set_key(VK_SPACE, 1);
        for (i = 0; i < 120; i++) { run_frames(1); if (p->onGround && i > 3) break; }
        airA = (float)i / 60.0f;
        plat_set_key(VK_SPACE, 0);
        run_frames(3);                  /* 让 keyOld 归零, 否则第二段起跳的上升沿会被吃掉 */
        /* 再来一次: 升到接近顶点再挥剑 —— 空中出刀会挂住, 滞空应该明显变长 */
        player_new(300.0f, 650.0f);
        p->onGround = 1;
        plat_set_key(VK_SPACE, 1);
        plat_set_key('J', 0);
        for (i = 0; i < 120; i++) {
            if (i == 20) plat_set_key('J', 1);
            run_frames(1);
            if (p->onGround && i > 3) break;
        }
        airB = (float)i / 60.0f;
        plat_set_key(VK_SPACE, 0);
        plat_set_key('J', 0);
        fprintf(fp, "12 空中挥剑滞空: 普通跳 %.2fs, 空中挥剑 %.2fs  %s\n",
                (double)airA, (double)airB, (airB > airA + 0.03f) ? "通过(滞空变长)" : "失败(没变化)");
    }

    /* 13 杂兵击退: 打中一刀后敌人应该被推开一段距离 */
    {
        float ex0, ex1;
        game_new(1);
        g_fade = 0.0f;
        player_new(300.0f, 650.0f);
        p->onGround = 1;
        enemy_clear();
        enemy_spawn(E_WRAITH, 345.0f, 646.0f);
        ex0 = g_enemies[0].x;
        plat_set_key('J', 0);
        run_frames(3);                  /* 让 keyOld 归零, 保证下面的 J 是新的一次按下 */
        plat_set_key('J', 1);
        run_frames(4);
        plat_set_key('J', 0);
        run_frames(10);
        ex1 = g_enemies[0].x;
        fprintf(fp, "13 杂兵击退: 命中后 x %.0f -> %.0f (推开 %.0f px)  %s\n",
                (double)ex0, (double)ex1, (double)(ex1 - ex0),
                (ex1 - ex0) > 20.0f ? "通过(被推开)" : "失败(没推动)");
    }

    /* 14 四段连击: 连按四次, 每段伤害应该递增 3/3/4/6, 段数应该一路推进 */
    {
        int k, hpBefore, dmgv[4], stagev[4];
        game_new(1);
        g_fade = 0.0f;
        player_new(300.0f, 650.0f);
        p->onGround = 1;
        enemy_clear();
        enemy_spawn(E_WRAITH, 345.0f, 646.0f);
        g_enemies[0].hp = 999;
        plat_set_key('J', 0);
        run_frames(3);
        {
            float prevX = g_player.x;
            for (k = 0; k < 4; k++) {
                p->iframe = 9.0f; p->vx = 0.0f;   /* 清掉残余速度, 只看这一段自己推了多少 */
                hpBefore = g_enemies[0].hp;
                plat_set_key('J', 1);
                run_frames(1);
                plat_set_key('J', 0);
                run_frames(12);
                dmgv[k] = hpBefore - g_enemies[0].hp;
                stagev[k] = g_player.atkStage;
                fprintf(fp, "   [连段] 第%d次: 段号 %d 伤害 %d 位移 %.0f px\n",
                        k + 1, g_player.atkStage, dmgv[k], (double)(p->x - prevX));
                prevX = p->x;
                g_enemies[0].x = p->x + 45.0f;
                g_enemies[0].timer = 0.0f;
            }
        }
        fprintf(fp, "14 四段连击: 伤害 %d/%d/%d/%d, 段号 %d/%d/%d/%d, 收尾 comboStep=%d  %s\n",
                dmgv[0], dmgv[1], dmgv[2], dmgv[3],
                stagev[0], stagev[1], stagev[2], stagev[3], g_player.comboStep,
                (dmgv[0] == 3 && dmgv[1] == 3 && dmgv[2] == 4 && dmgv[3] == 6) ? "通过" : "失败");
    }

    /* 15 格挡: 同一发骨刺, 不挥剑会挨打, 挥剑会被打碎 */
    {
        int hpA, hpB, parryA;
        game_new(1);
        player_new(300.0f, 650.0f);
        g_player.onGround = 1; g_player.hp = 5; g_player.iframe = 0.0f;
        enemy_clear();
        eproj_spawn(EP_SPIKE, g_player.x + 70.0f, g_player.y - 30.0f, -420.0f, 0.0f, 1, 2.0f);
        run_frames(24);
        hpA = g_player.hp;

        game_new(1);
        player_new(300.0f, 650.0f);
        g_player.onGround = 1; g_player.hp = 5; g_player.iframe = 0.0f;
        enemy_clear();
        plat_set_key('J', 0);
        run_frames(3);
        eproj_spawn(EP_SPIKE, g_player.x + 70.0f, g_player.y - 30.0f, -420.0f, 0.0f, 1, 2.0f);
        plat_set_key('J', 1);
        run_frames(2);
        plat_set_key('J', 0);
        run_frames(22);
        hpB = g_player.hp;
        parryA = g_parry;
        fprintf(fp, "15 剑刃格挡: 不挥剑血量 5->%d, 挥剑血量 5->%d 且格挡 %d 次  %s\n",
                hpA, hpB, parryA,
                (hpA == 4 && hpB == 5 && parryA >= 1) ? "通过" : "失败");
    }

    /* 16 空中连段上限: 空中打完一套四段后, 再按 J 不再出刀, 落地才恢复 */
    {
        int k, blockedOk;
        game_new(1);
        g_fade = 0.0f;
        player_new(300.0f, 650.0f);
        g_player.onGround = 1;
        enemy_clear();
        plat_set_key('J', 0);
        plat_set_key(VK_SPACE, 1);
        run_frames(10);
        plat_set_key(VK_SPACE, 0);
        run_frames(4);
        for (k = 0; k < 4; k++) {
            plat_set_key('J', 0);
            run_frames(2);
            plat_set_key('J', 1);
            run_frames(1);
            plat_set_key('J', 0);
            run_frames(12);
        }
        fprintf(fp, "   [空中连段] 四段打完 airCombo=%d 段号=%d 高度 y=%.0f\n",
                g_player.airCombo, g_player.atkStage, (double)g_player.y);
        {
            int stageBefore = g_player.atkStage;
            plat_set_key('J', 0);
            run_frames(2);
            plat_set_key('J', 1);
            run_frames(2);
            plat_set_key('J', 0);
            blockedOk = (g_player.atkStage == stageBefore);
            fprintf(fp, "16 空中连段上限: 段号 %d -> %d (不应推进), airCombo=%d  %s\n",
                    stageBefore, g_player.atkStage, g_player.airCombo,
                    (blockedOk && g_player.airCombo == 2) ? "通过" : "失败");
        }
    }

    /* 17 空中连段位移应与地面一致(地面 41 / 0 / 82 / 0) */
    {
        float d[4];
        int k;
        game_new(1);
        g_fade = 0.0f;
        player_new(300.0f, 650.0f);
        g_player.onGround = 1;
        enemy_clear();
        plat_set_key('J', 0);
        plat_set_key(VK_SPACE, 1);
        run_frames(10);
        plat_set_key(VK_SPACE, 0);
        run_frames(4);
        for (k = 0; k < 4; k++) {
            float x0;
            g_player.vx = 0.0f;
            x0 = g_player.x;
            plat_set_key('J', 1);
            run_frames(1);
            plat_set_key('J', 0);
            run_frames(12);
            d[k] = g_player.x - x0;
        }
        fprintf(fp, "17 空中连段位移: %.0f / %.0f / %.0f / %.0f px (地面 41 / 0 / 82 / 0)  %s\n",
                (double)d[0], (double)d[1], (double)d[2], (double)d[3],
                (fabsf(d[0] - 41.0f) <= 2.0f && fabsf(d[1]) <= 1.0f &&
                 fabsf(d[2] - 82.0f) <= 3.0f && fabsf(d[3]) <= 1.0f) ? "通过" : "失败");
    }

    /* 18 过房间保留血量(现在走幕帘转场: 全遮换房间再撤开, 约 0.64s) */
    {
        game_new(1);
        g_fade = 0.0f;
        g_player.hp = 3;
        g_player.x = g_room->exitX + 20.0f;
        g_player.y = 648.0f;
        run_frames(10);
        fprintf(fp, "   [幕帘] 10 帧时幕帘进行中 = %d (1=是)\n", trans_busy());
        run_frames(40);
        fprintf(fp, "18 过房间回血: 房间 0->%d, 血量应保持 3 -> %d  %s\n",
                g_roomIndex, g_player.hp,
                (g_roomIndex == 1 && g_player.hp == 3) ? "通过" : "失败");
    }

    /* 19 冲刺输入缓冲: 冷却中按下 L, 冷却一结束就该接上第二次 */
    {
        float x0, x1;
        game_new(1);
        g_fade = 0.0f;
        g_player.onGround = 1;
        plat_set_key('L', 0);
        run_frames(3);
        x0 = g_player.x;
        plat_set_key('L', 1); run_frames(1); plat_set_key('L', 0);
        run_frames(20);                     /* 0.33s: 第一次冲刺已结束且仍在冷却 */
        plat_set_key('L', 1); run_frames(1); plat_set_key('L', 0);
        run_frames(45);
        x1 = g_player.x;
        fprintf(fp, "19 冲刺缓冲: 两次冲刺共位移 %.0f px (单次约 150, 两次应 > 250)  %s\n",
                (double)(x1 - x0), (x1 - x0) > 250.0f ? "通过" : "失败");
    }

    /* 20 跳跃缓冲: 落地前极短时间按下的空格, 落地瞬间要能跳起来 */
    {
        float minVy = 0.0f;
        int k;
        game_new(1);
        g_fade = 0.0f;
        player_new(300.0f, 560.0f);
        enemy_clear();
        plat_set_key(VK_SPACE, 0);
        run_frames(2);
        g_player.y = 640.0f;      /* 离地 10px, 正在下落 */
        g_player.vy = 320.0f;
        g_player.onGround = 0;
        plat_set_key(VK_SPACE, 1);
        for (k = 0; k < 12; k++) { run_frames(1); if (g_player.vy < minVy) minVy = g_player.vy; }
        plat_set_key(VK_SPACE, 0);
        fprintf(fp, "20 跳跃缓冲: 落地前按下, 起跳后最小 vy = %.0f (应 < -300)  %s\n",
                (double)minVy, minVy < -300.0f ? "通过" : "失败");
    }

    /* 21 空中敌人: 站在地上够不着, 跳起来出刀要能砍到 */
    {
        int hp0, hp1, hp2;
        game_new(1);
        g_fade = 0.0f;
        player_new(300.0f, 650.0f);
        g_player.onGround = 1;
        enemy_clear();
        enemy_spawn(E_FLYER, g_player.x + 40.0f, 560.0f);
        g_enemies[0].fireCd = 99.0f;   /* 别俯冲, 让它老实悬着 */
        g_enemies[0].baseY = 560.0f;
        hp0 = g_enemies[0].hp;
        plat_set_key('J', 0);
        run_frames(3);
        plat_set_key('J', 1); run_frames(1); plat_set_key('J', 0);
        run_frames(10);
        hp1 = g_enemies[0].hp;
        plat_set_key(VK_SPACE, 1);
        run_frames(10);
        plat_set_key(VK_SPACE, 0);
        run_frames(5);
        plat_set_key('J', 0);
        run_frames(2);
        plat_set_key('J', 1); run_frames(1); plat_set_key('J', 0);
        run_frames(10);
        hp2 = g_enemies[0].hp;
        fprintf(fp, "21 空中敌人: 地面平砍 hp %d -> %d, 起跳平砍 hp -> %d  %s\n",
                hp0, hp1, hp2, (hp1 == hp0 && hp2 < hp1) ? "通过" : "失败");
    }

    /* 22 阶段切换过场: 双方都不受伤 */
    {
        int bh0, bh1, ph0, ph1;
        int k;
        game_new(1);
        g_fade = 0.0f;
        room_load(2);
        player_new(300.0f, 648.0f);
        g_boss.hp = g_boss.hpMax / 2;      /* 直接跨过 66% */
        boss_step(1.0f / 60.0f);           /* 这一帧触发变身 */
        fprintf(fp, "   [过场] 血量降到 50%% 后: 阶段 %d, state=%d (B_TRANS=%d)\n",
                g_boss.phase, g_boss.state, B_TRANS);
        /* 玩家贴脸砍: 过场里不该掉血 */
        g_player.x = g_boss.x - 120.0f;
        g_player.y = 650.0f;
        g_player.onGround = 1;
        g_player.face = 1;
        g_player.hp = 5;
        g_player.iframe = 0.0f;
        g_boss.x = 500.0f;
        bh0 = g_boss.hp;
        ph0 = g_player.hp;
        plat_set_key('J', 0);
        run_frames(2);
        for (k = 0; k < 3; k++) {
            plat_set_key('J', 1); run_frames(1); plat_set_key('J', 0); run_frames(8);
        }
        bh1 = g_boss.hp;
        /* 再把自己塞进 BOSS 身体里, 过场中也不该被撞到 */
        g_player.x = g_boss.x;
        g_player.y = 650.0f;
        for (k = 0; k < 30; k++) { g_boss.state = B_TRANS; run_frames(1); }
        ph1 = g_player.hp;
        fprintf(fp, "22 阶段过场: 玩家砍 BOSS 血量 %d -> %d, 贴脸站 30 帧 玩家血量 %d -> %d  %s\n",
                bh0, bh1, ph0, ph1,
                (bh1 == bh0 && ph1 == ph0 && g_boss.state == B_TRANS) ? "通过" : "失败");
    }

    /* 23 蹭平台边不吸附: 身体在平台厚度里(不是从上方落下)时不该被推到顶面 */
    {
        float y0;
        game_new(1);
        g_fade = 0.0f;
        player_new(805.0f, 472.0f);         /* 台 B (740,468,130x16) 的厚度中间 */
        enemy_clear();
        g_player.vy = 100.0f;
        g_player.onGround = 0;
        y0 = g_player.y;
        run_frames(2);
        run_frames(10);
        fprintf(fp, "23 蹭平台边: 从 y=%.0f 带入平台厚度后 12 帧 y=%.0f (不该回到 468)  %s\n",
                (double)y0, (double)g_player.y,
                (g_player.y > 482.0f) ? "通过" : "失败");
    }

    /* 24 下下穿平台 */
    {
        float y0;
        game_new(1);
        g_fade = 0.0f;
        player_new(805.0f, 468.0f);         /* 站在台 B 上 */
        enemy_clear();
        g_player.onGround = 1;
        g_player.vy = 0.0f;
        plat_set_key('S', 0);
        run_frames(3);
        y0 = g_player.y;
        plat_set_key('S', 1); run_frames(1); plat_set_key('S', 0);
        run_frames(3);
        plat_set_key('S', 1); run_frames(1); plat_set_key('S', 0);
        run_frames(20);
        fprintf(fp, "24 下下穿平台: 站台 y=%.0f, 连按两下 S 后 y=%.0f  %s\n",
                (double)y0, (double)g_player.y,
                (g_player.y > y0 + 20.0f) ? "通过" : "失败");
    }

    /* 25 蓄力斩: 按住 K 蓄满后松开, 一刀要砍掉 12 点; 轻点一下不该出刀 */
    {
        int hp0, hpTap, hpFull, wave = 0;
        game_new(1);
        g_fade = 0.0f;
        player_new(300.0f, 650.0f);
        g_player.onGround = 1;
        g_player.vy = 0.0f;
        g_player.iframe = 99.0f;     /* 别被小怪打断 */
        enemy_clear();
        enemy_spawn(E_WRAITH, g_player.x + 80.0f, 646.0f);
        skill_learn(SK_CHARGE);
        plat_set_key('K', 0);
        run_frames(3);
        hp0 = g_enemies[0].hp;
        /* 轻点 6 帧(0.1 秒)就松开: 蓄力不足, 不该出刀 */
        plat_set_key('K', 1); run_frames(6); plat_set_key('K', 0);
        run_frames(10);
        hpTap = g_enemies[0].hp;
        /* 按住 60 帧(1 秒, 已蓄满)再松开 */
        plat_set_key('K', 1); run_frames(60); plat_set_key('K', 0);
        run_frames(1);
        wave = (g_player.waveFx > 0.0f);
        run_frames(20);
        hpFull = g_enemies[0].hp;
        fprintf(fp, "25 蓄力斩: 轻点一下 hp %d -> %d (不该掉), 蓄满松开 hp -> %d, 冲击环 %d  %s\n",
                hp0, hpTap, hpFull, wave,
                (hpTap == hp0 && hpFull <= hp0 - 12 && wave) ? "通过" : "失败");
    }

    /* 26 二段跳: 起跳后空中再按一次空格要能再跳; 第三下不该再跳; 落地后次数恢复 */
    {
        float vy1, vy2, vy3;
        game_new(1);
        g_fade = 0.0f;
        player_new(300.0f, 650.0f);
        g_player.onGround = 1;
        g_player.vy = 0.0f;
        enemy_clear();
        skill_learn(SK_DJUMP);
        plat_set_key(VK_SPACE, 0);
        run_frames(3);
        plat_set_key(VK_SPACE, 1); run_frames(1); plat_set_key(VK_SPACE, 0);   /* 第一跳 */
        run_frames(12);                                  /* 已离地, 土狼时间已过 */
        vy1 = g_player.vy;
        plat_set_key(VK_SPACE, 1); run_frames(1); plat_set_key(VK_SPACE, 0);   /* 第二跳 */
        vy2 = g_player.vy;
        plat_set_key(VK_SPACE, 1); run_frames(1); plat_set_key(VK_SPACE, 0);   /* 第三下: 不该再跳 */
        vy3 = g_player.vy;
        run_frames(90);                                  /* 落地 */
        fprintf(fp, "26 二段跳: 起跳后 vy=%.0f, 再按一次 vy=%.0f (应 < -550), 第三下 vy=%.0f (不该比前一次更负), 落地后剩余次数 %d  %s\n",
                (double)vy1, (double)vy2, (double)vy3, g_player.airJump,
                (vy2 < -550.0f && vy3 >= vy2 && g_player.airJump == 1) ? "通过" : "失败");
    }

    /* 27 巨钟过场: 血量进 20% 后应走"巨钟降临"而不是直接变身;
       过场与空中大招期间 BOSS 无敌、玩家攻击无效; 落地后无敌解除 */
    {
        int hpBefore, sawBell = 0, sawRite = 0, hitDuring = 0;
        int guard;
        game_new(1);
        g_fade = 0.0f;
        room_load(2);
        boss_reset();
        g_player.x = g_boss.x - 70.0f;
        g_player.y = 650.0f;
        g_boss.hp = g_boss.hpMax * 20 / 100;
        run_frames(2);
        sawBell = (g_boss.state == B_BELL);
        hpBefore = g_boss.hp;
        /* 过场里连砍 60 帧: 一滴血都不该掉 */
        for (guard = 0; guard < 60; guard++) {
            plat_set_key('J', (guard % 12) < 6);
            run_frames(1);
            if (g_boss.state == B_RITE) sawRite = 1;
        }
        plat_set_key('J', 0);
        hitDuring = (g_boss.hp != hpBefore);
        /* 跑到空中大招结束、落地解除无敌为止(最多 12 秒) */
        for (guard = 0; guard < 720; guard++) {
            run_frames(1);
            if (g_boss.state == B_RITE) sawRite = 1;
            if (sawRite && g_boss.state == B_IDLE && g_boss.invuln == 0) break;
        }
        fprintf(fp, "27 巨钟过场: 进 20%% 血量后状态 = %d (B_BELL=%d), 过场中砍 60 帧掉血 = %d (应 0), "
                    "出现空中大招 = %d, 落地后无敌 = %d (应 0) 阶段 %d  %s\n",
                sawBell ? B_BELL : g_boss.state, B_BELL, hitDuring, sawRite,
                g_boss.invuln, g_boss.phase,
                (sawBell && !hitDuring && sawRite && g_boss.invuln == 0 && g_boss.phase == 3)
                    ? "通过" : "失败");
    }

    /* 28 按键不丢: 渲染限帧(1/75)比逻辑步长(1/60)快时, 会出现"这一帧一步逻辑都没走"的帧。
       旧实现把这类帧里的按下当帧清掉 —— 那些按键 100% 丢失(手感就是"走着按跳跃没反应")。
       现在按下会挂起等逻辑步消费, 所以在这类帧里按空格也必须立刻起跳。 */
    {
        int resp = -1, found = 0, k;
        float vy0;
        game_new(1);
        g_fade = 0.0f;
        player_new(300.0f, 650.0f);
        run_frames(10);                       /* 先站稳 */
        vy0 = g_player.vy;
        for (k = 0; k < 24 && !found; k++) {
            int st = game_step(1.0f / 75.0f); /* 用比步长更快的帧间隔喂, 复现"零逻辑帧" */
            if (st == 0) {
                found = 1;
                plat_set_key(VK_SPACE, 1);    /* 就在这种帧里按下跳跃 */
                resp = 0;
                while (resp < 6 && g_player.vy > -300.0f) {
                    game_step(1.0f / 75.0f);
                    resp++;
                }
                plat_set_key(VK_SPACE, 0);
            }
        }
        plat_end_frame();
        fprintf(fp, "28 按键不丢: 在零逻辑帧里按下跳跃 -> %d 帧内起跳 (应 <= 1), vy %.0f (落地时 %.0f)  %s\n",
                resp, (double)g_player.vy, (double)vy0,
                (found && resp >= 0 && resp <= 1 && g_player.vy < -300.0f) ? "通过" : "失败");
    }

    /* 29 回响跨房间保留: 过门要像血量/技能一样把回响带过去,
       只有在"通关"或"死亡重开"时回响才清零 */
    {
        int sAfter, hpAfter;
        game_new(1);
        g_fade = 0.0f;
        g_player.soul = 7;
        g_player.hp = 3;
        game_enter_next_room();                 /* 走进下一间 */
        sAfter = g_player.soul;
        hpAfter = g_player.hp;
        g_player.soul = 6;
        game_respawn();                         /* 死亡后重开本局 */
        fprintf(fp, "29 回响保留: 过门 7 -> %d (应 7), 血量 3 -> %d (应 3), 死亡重开 6 -> %d (应 0)  %s\n",
                sAfter, hpAfter, g_player.soul,
                (sAfter == 7 && hpAfter == 3 && g_player.soul == 0) ? "通过" : "失败");
    }

    /* 30 巨钟砸地震屏: 钟落到地面那一刻整个画面要震起来
       (同时确认三阶段血量已按 2 倍 / 1.5 倍 / 2 倍拉长成 48 / 36 / 48) */
    {
        int k, framesToQuake = -1;
        float maxQ = 0.0f, maxShake = 0.0f;
        game_new(1);
        g_fade = 0.0f;
        room_load(2);
        boss_reset();
        g_player.x = 260.0f;                 /* 站远一点, 别被过场弹幕打断 */
        g_player.y = 650.0f;
        fprintf(fp, "30 BOSS 血量: %d (二阶段线 %d, 三阶段线 %d; 三段落差 %d/%d/%d)\n",
                g_boss.hpMax, g_boss.hpMark2, g_boss.hpMark3,
                g_boss.hpMax - g_boss.hpMark2,
                g_boss.hpMark2 - g_boss.hpMark3, g_boss.hpMark3);
        g_boss.hp = g_boss.hpMark3;          /* 直接压到三阶段线, 触发巨钟 */
        for (k = 0; k < 150; k++) {
            run_frames(1);
            if (g_quake > maxQ) { maxQ = g_quake; if (framesToQuake < 0) framesToQuake = k; }
            if (g_shake > maxShake) maxShake = g_shake;
        }
        fprintf(fp, "   巨钟砸地: 第 %d 帧开始震屏, 最大低频震幅 %.1f (应 > 10), 最大抖动 %.1f  %s\n",
                framesToQuake, (double)maxQ, (double)maxShake,
                (framesToQuake > 0 && maxQ > 10.0f) ? "通过" : "失败");
    }

    /* 31 三阶段招式库: 地面预警柱 / 落雷 / 旋涡弹幕 / 弹跳球, 四种新弹幕都要真的生效 */
    {
        int nPil, nFall, nSpi, nBou, nBounced = 0, k, sawFall = 0;
        game_new(1);
        g_fade = 0.0f;
        room_load(2);
        boss_reset();
        g_player.x = 200.0f;
        g_player.y = 650.0f;

        boss_force_summon(BATK_PILLAR);
        nPil = boss_proj_type_count(BPROJ_PILLAR);
        run_frames(2);

        boss_force_summon(BATK_FALL);
        for (k = 0; k < 30; k++) {
            run_frames(1);
            if (boss_proj_type_count(BPROJ_FALL) > 0) sawFall = 1;
        }

        boss_force_summon(BATK_SPIRAL);
        for (k = 0; k < 45; k++) run_frames(1);
        nSpi = boss_proj_type_count(BPROJ_RITE);

        boss_force_summon(BATK_BOUNCE);
        nBou = boss_proj_type_count(BPROJ_BOUNCE);
        for (k = 0; k < 96; k++) {
            run_frames(1);
            if (boss_proj_bounced() > nBounced) nBounced = boss_proj_bounced();
        }

        fprintf(fp, "31 招式库: 预警柱 %d 根, 落雷出现 %d, 旋涡弹 %d 枚, 弹跳球 %d 个(弹过 %d 个)\n",
                nPil, sawFall, nSpi, nBou, nBounced);
        fprintf(fp, "   %s\n",
                (nPil >= 3 && sawFall && nSpi >= 6 && nBou >= 3 && nBounced >= 1)
                    ? "通过(四种新弹幕都生效, 弹跳球确实落地弹了一次)" : "失败");
    }

    /* 32 血条与狂化: 三阶段血量见底要进狂化, 狂化后冲撞两格血 */
    {
        int rageOn = 0, rageOff = 1, dmgRage = 0, dmgNorm = 0;
        game_new(1);
        g_fade = 0.0f;
        room_load(2);
        boss_reset();
        g_player.x = 260.0f;
        g_player.y = 650.0f;
        g_boss.phase = 3;
        g_boss.hp = g_boss.hpMax / 4;        /* 25%: 还没到狂化线 */
        run_frames(2);
        rageOff = g_boss.rage;
        g_boss.hp = g_boss.hpMax / 5;        /* 20%: 触发狂化 */
        run_frames(3);
        rageOn = g_boss.rage;
        dmgRage = boss_contact_dmg();
        g_boss.rage = 0;
        dmgNorm = boss_contact_dmg();
        boss_reset();
        fprintf(fp, "32 狂化: 25%% 血 rage=%d (应 0), 20%% 血 rage=%d (应 1); 冲撞伤害 平时 %d -> 狂化 %d\n",
                rageOff, rageOn, dmgNorm, dmgRage);
        fprintf(fp, "   %s\n",
                (rageOff == 0 && rageOn == 1 && dmgNorm == 1 && dmgRage == 2)
                    ? "通过(狂化后冲撞翻倍, 重开时清零)" : "失败");
    }

    /* 33 地裂: 沿地面朝玩家裂过去, 一路裂开并伤人 */
    {
        int nFis, hit = 0, k, hp0;
        game_new(1);
        g_fade = 0.0f;
        room_load(2);
        boss_reset();
        g_boss.x = 900.0f;
        g_boss.phase = 2;
        g_player.x = 200.0f;                 /* 站在 BOSS 左边, 裂缝会朝左追过来 */
        g_player.y = 650.0f;
        boss_force_summon(BATK_FISSURE);
        nFis = boss_proj_type_count(BPROJ_FISSURE);
        hp0 = g_player.hp;
        for (k = 0; k < 90; k++) {
            run_frames(1);
            if (g_player.hp < hp0) hit = 1;
        }
        fprintf(fp, "33 地裂: 一次裂开 %d 段(应 >= 4), 追到玩家并造成伤害 %d\n", nFis, hit);
        fprintf(fp, "   %s\n", (nFis >= 4 && hit) ? "通过(裂缝沿地面追人, 站在裂口上会掉血)" : "失败");
    }

    /* 34 引力拉扯: 把玩家往钟身方向拽, 然后顺着吸力撞过去 */
    {
        float x0, x1, pullStart = 0.0f;
        int dashAfter = 0, k;
        game_new(1);
        g_fade = 0.0f;
        room_load(2);
        boss_reset();
        g_boss.x = 1100.0f;
        g_boss.phase = 2;
        g_player.x = 300.0f;
        g_player.y = 650.0f;
        g_player.vx = 0.0f;
        x0 = g_player.x;
        boss_force_summon(BATK_PULL);
        pullStart = g_boss.pullT;
        for (k = 0; k < 40; k++) {
            run_frames(1);
            if (g_boss.state == B_DASH) dashAfter = 1;
        }
        x1 = g_player.x;
        fprintf(fp, "34 引力拉扯: 拉扯时长 %.2f s, 玩家被拽动 %.0f px(应朝 BOSS 方向), 收尾接冲撞 %d\n",
                (double)pullStart, (double)(x1 - x0), dashAfter);
        fprintf(fp, "   %s\n",
                (pullStart > 0.3f && (x1 - x0) > 30.0f && dashAfter)
                    ? "通过(吸附 + 顺势重砸)" : "失败");
    }

    /* 35 三重冲击波 / 召唤钟仆: 二阶段起的两套新招 */
    {
        int nWave, nMinion, k;
        game_new(1);
        g_fade = 0.0f;
        room_load(2);
        boss_reset();
        g_boss.phase = 2;
        g_player.x = 300.0f;
        g_player.y = 650.0f;
        enemy_clear();
        boss_force_summon(BATK_WAVE3);
        nWave = boss_proj_type_count(BPROJ_WAVE);
        for (k = 0; k < 20; k++) run_frames(1);
        boss_force_summon(BATK_MINION);
        for (k = 0; k < 6; k++) run_frames(1);
        nMinion = enemy_count_alive();
        fprintf(fp, "35 三重冲击波 / 召唤: 冲击波 %d 道(应 6), 召唤出的钟仆 %d 只\n", nWave, nMinion);
        fprintf(fp, "   %s\n", (nWave >= 6 && nMinion >= 1) ? "通过(连跳两下 + 场上多了小怪)" : "失败");
    }

    /* 36 第二响: 三阶段掉到 30% 血要再放一次空中大招 */
    {
        int rite2 = 0, inv = 0, k;
        game_new(1);
        g_fade = 0.0f;
        room_load(2);
        boss_reset();
        g_boss.phase = 3;
        g_boss.y = 620.0f;
        g_boss.hp = g_boss.hpMax;            /* 先满血, 再压到半血 */
        g_player.x = 300.0f;
        g_player.y = 650.0f;
        g_boss.hp = g_boss.hpMax * 3 / 10;   /* 压到 30%: 第二响的触发线 */
        g_boss.rite2 = 0;
        for (k = 0; k < 30; k++) {
            run_frames(1);
            if (g_boss.state == B_RITE) { rite2 = 1; inv = g_boss.invuln; }
        }
        fprintf(fp, "36 第二响: 30%% 血后再次进入空中大招 %d, 无敌 %d, 标记 %d\n", rite2, inv, g_boss.rite2);
        fprintf(fp, "   %s\n", (rite2 && inv && g_boss.rite2) ? "通过(三阶段 30% 血再放一次虚空风暴)" : "失败");
        g_boss.rite2 = 0;
    }

    /* 37 上挑(W+J): 把小怪挑到空中, 浮空期间它不能行动, 落地后恢复 */
    {
        int k, launched = 0, lifted = 0, noHurt = 1, hp0, ehp0, hpAfter = 0, hpRef = -1, pLift = 0;
        float yMin = 9999.0f, y0 = 650.0f;
        game_new(1);
        g_fade = 0.0f;
        room_load(0);
        enemy_clear();
        player_new(260.0f, 650.0f);
        g_player.face = 1;
        enemy_spawn(E_SERVANT, 296.0f, 650.0f);      /* 钟仆: 靠近就会冲锋撞人 */
        hp0  = g_player.hp;
        ehp0 = g_enemies[0].hp;
        y0   = g_enemies[0].y;
        plat_set_key('W', 1);                        /* W + J: 上挑 */
        plat_set_key('J', 1);
        run_frames(2);
        plat_set_key('J', 0);
        for (k = 0; k < 24; k++) {
            run_frames(1);
            if (g_enemies[0].launchT > 0.0f) {
                if (!launched) { launched = 1; hpRef = g_player.hp; }
            }
            if (g_enemies[0].y < yMin) yMin = g_enemies[0].y;
            if (650.0f - g_player.y > (float)pLift) pLift = (int)(650.0f - g_player.y);
            /* 浮空期间站它旁边, 不许掉血(说明它没法攻击/没有接触伤害) */
            if (g_enemies[0].launchT > 0.0f && hpRef >= 0 && g_player.hp != hpRef) noHurt = 0;
        }
        hpAfter = g_player.hp;
        lifted = (int)(y0 - yMin);
        fprintf(fp, "37 上挑: 挑飞 %d, 小怪离地 %d px(应 > 100), 自己抬高 %d px(应 > 25), 小怪掉血 %d(应 4), 浮空期间玩家掉血 %d\n",
                launched, lifted, pLift, ehp0 - g_enemies[0].hp, (hpRef >= 0) ? (hpRef - hpAfter) : 0);
        fprintf(fp, "   %s\n",
                (launched && lifted > 100 && pLift > 25 && (ehp0 - g_enemies[0].hp) == UPPER_DMG && noHurt)
                    ? "通过(自己往上蹿一段 + 把怪挑到空中 + 浮空期间不能攻击)" : "失败");
        plat_set_key('W', 0);
        enemy_clear();
    }

    /* 38 上挑对 BOSS: 只掉血, 不会被挑飞 */
    {
        int k, hurtBoss = 0;
        float by0;
        game_new(1);
        g_fade = 0.0f;
        room_load(2);
        boss_reset();
        g_boss.phase = 1;
        g_boss.x = 640.0f;
        g_boss.y = 650.0f;
        g_boss.vx = 0.0f;
        g_boss.state = B_IDLE;
        g_boss.timer = 4.0f;
        g_boss.hp = 190;              /* 别压到二阶段线(134)以下, 否则它会直接进变身过场 */
        player_new(600.0f, 650.0f);
        g_player.face = 1;
        by0 = g_boss.y;
        plat_set_key('W', 1);
        plat_set_key('J', 1);
        run_frames(2);
        plat_set_key('J', 0);
        for (k = 0; k < 12; k++) run_frames(1);
        if (g_boss.hp < 190) hurtBoss = 1;
        fprintf(fp, "38 上挑对 BOSS: 造成 %d 点伤害, BOSS 高度 %.0f -> %.0f(应不变)\n",
                190 - g_boss.hp, (double)by0, (double)g_boss.y);
        fprintf(fp, "   %s\n",
                (hurtBoss && fabsf(g_boss.y - by0) < 0.01f)
                    ? "通过(BOSS 免疫击飞, 但照常吃伤害)" : "失败");
        plat_set_key('W', 0);
    }

    /* 39 空挥不打怪: 画面里没怪的时候挥刀, 不能凭空空出伤害数字 */
    {
        int k, hitEmpty = 0, hitWall = 0, h0, h1;
        float floorY = 650.0f, thickW = 0.0f, thickH = 0.0f;
        int hasThick = 0, i;
        game_new(1);
        g_fade = 0.0f;
        room_load(0);
        enemy_clear();
        player_new(260.0f, 650.0f);
        g_player.face = 1;
        run_frames(2);
        h0 = g_hitsDone;
        plat_set_key('J', 1);                 /* 一段空挥 */
        run_frames(3);
        plat_set_key('J', 0);
        run_frames(20);
        plat_set_key('W', 1);                 /* 一次空地挑 */
        plat_set_key('J', 1);
        run_frames(3);
        plat_set_key('J', 0);
        plat_set_key('W', 0);
        run_frames(24);
        hitEmpty = g_hitsDone - h0;

        /* 再把怪塞进地板里(画面上看不见), 隔着厚地板挥刀也不该掉血 */
        for (i = 0; i < g_room->plCount; i++) {
            Platform* pl = &g_room->pl[i];
            if (pl->oneway || pl->h < 24.0f) continue;
            if (pl->w > thickW) { thickW = pl->w; thickH = pl->h; floorY = pl->y; hasThick = 1; }
        }
        h1 = g_hitsDone;
        if (hasThick) {
            player_new(thickW * 0.5f, floorY);
            g_player.face = 1;
            enemy_spawn(E_SERVANT, thickW * 0.5f + 26.0f, floorY + thickH * 0.5f);
            run_frames(2);
            plat_set_key('J', 1);
            run_frames(3);
            plat_set_key('J', 0);
            run_frames(10);
            plat_set_key('W', 1);
            plat_set_key('J', 1);
            run_frames(3);
            plat_set_key('W', 0);
            plat_set_key('J', 0);
            run_frames(10);
        }
        hitWall = g_hitsDone - h1;

        fprintf(fp, "39 空挥/隔墙: 空地挥刀伤害 %d(应 0), 打地板里的怪 %d(应 0), 离开 BOSS 关后 BOSS 存活 %d(应 0)\n",
                hitEmpty, hitWall, boss_alive());
        fprintf(fp, "   %s\n", (hitEmpty == 0 && hitWall == 0 && !boss_alive()) ? "通过(看不见的怪打不到, BOSS 判定框不会留在普通房间)" : "失败");
        enemy_clear();
    }

    /* 40 连按 W+J 不能一路升天 */
    {
        int k, rise;
        float yStart, yMin = 9999.0f, yEnd;
        game_new(1);
        g_fade = 0.0f;
        room_load(0);
        enemy_clear();
        player_new(260.0f, 650.0f);
        g_player.face = 1;
        run_frames(2);
        yStart = g_player.y;
        for (k = 0; k < 120; k++) {                 /* 2 秒里狂按 W + J */
            plat_set_key('W', (k % 2) ? 1 : 0);
            plat_set_key('J', (k % 4 < 2) ? 1 : 0);
            run_frames(1);
            if (g_player.y < yMin) yMin = g_player.y;
        }
        plat_set_key('W', 0);
        plat_set_key('J', 0);
        for (k = 0; k < 90; k++) run_frames(1);
        yEnd = g_player.y;
        rise = (int)(yStart - yMin);
        fprintf(fp, "40 上挑连按 2 秒: 最高离地 %d px(应 < 90), 松手后落回 y=%.0f(应 = %.0f)\n",
                rise, (double)yEnd, (double)yStart);
        fprintf(fp, "   %s\n", (rise < 90 && yEnd > yStart - 4.0f) ? "通过(不会踩着自己升天)" : "失败");
    }

    /* 41 飞虫被挑飞不能瞬移: 落点必须是"被挑起时的高度", 不是出生点 */
    {
        int k, snapped = 0, launched = 0;
        float prevY = 0.0f, minY = 9999.0f, maxStep = 0.0f, yAtHit = 0.0f, yAfter = 0.0f, yLand = 0.0f;
        int wasLaunched = 0;
        game_new(1);
        g_fade = 0.0f;
        room_load(0);
        enemy_clear();
        player_new(300.0f, 650.0f);
        g_player.face = 1;
        enemy_spawn(E_FLYER, 336.0f, 548.0f);        /* 头顶上方 100px 的飞虫 */
        run_frames(16);                              /* 先让它游弋一段, 离开出生点 */
        prevY = g_enemies[0].y;
        plat_set_key('W', 1);
        plat_set_key('J', 1);
        run_frames(2);
        plat_set_key('J', 0);
        for (k = 0; k < 70; k++) {
            run_frames(1);
            if (wasLaunched && g_enemies[0].launchT <= 0.0f && yLand == 0.0f) yLand = g_enemies[0].y;
            wasLaunched = (g_enemies[0].launchT > 0.0f) ? 1 : 0;
            if (g_enemies[0].launchT > 0.0f) {
                if (!launched) { launched = 1; yAtHit = g_enemies[0].y; }
                if (fabsf(g_enemies[0].y - prevY) > maxStep) maxStep = fabsf(g_enemies[0].y - prevY);
                if (g_enemies[0].y < minY) minY = g_enemies[0].y;
            }
            prevY = g_enemies[0].y;
        }
        yAfter = g_enemies[0].y;
        plat_set_key('W', 0);
        if (maxStep > 40.0f) snapped = 1;
        fprintf(fp, "41 飞虫击飞: 挑飞 %d, 单帧最大位移 %.0f px(应 < 40), 挑起 y=%.0f, 最高 %.0f, 落地 y=%.0f\n",
                launched, (double)maxStep, (double)yAtHit, (double)minY, (double)yLand);
        fprintf(fp, "   %s\n",
                (launched && !snapped && yLand > 0.0f && fabsf(yLand - yAtHit) < 20.0f)
                    ? "通过(落回原地, 不会瞬移回出生点)" : "失败");
        enemy_clear();
    }

    fprintf(fp, "\n帧步长 %.4f s, 目标 60 fps\n", 1.0 / 60.0);
    fclose(fp);
    g_running = 0;
}

/* ---------- 自动试玩: 用简单 AI 从头打到 BOSS, 验证关卡可通行 ---------- */
static void bot_mode(void)
{
    FILE* fp = fopen("bot.txt", "w");
    Player* p = &g_player;
    int i, k;
    int lastRoom = -1;
    int jumped = 0;
    int atkCool = 0;
    int stuck = 0;
    float lastX = 0.0f;
    if (!fp) { g_running = 0; return; }

    g_storyOn = 0;               /* 机器人只管打, 不看过场不读碑文 */
    /* 固定按名义难度测: 自适应加成清零, 保证每次试跑同一套数值, 结果可复现 */


    fprintf(fp, "==== 自动试玩日志 ====\n");
    game_new(1);
    g_fade = 0.0f;
    /* 固定按名义难度测: game_new 会按档案重算自适应加成, 这里清零,
       保证每次试跑都是同一套数值, 机器人成绩才能复现 */
    g_difficulty = 0;
    g_extraHp = 0;
    g_bossHpBonus = 0;

    /* 打印关卡数据, 确认加载的是最新布局 */
    for (k = 0; k < ROOM_MAX; k++) {
        fprintf(fp, "房间%d %s: %d 块平台, 宽 %.0f\n",
                k, g_rooms[k].name, g_rooms[k].plCount, (double)g_rooms[k].width);
        {
            int q;
            for (q = 0; q < g_rooms[k].plCount; q++)
                fprintf(fp, "   #%d x=%.0f y=%.0f w=%.0f h=%.0f%s\n",
                        q, (double)g_rooms[k].pl[q].x, (double)g_rooms[k].pl[q].y,
                        (double)g_rooms[k].pl[q].w, (double)g_rooms[k].pl[q].h,
                        g_rooms[k].pl[q].oneway ? " (单向)" : "");
        }
    }

    for (i = 0; i < 60 * 120; i++) {          /* 最多模拟 120 秒 */
        int gapAhead, blocked, enemyNear;
        if (g_state != S_PLAY) {
            fprintf(fp, "[死亡点] 帧 %d 房间 %d x=%.0f y=%.0f vy=%.0f 血量 %d\n",
                    i, g_roomIndex, (double)p->x, (double)p->y, (double)p->vy, p->hp);
            break;
        }

        plat_set_key('D', 1);
        /* 只有"脚下 120px 内都没有东西"才算真断口;
           否则从台阶边上走下去, 下面还有地面, 不该起跳 */
        gapAhead = !col_point_solid(p->x + 46.0f, p->y + 8.0f) &&
                   !col_point_solid(p->x + 46.0f, p->y + 120.0f);
        blocked  = (p->onGround && fabsf(p->vx) < 40.0f);
        enemyNear = 0;
        for (k = 0; k < g_enemyCount; k++) {
            float dx = g_enemies[k].x - p->x;
            if (g_enemies[k].alive && dx > -20.0f && dx < 110.0f) enemyNear = 1;
        }

        /* 前方有怪: 落地后停下来砍, 不要硬冲过去挨打; 空中保持前进 */
        if (enemyNear && p->onGround) {
            plat_set_key('D', 0);
            if (atkCool == 0) {
                plat_set_key('J', 1);
                atkCool = 20;
            }
        }

        /* 卡住检测: 45 帧没挪窝就强制起跳 + 冲刺, 防止 AI 死锁 */
        if (fabsf(p->x - lastX) < 1.0f) stuck++; else stuck = 0;
        lastX = p->x;
        if (stuck > 45) {
            plat_set_key(VK_SPACE, 1);
            plat_set_key('L', 1);
            jumped = 10;
            stuck = 0;
            plat_set_key('D', 1);
        }
        /* 跳跃: 前方是坑或被卡住 —— 按住 11 帧再松手, 保证每次都是完整高度 */
        if (p->onGround && gapAhead && jumped == 0 && !enemyNear) {   /* 只在真断口前起跳, 站着打怪不乱跳 */
            plat_set_key(VK_SPACE, 1);
            jumped = 22;   /* 按住到上升结束: 以前跳短了还能靠蹭边吸附, 现在必须真跳上去 */
        } else if (jumped > 0) {
            jumped--;
            if (jumped == 0) plat_set_key(VK_SPACE, 0);
        } else if (p->onGround) {
            plat_set_key(VK_SPACE, 0);      /* 落地就松手, 保证下一次还能按下 */
        }
        /* 残血就磕回响回血(和人类玩家一样), 过人机不会用 E 而已 */
        /* 残血就磕回响回血(和人类玩家一样); BOSS 狂化后一击两格, 提前到 3 血就喝 */
        plat_set_key('E', (p->hp <= (g_boss.rage ? 4 : 2) && p->soul >= 5 && (i % 2) == 0) ? 1 : 0);

        if (atkCool > 0) {
            atkCool--;
            if (atkCool == 8) plat_set_key('J', 0);
        }
        /* BOSS 战: 先走近到攻击范围内再砍, 不然会站在两米外空挥 */
        if (g_room->hasBoss && g_boss.alive) {
            float dx = g_boss.x - p->x;
            plat_set_key('A', 0);
            plat_set_key('L', 0);
            /* BOSS 蓄力/冲撞临身时用冲刺无敌帧穿过去(BOSS 房平地, 无掉坑风险) */
            if ((g_boss.state == B_WINDUP || g_boss.state == B_DASH) &&
                fabsf(dx) < 160.0f && p->dashCd <= 0.0f && (i % 2) == 0)
                plat_set_key('L', 1);
            if (g_boss.state == B_BELL || g_boss.state == B_RITE) {
                /* 巨钟过场 / 空中大招: 打也白打, 改为保命 ——
                   大招期间往场地边缘跑 + 有节奏地起跳躲地面冲击波 */
                plat_set_key('J', 0);
                atkCool = 12;
                if (g_boss.state == B_RITE) {
                    /* 预判起跳: 冲击波从钟心以 460px/s 向两侧跑,
                       算出它离自己的距离, 临身 80px 内就跳 */
                    float e = 4.0f - g_boss.timer;
                    float dpx = fabsf(p->x - g_boss.bellX);
                    int w, jumpNow = 0;
                    for (w = 0; w < g_boss.riteWave; w++) {
                        float wd = 460.0f * (e - (0.4f + (float)w * 1.0f));
                        if (wd > 0.0f && fabsf(wd - dpx) < 80.0f) jumpNow = 1;
                    }
                    if (p->x < g_boss.bellX) { plat_set_key('D', 0); plat_set_key('A', 1); }
                    else                     { plat_set_key('A', 0); plat_set_key('D', 1); }
                    if (jumpNow && p->onGround) { plat_set_key(VK_SPACE, 1); jumped = 16; }
                    if (atkCool == 0) { plat_set_key('J', 1); atkCool = 16; }   /* 挥剑格挡虚空弹 */
                } else {
                    plat_set_key('D', 0);
                }
            } else if (dx > 78.0f) {
                if (p->hp <= 1 && dx < 300.0f &&
                    (g_boss.state == B_WINDUP || g_boss.state == B_DASH))
                    plat_set_key('D', 0);          /* 1 血谨慎期: BOSS 蓄力/冲撞时保持中距离 */
                else
                    plat_set_key('D', 1);
            } else if (dx < -78.0f) {
                if (p->hp <= 1 && dx > -300.0f &&
                    (g_boss.state == B_WINDUP || g_boss.state == B_DASH))
                    plat_set_key('A', 0);
                else {
                    plat_set_key('D', 0);
                    plat_set_key('A', 1);
                }
            } else {
                if (p->hp <= 1 && (g_boss.state == B_WINDUP || g_boss.state == B_DASH)) {
                    /* 1 血不贴身: BOSS 要撞了就退开, 其余时机照常还手攒回响 */
                    if (dx > 0) { plat_set_key('D', 0); plat_set_key('A', 1); }
                    else        { plat_set_key('A', 0); plat_set_key('D', 1); }
                } else {
                    plat_set_key('D', 0);
                    plat_set_key('A', 0);
                    if (atkCool == 0) {
                        plat_set_key('J', 1);
                        atkCool = 14;      /* 攻击总时长 0.23s ≈ 14 帧, 贴着这个节奏连砍 */
                    }
                }
            }
            /* BOSS 的地面冲击波: 有节奏起跳躲 */
            if (g_boss.state == B_WAVE && p->onGround && (i % 30) < 12) {
                plat_set_key(VK_SPACE, 1);
                jumped = 14;
            }

            /* ---------- 威胁感知: 看场上弹幕决定"跳 / 冲 / 格挡 / 让开" ----------
               这是这一版新加的: 招式多起来之后, 只会"走过去砍"的机器人会被
               落雷和预警柱白打, 根本走不到 BOSS 面前。 */
            {
                int k2, fleeSign = 0, danger = 0, parryNow = 0;
                float waveD = 9999.0f, fallD = 9999.0f;
                for (k2 = 0; k2 < 64; k2++) {
                    float qx, qy, qvx, qvy, qwarn;
                    int qt;
                    if (!boss_proj_info(k2, &qx, &qy, &qvx, &qvy, &qwarn, &qt)) continue;
                    if (qwarn > 0.05f) {
                        /* 预警中的柱子/地裂: 站在那一格就得处理 */
                        if (qt == BPROJ_PILLAR && fabsf(qx - p->x) < 54.0f && qwarn < 0.34f) {
                            danger = 1;                    /* 柱子太高, 只能跑 */
                            fleeSign = (qx > p->x) ? -1 : 1;
                        } else if (qt == BPROJ_FISSURE && fabsf(qx - p->x) < 40.0f &&
                                   qwarn < 0.16f) {
                            danger = 3;                    /* 地裂矮一截, 掐点跳过去 */
                        }
                        continue;
                    }
                    if (qt == BPROJ_FALL) {
                        if (fabsf(qx - p->x) < 46.0f) {
                            float d = fabsf(qy - p->y);
                            if (d < fallD) { fallD = d; danger = 2; fleeSign = (qx > p->x) ? -1 : 1; }
                        }
                    } else if (qt == BPROJ_WAVE) {
                        float d = fabsf(qx - p->x);
                        if (d < waveD) waveD = d;
                    } else {
                        /* 回旋刃 / 虚空弹 / 弹跳球: 近了就处理 */
                        if (fabsf(qx - p->x) < 86.0f && fabsf(qy - (p->y - 40.0f)) < 90.0f) {
                            parryNow = 1;
                        }
                    }
                }
                if (waveD < 120.0f && p->onGround) {       /* 冲击波: 跳 */
                    plat_set_key(VK_SPACE, 1);
                    jumped = 16;
                }
                if (danger == 1 && p->dashCd <= 0.0f) {    /* 柱子底下: 冲刺让开 */
                    if (fleeSign > 0) { plat_set_key('D', 0); plat_set_key('A', 1); }
                    else              { plat_set_key('A', 0); plat_set_key('D', 1); }
                    plat_set_key('L', 1);
                } else if (danger == 3) {                  /* 地裂: 起跳越过 */
                    if (p->onGround) { plat_set_key(VK_SPACE, 1); jumped = 18; }
                } else if (danger == 2) {                  /* 落雷正下方: 走开 */
                    if (fleeSign > 0) { plat_set_key('D', 0); plat_set_key('A', 1); }
                    else              { plat_set_key('A', 0); plat_set_key('D', 1); }
                    if (p->onGround && fallD < 150.0f) { plat_set_key(VK_SPACE, 1); jumped = 14; }
                } else if (parryNow && atkCool == 0) {     /* 弹幕临身: 挥剑挡(格挡还能攒回响回血) */
                    plat_set_key('J', 1);
                    atkCool = 12;
                }
            }
        }

        run_frames(1);

        if (g_roomIndex != lastRoom) {
            lastRoom = g_roomIndex;
            fprintf(fp, "[%6.2fs] 进入房间 %d: %s   x=%.0f  血量 %d/%d\n",
                    (double)g_runTime, g_roomIndex, g_room->name,
                    (double)p->x, p->hp, p->hpMax);
        }
        if (i % 120 == 0) {
            fprintf(fp, "[%6.2fs] 房间 %d  x=%.0f  y=%.0f  血量 %d  击杀 %d  死亡 %d  BOSS %d/%d\n",
                    (double)g_runTime, g_roomIndex, (double)p->x, (double)p->y,
                    p->hp, g_kills, g_deaths, g_boss.alive ? g_boss.hp : 0, g_boss.hpMax);
        }

    }

    fprintf(fp, "\n---- 试玩结束 ----\n");
    fprintf(fp, "结果: %s   状态 %d   房间 %d   用时 %.1fs   血量 %d/%d\n",
            g_result == R_WIN ? "通关" : "未通关",
            g_state, g_roomIndex, (double)g_runTime, p->hp, p->hpMax);
    fprintf(fp, "击杀 %d, 死亡 %d, 命中 %d, 受击 %d\n",
            g_kills, g_deaths, g_hitsDone, g_hitsTaken);
    if (g_room->hasBoss)
        fprintf(fp, "BOSS 剩余血量 %d/%d, 阶段 %d\n", g_boss.hp, g_boss.hpMax, g_boss.phase);

    fclose(fp);
    g_running = 0;
}

/* ---------- 生成示范档案(答辩演示用, 也可用于"统计报表"的空库对照) ---------- */
static void seed_mode(void)
{
    static const char* NAME[4] = { "旅人", "夜行者", "拾钟人", "无名的钟客" };
    static const int   SC[4]   = { 86, 74, 62, 91 };
    static const int   TM[4]   = { 195, 240, 268, 173 };
    static const int   ROOMB[4]= { 3, 3, 2, 3 };
    static const int   DE[4]   = { 2, 4, 6, 1 };
    Record r;
    int i;

    arc_open_new();
    for (i = 0; i < 4; i++) {
        memset(&r, 0, sizeof(r));
        strncpy(r.name, NAME[i], sizeof(r.name) - 1);
        strcpy(r.date, "2026-12-14");
        r.slot = 1 + i % 3;
        r.deaths = DE[i];
        r.time_s = TM[i];
        r.kill = 2 + i;
        r.hits = 18 + i * 6;
        r.hits_taken = DE[i] + 2;
        r.room_best = ROOMB[i];
        r.score = SC[i];
        r.valid = 1;
        arc_add(&r);
    }
    g_running = 0;
}

/* ---------- 敌人图鉴截图: 六种杂兵排一排, 顺便标上名字 ---------- */
static void bestiary_mode(void)
{
    static const int TY[6] = { E_WRAITH, E_SERVANT, E_ARCHER, E_FLYER, E_CRAWLER, E_MAGICFLY };
    static const wchar_t* NM[6] = { L"巡逻兵", L"钟仆", L"射手", L"尖刺飞虫", L"爬行者", L"魔法飞虫" };
    static const wchar_t* DS[6] = { L"地面巡逻 · 长矛", L"地面冲锋 · 钟形",
                                    L"地面远程 · 骨刺", L"空中俯冲 · 尖刺",
                                    L"贴地突进 · 甲壳", L"空中远程 · 双联魔弹" };
    int i;
    game_new(1);
    g_fade = 0.0f;
    room_load(0);
    enemy_clear();
    g_player.x = -400.0f;      /* 主角挪出画面 */
    for (i = 0; i < 6; i++) {
        float y = (TY[i] == E_FLYER || TY[i] == E_MAGICFLY) ? 470.0f : 646.0f;
        enemy_spawn(TY[i], 205.0f + (float)i * 172.0f, y);
        g_enemies[g_enemyCount - 1].fireCd = 99.0f;   /* 别在拍照的时候开火 */
    }
    sim(20);
    g_msgTimer = 0;
    cam_set(0.0f, 0.0f);
    g_player.x = -400.0f;   /* 主角彻底移出画面 */      /* 相机归零, 让世界坐标 = 屏幕坐标 */
    draw_world();   /* 只画世界不画 HUD, 免得血条和提示条盖住图鉴 */
    for (i = 0; i < 6; i++) {
        float x = 205.0f + (float)i * 172.0f;
        gfx_text_c((int)x, 672, NM[i], 17, 0x00E8E0D0u, 1);
        gfx_text_c((int)x, 696, DS[i], 12, 0x009088A8u, 0);
    }
    gfx_text(60, 40, L"敌 人 图 鉴", 30, 0x00E8D8A8u, 1);
    gfx_text(62, 82, L"ENEMY  BESTIARY", 13, 0x00908070u, 0);
    plat_shot("bestiary.bmp");
    g_running = 0;
}

/* ---------- 造型对照图: 主角 + BOSS 三阶段并排, 用来核对设定图 ---------- */
static void art_mode(void)
{
    game_new(1);
    g_fade = 0.0f;
    room_load(0);
    enemy_clear();
    g_player.x = -600.0f;          /* 先把主角挪走, 让 draw_world 不画它 */
    cam_set(0.0f, 0.0f);
    draw_world();
    cam_set(0.0f, 0.0f);

    /* 主角站在左边 */
    g_player.x = 210.0f;
    g_player.y = 650.0f;
    g_player.face = 1;
    g_player.atkPhase = 0;
    g_player.charging = 0;
    player_draw();

    /* BOSS 三阶段 */
    boss_draw_phase1(520.0f, 650.0f, 172.0f, 1.7f);
    boss_draw_phase2(830.0f, 650.0f, 178.0f, 2.9f);
    boss_draw_phase3(1140.0f, 650.0f, 186.0f, 4.3f);

    gfx_text(150, 60, L"造 型 对 照", 30, 0x00E8D8A8u, 1);
    gfx_text(152, 100, L"CHARACTER  /  BOSS  PHASES", 13, 0x00908070u, 0);
    gfx_text_c(210, 690, L"旅人", 18, 0x00E8E0D0u, 1);
    gfx_text_c(520, 690, L"第一阶段 · 觉醒", 18, 0x00E8E0D0u, 1);
    gfx_text_c(830, 690, L"第二阶段 · 望化", 18, 0x00E8E0D0u, 1);
    gfx_text_c(1140, 690, L"第三阶段 · 终焉", 18, 0x00E8E0D0u, 1);
    plat_shot("art.bmp");
    g_running = 0;
}

/* ---------- 精确限帧 ----------
   目标帧长 = 逻辑步长 = 1/60 秒。Sleep 的粒度取决于系统定时器(默认 15.6ms),
   直接靠它限帧会一睡就过头, 帧间隔被拉到 20ms 以上, 固定步长的主循环就会
   一会儿"这帧 0 步"、一会儿"这帧 2 步", 画面看着一顿一顿的(所谓发滞)。
   这里先用高精度可等待定时器(精度约 0.5ms)睡到只剩 1ms, 再用自旋收尾,
   帧间隔就贴住了 16.7ms; 自旋最长 1ms, 对 CPU 占用几乎无影响。 */
static void frame_wait(double frameStart)
{
    const double target = 1.0 / 60.0;
    double el = plat_now() - frameStart;
    if (el < target) {
        double rest = target - el;
        if (rest > 0.0016) plat_wait((rest - 0.0010) * 1000.0);
        while (plat_now() - frameStart < target) { /* 自旋收尾 */ }
    }
}

/* ---------- 性能自检: 量真实主循环的帧时间与"没走逻辑的帧"占比 ----------
   操作发滞时用它定位: 是逻辑步慢、绘制慢, 还是限帧(1/75)比逻辑步长(1/60)快
   导致一部分帧一步逻辑都没走 —— 最后这种情况会让"每次按下只生效一次"的
   边沿按键在那几帧里被丢掉, 表现就是"走着按跳跃没反应"。 */
static void perf_mode(void)
{
    FILE* fp = fopen("perf.txt", "w");
    int i, k;
    int zeroStep = 0, oneStep = 0, moreStep = 0;
    double last, now, dt, a, b, worst = 0.0, sumFrame = 0.0;
    double tStep = 0.0, tDraw = 0.0, tPres = 0.0;
    const int N = 240;
    if (!fp) { g_running = 0; return; }

    g_storyOn = 0;
    game_new(1);
    g_fade = 0.0f;
    room_load(0);

    fprintf(fp, "==== 性能自检 (1280x720 软件光栅 + GDI 文字) ====\n");

    /* 预热: 建字体、解码贴图, 别让第一次的开销算进统计 */
    for (i = 0; i < 40; i++) { game_step(1.0f / 75.0f); dispatch_draw(); plat_present(); }

    /* 1) 分段耗时: 三个房间各跑 N 帧, 看绘制是不是瓶颈 */
    for (k = 0; k < ROOM_MAX; k++) {
        double s = 0.0, d = 0.0, p = 0.0;
        room_load(k);
        g_player.x = g_room->spawnX;
        g_player.y = g_room->spawnY;
        for (i = 0; i < N; i++) {
            a = plat_now(); game_step(1.0f / 60.0f); b = plat_now(); s += b - a;
            a = plat_now(); dispatch_draw();          b = plat_now(); d += b - a;
            a = plat_now(); plat_present();           b = plat_now(); p += b - a;
        }
        fprintf(fp, "房间%d %-12s 逻辑 %.2f ms  绘制 %.2f ms  贴屏 %.2f ms\n",
                k, g_rooms[k].name, s * 1000.0 / N, d * 1000.0 / N, p * 1000.0 / N);
        if (k == 0) { tStep = s * 1000.0 / N; tDraw = d * 1000.0 / N; tPres = p * 1000.0 / N; }
    }

    /* 2) 真实节拍: 完全照 WinMain 的写法(限帧 1/60 + 高精度等待), 统计帧间隔与"零逻辑帧" */
    room_load(0);
    g_player.x = g_room->spawnX;
    g_player.y = g_room->spawnY;
    last = plat_now();
    for (i = 0; i < N; i++) {
        int st;
        now = plat_now();
        dt = now - last;
        last = now;
        if (dt > 0.10) dt = 0.10;
        g_time += (float)dt;

        st = game_step((float)dt);
        if (st == 0) zeroStep++;
        else if (st == 1) oneStep++;
        else moreStep++;

        dispatch_draw();
        plat_present();

        if (dt > worst) worst = dt;
        sumFrame += dt;
        frame_wait(last);
    }
    fprintf(fp, "\n真实节拍: 平均帧间隔 %.2f ms (约 %.1f fps), 最差 %.2f ms\n",
            sumFrame * 1000.0 / N, N / (sumFrame > 0.0 ? sumFrame : 1.0), worst * 1000.0);
    fprintf(fp, "零逻辑帧 %d / %d (%.1f%%), 单步帧 %d, 多步帧 %d\n",
            zeroStep, N, 100.0 * zeroStep / N, oneStep, moreStep);
    {
        /* 诊断: 等待精度。Sleep 粒度取决于系统定时器(默认 15.6ms), 一睡就过头;
           高精度可等待定时器不需要 timeBeginPeriod 也能到 0.5ms 级。 */
        double s0 = plat_now(), s1, s2;
        Sleep(5);
        s1 = plat_now() - s0;
        s0 = plat_now();
        plat_wait(5.0);
        s2 = plat_now() - s0;
        fprintf(fp, "等待精度: Sleep(5) = %.2f ms, 高精度定时器(5ms) = %.2f ms\n",
                s1 * 1000.0, s2 * 1000.0);
        fprintf(fp, "限帧目标 16.67 ms, 实测平均 %.2f ms —— %s\n",
                sumFrame * 1000.0 / N,
                (sumFrame * 1000.0 / N < 18.0) ? "贴住 60fps"
                                              : "限帧等待没贴住(检查系统定时器/电源模式)");
    }
    fprintf(fp, "节拍来源: %s\n", plat_is_fullscreen()
            ? "全屏: DwmFlush 对齐合成 + 精确限帧"
            : "窗口: 精确限帧 1/60(自旋收尾)");
    fprintf(fp, "零逻辑帧的含义: 这一帧渲染间隔 < 16.7ms, 世界一步没走。\n");
    fprintf(fp, "旧实现会把这种帧里的按下当帧清掉 —— 这些帧里的按键 100%% 丢失(手感即\"卡键\")。\n");

    fprintf(fp, "\n结论: 逻辑 %.2f + 绘制 %.2f + 贴屏 %.2f = %.2f ms/帧, 16.7ms 预算下%s\n",
            tStep, tDraw, tPres, tStep + tDraw + tPres,
            (tStep + tDraw + tPres > 16.7) ? "超支(会掉帧)" : "有余量");

    fclose(fp);
    g_running = 0;
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow)
{
    double last, now, dt;
    LPWSTR* argv;
    int argc = 0;
    int i;
    int steps = 0;
    int mode = 0;              /* 0 正常  1 截图  2 自检 */

    (void)hPrev; (void)lpCmd; (void)nShow;

    argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (i = 1; i < argc; i++) {
        if (wcscmp(argv[i], L"--shot") == 0) mode = 1;
        if (wcscmp(argv[i], L"--selftest") == 0) mode = 2;
        if (wcscmp(argv[i], L"--mech") == 0) mode = 3;
        if (wcscmp(argv[i], L"--bot") == 0) mode = 4;
        if (wcscmp(argv[i], L"--seed") == 0) mode = 5;
        if (wcscmp(argv[i], L"--bestiary") == 0) mode = 6;
        if (wcscmp(argv[i], L"--fstest") == 0) mode = 7;
        if (wcscmp(argv[i], L"--cutscene") == 0) mode = 8;
        if (wcscmp(argv[i], L"--perf") == 0) mode = 9;
        if (wcscmp(argv[i], L"--art") == 0)  mode = 10;
    }

    if (!plat_init(hInst)) return 1;

    data_init();
    room_setup();
    g_room = &g_rooms[0];      /* 主菜单背景需要房间配色 */
    arc_init();
    srand((unsigned int)plat_now());

    if (mode == 0) plat_apply_saved_fullscreen();   /* 正常启动时恢复上次的全屏设置 */
    if (mode == 1) { shot_mode();   plat_shutdown(); return 0; }
    if (mode == 2) { selftest_mode(); plat_shutdown(); return 0; }
    if (mode == 3) { mech_mode();   plat_shutdown(); return 0; }
    if (mode == 4) { bot_mode();    plat_shutdown(); return 0; }
    if (mode == 5) { seed_mode();   plat_shutdown(); return 0; }
    if (mode == 6) { bestiary_mode(); plat_shutdown(); return 0; }
    if (mode == 7) { plat_fullscreen_test("fstest.txt"); plat_shutdown(); return 0; }
    if (mode == 9) { perf_mode();   plat_shutdown(); return 0; }
    if (mode == 10) { art_mode();    plat_shutdown(); return 0; }

    if (mode == 8) {            /* --cutscene: 不用打两关, 直接播进 BOSS 关前的漫画过场 */
        game_new(1);
        room_load(1);
        g_fade = 0.0f;
        if (!cutscene_start()) game_enter_next_room();
    }

    last = plat_now();
    while (g_running) {
        if (!plat_pump()) break;
        now = plat_now();
        dt = now - last;
        last = now;
        if (dt > 0.10) dt = 0.10;      /* 防止切窗口回来一次跳太多 */
        g_time += (float)dt;

        dispatch_key(any_key());
        if (key_press(VK_F12)) plat_shot("screenshot.bmp");
        if (key_press(VK_F11) || (key_down(VK_MENU) && key_press(VK_RETURN)))
            plat_toggle_fullscreen();

        if (g_state == S_PLAY) {
            steps = game_step((float)dt);
            if (steps == 0) {
                /* 这一帧的渲染间隔还没攒够一个 1/60 秒的逻辑步:
                   世界一步没走, 但按键已经挂起等下一次逻辑步消费, 不会丢 */
            }
        } else {
            plat_game_consume();        /* 不在游戏里: 挂起的操作键直接作废, 免得回到游戏后突然起跳 */
            if (g_state == S_CUT) cutscene_step((float)dt);
            else if (g_state == S_TALK) talk_step((float)dt);
        }
        if (g_msgTimer > 0) g_msgTimer--;

        ui_fade_frame((float)dt);   /* 界面切换检测 + 淡入衰减 */
        dispatch_draw();
        ui_fade_draw();             /* 界面切换的黑幕盖在最上层 */
        plat_present();

        /* 限帧: 目标就是逻辑步长 1/60 —— 渲染节拍与逻辑节拍对齐,
           一帧一步, 画面匀速(不会出现"这帧走两步、下帧不动"的顿感)。 */
        frame_wait(last);
    }

    plat_shutdown();
    return 0;
}










