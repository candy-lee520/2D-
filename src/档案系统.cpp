/* prj1: source file "prj1800.cpp"
   contains arc_init(), arc_add(), arc_del_logic(), arc_del_phys(), arc_draw()
   档案系统: 顺序表 + 二进制文件, 实现任务书要求的 7 项数据管理功能。
     1 数据文件管理(新建/打开)  2 增加记录  3 显示/查询  4 修改
     5 逻辑删除(可恢复) + 物理删除   6 统计   7 排序
*/
#include "prj1a.h"
#include "prj1b.h"
#include <time.h>

/* 子模式 */
#define M_NORMAL  0
#define M_ADD     1
#define M_QUERY   2
#define M_MODIFY  3
#define M_CONFIRM 4

static char  qHit[32][24];      /* 查询命中的代号缓存 */
static int   qHitIndex[32];
static int   qHitCount = 0;

static void today(char* out)
{
    time_t t;
    struct tm* lt;
    time(&t);
    lt = localtime(&t);
    sprintf(out, "%04d-%02d-%02d", lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday);
}

void arc_init(void)
{
    memset(&g_archive, 0, sizeof(g_archive));
    strcpy(g_archive.path, "archive.dat");
    if (file_exists(g_archive.path)) {
        if (!file_load(g_archive.path, &g_archive))
            set_msg(L"档案文件已损坏, 已新建一个空档案库");
        else
            g_archive.opened = 1;
    }
    if (!g_archive.opened) {
        memset(&g_archive, 0, sizeof(g_archive));
        strcpy(g_archive.path, "archive.dat");
        g_archive.count = 0;
        g_archive.used = 0;
        g_archive.opened = 1;
        file_save(g_archive.path, &g_archive);
    }
}

int arc_open_new(void)
{
    if (file_exists(g_archive.path)) file_backup(g_archive.path);
    memset(&g_archive, 0, sizeof(g_archive));
    strcpy(g_archive.path, "archive.dat");
    g_archive.count = 0;
    g_archive.opened = 1;
    if (!file_save(g_archive.path, &g_archive)) return FALSE;
    g_logCursor = 0;
    return TRUE;
}

int arc_open_old(void)
{
    Archive tmp;
    memset(&tmp, 0, sizeof(tmp));
    if (!file_exists(g_archive.path)) return FALSE;
    if (!file_load(g_archive.path, &tmp)) return FALSE;
    g_archive = tmp;
    if (g_logCursor >= g_archive.count) g_logCursor = 0;
    return TRUE;
}

int arc_add(Record* r)
{
    int i, worst = -1;
    if (!r) return FALSE;
    if (g_archive.count >= MAX_RECORD) {
        /* 档案库满: 淘汰分数最低的一条, 保证新战绩不会丢失 */
        worst = 0;
        for (i = 1; i < g_archive.count; i++) {
            if (!g_archive.rec[i].valid) { worst = i; break; }
            if (g_archive.rec[i].score < g_archive.rec[worst].score) worst = i;
        }
        /* 墓碑槽(已逻辑删除)无条件接受新记录; 只有和有效记录比分数时才淘汰 */
        if (g_archive.rec[worst].valid && r->score <= g_archive.rec[worst].score)
            return FALSE;
        if (g_archive.rec[worst].valid == 0 && r->valid) g_archive.used++;
        g_archive.rec[worst] = *r;
        file_save(g_archive.path, &g_archive);
        return TRUE;
    }
    g_archive.rec[g_archive.count] = *r;
    g_archive.count++;
    if (r->valid) g_archive.used++;
    file_save(g_archive.path, &g_archive);
    return TRUE;
}

int arc_del_logic(int i)
{
    if (i < 0 || i >= g_archive.count) return FALSE;
    if (!g_archive.rec[i].valid) return FALSE;
    g_archive.rec[i].valid = 0;
    if (g_archive.used > 0) g_archive.used--;
    file_save(g_archive.path, &g_archive);
    return TRUE;
}

int arc_restore(int i)
{
    if (i < 0 || i >= g_archive.count) return FALSE;
    if (g_archive.rec[i].valid) return FALSE;
    g_archive.rec[i].valid = 1;
    g_archive.used++;
    file_save(g_archive.path, &g_archive);
    return TRUE;
}

/* 物理删除: 后续元素整体前移, 并重写文件 */
int arc_del_phys(int i)
{
    int k;
    if (i < 0 || i >= g_archive.count) return FALSE;
    if (g_archive.rec[i].valid) g_archive.used--;
    for (k = i; k + 1 < g_archive.count; k++)
        g_archive.rec[k] = g_archive.rec[k + 1];
    g_archive.count--;
    if (g_archive.count < 0) g_archive.count = 0;
    memset(&g_archive.rec[g_archive.count], 0, sizeof(Record));
    file_backup(g_archive.path);
    file_save(g_archive.path, &g_archive);
    return TRUE;
}

int arc_modify(int i, const char* name)
{
    if (i < 0 || i >= g_archive.count || !name) return FALSE;
    strncpy(g_archive.rec[i].name, name, sizeof(g_archive.rec[i].name) - 1);
    g_archive.rec[i].name[sizeof(g_archive.rec[i].name) - 1] = 0;
    file_save(g_archive.path, &g_archive);
    return TRUE;
}

/* 按代号/日期子串查询, 返回命中条数 */
int arc_query(const char* key, int* hit, int maxHit)
{
    int i, n = 0;
    if (!key) return 0;
    for (i = 0; i < g_archive.count && n < maxHit; i++) {
        Record* r = &g_archive.rec[i];
        if (!r->valid) continue;
        if (strstr(r->name, key) || strstr(r->date, key)) {
            if (hit) hit[n] = i;
            n++;
        }
    }
    return n;
}

/* ---------------- 界面 ---------------- */
static void input_line(int y, const wchar_t* label, const char* buf)
{
    wchar_t wb[64];
    int i, n = 0;
    for (i = 0; buf[i] && i < 31; i++) wb[n++] = (wchar_t)buf[i];
    wb[n] = 0;
    gfx_text(80, y, label, 17, 0x00A8A8C0u, 0);
    gfx_rect_a(80.0f, (float)y + 26.0f, 420.0f, 26.0f, 0x00101830u, 200);
    gfx_text(88, y + 30, wb, 18, 0x00F0E8D0u, 0);
    if ((int)(g_time * 3.0f) % 2 == 0) {
        int w = gfx_text_w(wb, 18, 0);
        gfx_rect(88.0f + w + 2.0f, (float)y + 30.0f, 2.0f, 18.0f, 0x00E8D8A8u);
    }
}

void arc_draw(void)
{
    int i;
    wchar_t buf[160];
    unsigned int gold = 0x00D8B978u;
    unsigned int dim  = 0x008A8CA8u;
    unsigned int txt  = 0x00D8D8E8u;
    unsigned int red  = 0x00C05868u;

    gfx_rect(0, 0, SCR_W, SCR_H, 0x000A0C18u);
    gfx_vgrad(0, 0, SCR_W, SCR_H, 0x00121630u, 0x00070810u);

    gfx_text(60, 36, L"钟 井 档 案", 34, gold, 1);
    swprintf(buf, 160, L"档案库 %hs      记录 %d / %d", g_archive.path,
             g_archive.count, MAX_RECORD);
    gfx_text(60, 84, buf, 15, dim, 0);
    gfx_rect(60, 112, SCR_W - 120, 1, 0x00606880u);

    /* 表头 */
    gfx_text(120, 126, L"槽位", 14, dim, 0);
    gfx_text(190, 126, L"代号", 14, dim, 0);
    gfx_text(390, 126, L"日期", 14, dim, 0);
    gfx_text(536, 126, L"得分", 14, dim, 0);
    gfx_text(606, 126, L"用时", 14, dim, 0);
    gfx_text(700, 126, L"死亡", 14, dim, 0);
    gfx_text(776, 126, L"状态", 14, dim, 0);
    gfx_rect(60, 150, SCR_W - 120, 1, 0x00404860u);

    /* 记录行 */
    for (i = 0; i < MAX_RECORD; i++) {
        int y = 158 + i * 36;
        int has = (i < g_archive.count);
        int cur = (i == g_logCursor && has);
        if (cur) {
            gfx_rect_a(60.0f, (float)y - 6.0f, SCR_W - 120.0f, 36.0f, 0x00A09060u, 40);
            gfx_rect_a(60.0f, (float)y - 6.0f, 2.0f, 36.0f, 0x00E8D8A8u, 220);
        }
        swprintf(buf, 160, L"%d", i + 1);
        gfx_text(70, y, buf, 15, cur ? 0x00F0E4C8u : dim, 0);
        if (!has) continue;
        {
            Record* r = &g_archive.rec[i];
            unsigned int c = r->valid ? txt : 0x00605870u;
            swprintf(buf, 160, L"%d", r->slot);
            gfx_text(120, y, buf, 16, c, 0);
            {
                wchar_t wn[24];
                int k;
                const wchar_t* ws = wide_of(r->name);
                for (k = 0; ws[k] && k < 23; k++) wn[k] = ws[k];
                wn[k] = 0;
                gfx_text(190, y, wn, 17, c, cur ? 1 : 0);
            }
            {
                wchar_t wd[16];
                int k;
                for (k = 0; r->date[k] && k < 15; k++) wd[k] = (wchar_t)r->date[k];
                wd[k] = 0;
                gfx_text(390, y, wd, 15, c, 0);
            }
            swprintf(buf, 160, L"%d", r->score);
            gfx_text(536, y, buf, 16, r->valid ? gold : 0x00605870u, 0);
            swprintf(buf, 160, L"%d:%02d", r->time_s / 60, r->time_s % 60);
            gfx_text(606, y, buf, 15, c, 0);
            swprintf(buf, 160, L"%d", r->deaths);
            gfx_text(700, y, buf, 15, c, 0);
            gfx_text(776, y, r->valid ? L"有效" : L"已删除", 15,
                     r->valid ? 0x0090C0A0u : red, 0);
        }
    }
    gfx_rect(60, 158 + MAX_RECORD * 36, SCR_W - 120, 1, 0x00404860u);

    /* 右侧命令清单 */
    {
        const wchar_t* cmd[11] = {
            L"1  新建档案库 (备份旧库)",
            L"2  打开档案库 (读文件)",
            L"3  新增记录",
            L"4  查询记录 (代号/日期)",
            L"5  修改代号",
            L"6  逻辑删除 (可恢复)",
            L"7  恢复已删除记录",
            L"8  物理删除 (先备份)",
            L"9  统计报表",
            L"0  荣誉石碑 (排行榜)",
            L"ESC 返回主菜单"
        };
        int k;
        gfx_rect_a(940.0f, 118.0f, 300.0f, 400.0f, 0x00101830u, 170);
        gfx_text(958, 128, L"命令", 16, gold, 1);
        for (k = 0; k < 11; k++)
            gfx_text(958, 156 + k * 32, cmd[k], 14, k == 10 ? dim : txt, 0);
    }

    /* 底部: 输入或提示 */
    if (g_logMode == M_ADD) {
        input_line(560, L"输入新记录的代号 (字母/数字), ENTER 确认, ESC 取消", g_input);
    } else if (g_logMode == M_QUERY) {
        input_line(560, L"输入查询关键字 (代号或日期片段), ENTER 确认, ESC 取消", g_input);
    } else if (g_logMode == M_MODIFY) {
        input_line(560, L"输入新的代号, ENTER 确认, ESC 取消", g_input);
    } else if (g_logMode == M_CONFIRM) {
        swprintf(buf, 160, L"确认物理删除第 %d 条记录? 该操作不可恢复 (Y/N)", g_logCursor + 1);
        gfx_text(80, 560, buf, 18, red, 1);
    } else {
        gfx_text(80, 540, L"↑ ↓ 选择记录    1~9 / 0 执行命令    ESC 返回", 15, dim, 0);
        if (qHitCount > 0) {
            swprintf(buf, 160, L"上次查询命中 %d 条", qHitCount);
            gfx_text(80, 572, buf, 15, gold, 0);
        }
    }

    if (g_msgTimer > 0 && g_msg[0])
        gfx_text(80, 620, g_msg, 16, 0x00E8D8A8u, 0);

    gfx_text_r(SCR_W - 60, SCR_H - 40,
               L"数据文件: 二进制 + 文件头魔数 + 校验和", 13, dim, 0);
}

/* 处理字符输入, 返回 1 表示已确认 */
static int input_step(void)
{
    int ch;
    /* 一帧内可能收到多个 WM_CHAR(快速输入/输入法上屏), 必须全部取完, 否则会丢字 */
    while ((ch = key_char()) != 0) {
        if (ch == 8) {
            if (g_inputLen > 0) g_input[--g_inputLen] = 0;
        } else if (g_inputLen < 20) {
            g_input[g_inputLen++] = (char)ch;
            g_input[g_inputLen] = 0;
        }
    }
    if (key_press(VK_ESCAPE)) { g_logMode = M_NORMAL; g_inputOn = 0; return 0; }
    if (key_press(VK_RETURN)) { g_inputOn = 0; return 1; }
    return 0;
}

void arc_key(int vk)
{
    int mode = g_logMode;

    if (mode != M_NORMAL) {
        if (mode == M_CONFIRM) {
            if (key_press('Y')) {
                if (arc_del_phys(g_logCursor)) {
                    set_msg(L"已物理删除该记录");
                    if (g_logCursor >= g_archive.count && g_logCursor > 0) g_logCursor--;
                } else set_msg(L"删除失败");
                g_logMode = M_NORMAL;
            } else if (key_press('N') || key_press(VK_ESCAPE) || key_press(VK_RETURN)) {
                g_logMode = M_NORMAL;
                set_msg(L"已取消");
            }
            return;
        }
        if (input_step()) {
            if (mode == M_ADD) {
                Record r;
                memset(&r, 0, sizeof(r));
                strncpy(r.name, g_input[0] ? g_input : "LvRen", sizeof(r.name) - 1);
                today(r.date);
                r.slot = 1 + (g_archive.count % 3);
                r.valid = 1;
                if (arc_add(&r)) {
                    g_logCursor = g_archive.count - 1;
                    set_msg(L"已新增一条记录");
                } else set_msg(L"档案库已满 (最多 8 条)");
            } else if (mode == M_QUERY) {
                int hit[32];
                int n = arc_query(g_input, hit, 32);
                int k;
                qHitCount = n;
                for (k = 0; k < n && k < 32; k++) {
                    qHitIndex[k] = hit[k];
                    strncpy(qHit[k], g_archive.rec[hit[k]].name, 23);
                }
                if (n > 0) {
                    g_logCursor = hit[0];
                    set_msg(L"查询完成, 光标已定位到第一条命中记录");
                } else set_msg(L"没有匹配的记录");
            } else if (mode == M_MODIFY) {
                if (g_input[0] && arc_modify(g_logCursor, g_input))
                    set_msg(L"代号已修改并保存");
                else set_msg(L"修改失败: 代号不能为空");
            }
            g_logMode = M_NORMAL;
        }
        return;
    }

    /* 普通模式 */
    if (key_press(VK_UP) && g_archive.count > 0) {
        g_logCursor = (g_logCursor + g_archive.count - 1) % g_archive.count;
    }
    if (key_press(VK_DOWN) && g_archive.count > 0) {
        g_logCursor = (g_logCursor + 1) % g_archive.count;
    }
    if (key_press(VK_ESCAPE)) { g_state = S_MENU; return; }

    if (key_press('1')) {
        if (arc_open_new()) set_msg(L"已新建空档案库, 旧库备份为 archive.dat.bak");
        else set_msg(L"新建失败");
    }
    if (key_press('2')) {
        if (arc_open_old()) set_msg(L"已从文件读入档案库");
        else set_msg(L"打开失败: 文件不存在或已损坏");
    }
    if (key_press('3')) {
        if (g_archive.count >= MAX_RECORD) { set_msg(L"档案库已满, 请先删除或物理删除"); return; }
        g_logMode = M_ADD; g_inputOn = 1; g_inputLen = 0; g_input[0] = 0;
    }
    if (key_press('4')) {
        g_logMode = M_QUERY; g_inputOn = 1; g_inputLen = 0; g_input[0] = 0;
    }
    if (key_press('5')) {
        if (g_archive.count == 0) { set_msg(L"没有可修改的记录"); return; }
        g_logMode = M_MODIFY; g_inputOn = 1; g_inputLen = 0; g_input[0] = 0;
    }
    if (key_press('6')) {
        if (arc_del_logic(g_logCursor)) set_msg(L"已逻辑删除 (按 7 可恢复)");
        else set_msg(L"该记录已是删除状态");
    }
    if (key_press('7')) {
        if (arc_restore(g_logCursor)) set_msg(L"已恢复该记录");
        else set_msg(L"该记录本来就是有效的");
    }
    if (key_press('8')) {
        if (g_archive.count == 0) { set_msg(L"没有可删除的记录"); return; }
        g_logMode = M_CONFIRM;
    }
    if (key_press('9')) g_state = S_STATS;
    if (key_press('0')) g_state = S_RANK;
}
