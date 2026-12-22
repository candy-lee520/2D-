/* prj1: source file "prj1810.cpp"
   contains stat_overview(), stat_room_rate(), stat_score_seg(), stats_draw()
   统计模块: 总数、平均值、分段信息与百分比 —— 对应任务书第 6 项功能。
*/
#include "prj1a.h"
#include "prj1b.h"

void stat_overview(int* total, int* sumDeath, int* sumTime,
                   float* avgScore, float* hitRate, int* valid)
{
    int i, n = 0, d = 0, t = 0, sc = 0, hh = 0, ht = 0;
    for (i = 0; i < g_archive.count; i++) {
        Record* r = &g_archive.rec[i];
        if (!r->valid) continue;
        n++;
        d += r->deaths;
        t += r->time_s;
        sc += r->score;
        hh += r->hits;
        ht += r->hits_taken;
    }
    if (total)    *total = n;
    if (sumDeath) *sumDeath = d;
    if (sumTime)  *sumTime = t;
    if (avgScore) *avgScore = (n > 0) ? (float)sc / (float)n : 0.0f;
    if (hitRate) {
        int den = hh + ht;
        *hitRate = (den > 0) ? (float)hh * 100.0f / (float)den : 0.0f;
    }
    if (valid) *valid = n;
}

/* 每个房间的通过率: 记录里的 room_best > r 表示通过了第 r 号房间 */
void stat_room_rate(float* rate)
{
    int i, r, n = 0;
    int pass[ROOM_MAX];
    for (r = 0; r < ROOM_MAX; r++) pass[r] = 0;
    for (i = 0; i < g_archive.count; i++) {
        Record* rec = &g_archive.rec[i];
        if (!rec->valid) continue;
        n++;
        for (r = 0; r < ROOM_MAX; r++)
            if (rec->room_best > r) pass[r]++;
    }
    for (r = 0; r < ROOM_MAX; r++)
        rate[r] = (n > 0) ? (float)pass[r] * 100.0f / (float)n : 0.0f;
}

/* 分数分段: <60 / 60~69 / 70~79 / 80~89 / 90~100 (与任务书分段统计的例子同构) */
void stat_score_seg(int* seg, int* total)
{
    int i, n = 0;
    for (i = 0; i < 5; i++) seg[i] = 0;
    for (i = 0; i < g_archive.count; i++) {
        Record* r = &g_archive.rec[i];
        int s;
        if (!r->valid) continue;
        n++;
        s = r->score;
        if (s < 60)      seg[0]++;
        else if (s < 70) seg[1]++;
        else if (s < 80) seg[2]++;
        else if (s < 90) seg[3]++;
        else             seg[4]++;
    }
    if (total) *total = n;
}

static const wchar_t* SEG_NAME[5] = {
    L"不及格 (<60)", L"及格 (60~69)", L"中等 (70~79)", L"良好 (80~89)", L"优秀 (90~100)"
};

void stats_draw(void)
{
    int total = 0, sumDeath = 0, sumTime = 0;
    float avgScore = 0.0f, hitRate = 0.0f;
    float rate[ROOM_MAX];
    int seg[5];
    int segTotal = 0;
    int i;
    wchar_t buf[128];
    unsigned int gold = 0x00D8B978u;
    unsigned int dim  = 0x008A8CA8u;
    unsigned int txt  = 0x00E8E6F0u;

    gfx_rect(0, 0, SCR_W, SCR_H, 0x00100E20u);
    gfx_vgrad(0, 0, SCR_W, SCR_H, 0x00141734u, 0x00080914u);

    gfx_text(80, 44, L"统 计 报 表", 34, gold, 1);
    gfx_text(80, 96, L"依据当前打开的档案库, 对全部有效记录做分类统计", 16, dim, 0);
    gfx_rect(80, 128, SCR_W - 160, 1, dim);

    stat_overview(&total, &sumDeath, &sumTime, &avgScore, &hitRate, NULL);
    stat_room_rate(rate);
    stat_score_seg(seg, &segTotal);

    /* 左栏: 概览 */
    gfx_text(80, 152, L"概览", 20, gold, 1);
    swprintf(buf, 128, L"有效记录数        %d", total);
    gfx_text(100, 190, buf, 18, txt, 0);
    swprintf(buf, 128, L"累计死亡次数      %d", sumDeath);
    gfx_text(100, 222, buf, 18, txt, 0);
    swprintf(buf, 128, L"累计游戏时长      %d 分 %d 秒", sumTime / 60, sumTime % 60);
    gfx_text(100, 254, buf, 18, txt, 0);
    swprintf(buf, 128, L"平均综合得分      %.1f", (double)avgScore);
    gfx_text(100, 286, buf, 18, txt, 0);
    swprintf(buf, 128, L"命中率(命中/出手) %.1f%%", (double)hitRate);
    gfx_text(100, 318, buf, 18, txt, 0);

    /* 右栏: 各房间通过率 */
    gfx_text(660, 152, L"各房间通过率", 20, gold, 1);
    for (i = 0; i < ROOM_MAX; i++) {
        int y = 196 + i * 58;
        gfx_text(680, y, room_name_w(i), 17, txt, 0);
        gfx_rect(680, y + 28, 380, 8, 0x00303450u);
        gfx_rect(680, y + 28, 380 * rate[i] / 100.0f, 8, 0x00C0475Cu);
        swprintf(buf, 128, L"%.0f%%", (double)rate[i]);
        gfx_text_r(1096, y + 20, buf, 17, gold, 0);
    }

    /* 下方: 分数分段与百分比 */
    gfx_text(80, 400, L"分数分段统计", 20, gold, 1);
    gfx_rect(80, 432, SCR_W - 160, 1, dim);
    for (i = 0; i < 5; i++) {
        int y = 444 + i * 40;
        float pct = (segTotal > 0) ? (float)seg[i] * 100.0f / (float)segTotal : 0.0f;
        gfx_text(96, y, SEG_NAME[i], 17, txt, 0);
        gfx_rect(300, y + 6, 520, 10, 0x00303450u);
        gfx_rect(300, y + 6, 520 * pct / 100.0f, 10, i == 0 ? 0x00803648u : 0x00C0A060u);
        swprintf(buf, 128, L"%d 人    %.1f%%", seg[i], (double)pct);
        gfx_text(846, y, buf, 17, dim, 0);
    }
    gfx_text(80, 660, L"按 ESC 返回档案菜单", 15, dim, 0);
}

void stats_key(int vk)
{
    if (vk == VK_ESCAPE || vk == VK_RETURN) g_state = S_LOG;
}
