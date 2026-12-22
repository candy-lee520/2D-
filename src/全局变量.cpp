/* prj1: source file "prj1030.cpp"
   contains global data, data_init(), diff_compute()
   全局变量集中定义在这里(声明在 prj1a.h), 同时实现"数据驱动的自适应难度"。
*/
#include "prj1a.h"
#include "prj1b.h"

int    g_state = S_MENU;
int    g_running = 1;
float  g_time = 0.0f;
float  g_fade = 0.0f;
float  g_shake = 0.0f;
float  g_quake = 0.0f;
float  g_hitstop = 0.0f;
int    g_difficulty = 0;
int    g_bossHpBonus = 0;
int    g_extraHp = 0;
int    g_result = R_DEAD;
int    g_menuSel = 0;
int    g_pauseSel = 0;
int    g_logSel = 0;
int    g_logMode = 0;
int    g_logCursor = 0;
int    g_rankBy = 0;
char   g_input[32];
int    g_inputLen = 0;
int    g_inputOn = 0;
int    g_msgTimer = 0;
wchar_t g_msg[96];
Archive g_archive;
Room   g_rooms[ROOM_MAX];
Room*  g_room = NULL;
int    g_roomIndex = 0;
Player g_player;
int    g_deaths = 0;
int    g_kills = 0;
int    g_hitsDone = 0;
int    g_parry = 0;
int    g_hitsTaken = 0;
float  g_runTime = 0.0f;
int    g_runSeed = 0;
int    g_justStarted = 0;
char   g_playerName[24] = "LvRen";
int    g_storyOn = 1;
float  g_uiFade = 1.0f;          /* 启动时从黑幕淡入主菜单 */
int    g_uiLastState = S_MENU;
float  g_pauseT0 = -10.0f;
float  g_resultT0 = -10.0f;
int    g_transOn = 0;
int    g_transKind = TRANS_BLACK;
int    g_transAct = ACT_NONE;
float  g_transT = 0.0f;
int    g_dying = 0;
float  g_deathT = 0.0f;
float  g_bannerT = 0.0f;
int    g_bannerRoom = 0;

void data_init(void)
{
    memset(&g_archive, 0, sizeof(g_archive));
    strcpy(g_archive.path, "archive.dat");
    memset(&g_player, 0, sizeof(g_player));
    g_player.hpMax = 5;
    g_player.hp = 5;
    memset(&g_msg, 0, sizeof(g_msg));
    g_menuSel = 0;
}

/* 自适应难度: 统计历史档案, 反过来决定本局的关卡参数。
   这是本项目"管理功能反哺玩法"的核心, 也是答辩最有说服力的一点。 */
void diff_compute(void)
{
    float rate[ROOM_MAX];
    int   valid = 0;
    int   sumTime = 0;
    float avgTime;
    int   i;

    g_difficulty = 0;
    g_extraHp = 0;
    g_bossHpBonus = 0;

    for (i = 0; i < g_archive.count; i++)
        if (g_archive.rec[i].valid) {
            valid++;
            sumTime += g_archive.rec[i].time_s;
        }
    if (valid < 2) return;                    /* 样本太少不调参 */

    stat_room_rate(rate);
    avgTime = (float)sumTime / (float)valid;

    /* 注意: stat_room_rate 返回的是百分数(0~100), 阈值也要用百分数比较。
       (旧版把百分数和小数混在一起比, 规则二几乎必然误触发, 已修正) */
    /* 规则一: 第一房间通过率低于 40% —— 降低难度, 多给一格血, 少放一只怪 */
    if (rate[0] < 40.0f) {
        g_difficulty = -1;
        g_extraHp = 1;
    }
    /* 规则二: 三个房间全部高通过率且通关很快 —— 提升难度, BOSS 血量 +10% */
    if (rate[0] > 75.0f && rate[1] > 70.0f && rate[2] > 60.0f && avgTime < 150.0f) {
        g_difficulty = 1;
        g_bossHpBonus = 10;
    }
}
