/* prj1: source file "prj1820.cpp"
   contains sort_records(), build_rank(), rank_draw()
   排序模块: 直接插入排序(稳定、适合小规模顺序表) —— 对应任务书第 7 项功能。
*/
#include "prj1a.h"
#include "prj1b.h"

/* by: 0 按得分降序  1 按用时升序  2 按日期升序 */
static int rec_less(Record* a, Record* b, int by)
{
    if (by == 0) return a->score > b->score;
    if (by == 1) return a->time_s < b->time_s;
    return strcmp(a->date, b->date) < 0;
}

/* 直接插入排序: 从左到右把每个元素插入前面已排好的序列 */
void sort_records(Record* arr, int n, int by)
{
    int i, j;
    Record key;
    for (i = 1; i < n; i++) {
        key = arr[i];
        j = i - 1;
        while (j >= 0 && rec_less(&key, &arr[j], by)) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

/* 取前 5 名: 先把有效记录拷出来排序, 再截取 */
void build_rank(Record* out, int* n, int by)
{
    int i, cnt = 0;
    for (i = 0; i < g_archive.count; i++)
        if (g_archive.rec[i].valid) {
            out[cnt] = g_archive.rec[i];
            cnt++;
        }
    sort_records(out, cnt, by);
    if (cnt > 5) cnt = 5;
    *n = cnt;
}

static const wchar_t* RANK_TITLE[3] = { L"排行 · 按综合得分", L"排行 · 按通关用时", L"排行 · 按记录日期" };

void rank_draw(void)
{
    Record top[8];
    int n = 0, i;
    wchar_t buf[160];
    unsigned int gold = 0x00D8B978u;
    unsigned int dim  = 0x008A8CA8u;
    unsigned int txt  = 0x00E8E6F0u;

    gfx_rect(0, 0, SCR_W, SCR_H, 0x00100E20u);
    gfx_vgrad(0, 0, SCR_W, SCR_H, 0x00141734u, 0x00080914u);
    gfx_text(80, 44, L"荣 誉 石 碑", 34, gold, 1);
    gfx_text(80, 96, RANK_TITLE[g_rankBy], 17, dim, 0);
    gfx_rect(80, 128, SCR_W - 160, 1, dim);

    build_rank(top, &n, g_rankBy);
    if (n == 0) {
        gfx_text_c(SCR_W / 2, 320, L"石碑上还没有刻下任何名字。", 22, dim, 0);
        gfx_text_c(SCR_W / 2, 360, L"完成一次试炼后, 这里会记住你。", 18, dim, 0);
    }
    for (i = 0; i < n; i++) {
        int y = 160 + i * 88;
        unsigned int c = (i == 0) ? 0x00F0D890u : 0x00B0B2C8u;
        gfx_text(110, y + 12, i == 0 ? L"壹" : (i == 1 ? L"贰" : (i == 2 ? L"叁" : (i == 3 ? L"肆" : L"伍"))),
                 26, c, 1);
        gfx_text(180, y, wide_of(top[i].name), 26, c, 1);
        swprintf(buf, 160, L"得分 %d    用时 %d:%02d    死亡 %d",
                 top[i].score, top[i].time_s / 60, top[i].time_s % 60, top[i].deaths);
        gfx_text(180, y + 36, buf, 16, dim, 0);
        swprintf(buf, 160, L"第%d槽  %d", top[i].slot, top[i].room_best);
        gfx_text_r(1150, y + 12, buf, 15, dim, 0);
        gfx_rect(110, y + 76, 1060, 1, 0x00404460u);
    }
    gfx_text(80, 660, L"← → 切换排序依据      ESC 返回", 15, dim, 0);
    (void)txt;
}

void rank_key(int vk)
{
    if (vk == VK_LEFT)  g_rankBy = (g_rankBy + 2) % 3;
    if (vk == VK_RIGHT) g_rankBy = (g_rankBy + 1) % 3;
    if (vk == VK_ESCAPE || vk == VK_RETURN) g_state = S_MENU;
}
