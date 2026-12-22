/* prj1: source file "prj1500.cpp"
   contains room_setup(), room_load(), room_path_len()
   房间数据与"房间连通图"(邻接矩阵 + 广度优先搜索求最短通关路线)。
   数据结构落点: 邻接表/邻接矩阵 + BFS 队列。
*/
#include "prj1a.h"
#include "prj1b.h"

#define ROOM_BAND 0

/* 房间图: adj[i][j] = 1 表示 i 与 j 直接连通 */
static int adj[ROOM_MAX][ROOM_MAX];

static void add_platform(Room* r, float x, float y, float w, float h, int oneway, int kind)
{
    Platform* p;
    if (r->plCount >= MAX_PLATFORM) return;
    p = &r->pl[r->plCount++];
    p->x = x; p->y = y; p->w = w; p->h = h;
    p->oneway = oneway;
    p->kind = kind;
}

static void add_enemy(Room* r, int type, float x, float y)
{
    if (r->enCount >= MAX_ENEMY) return;
    r->en[r->enCount].type = type;
    r->en[r->enCount].x = x;
    r->en[r->enCount].y = y;
    r->enCount++;
}

void room_setup(void)
{
    int i, j;
    Room* r;

    memset(g_rooms, 0, sizeof(g_rooms));
    memset(adj, 0, sizeof(adj));

    /* 关卡设计约束(与物理常数对齐):
       跳跃最高约 123px, 所以台阶抬升一档不超过 95px;
       跑跳水平距离约 244px, 冲刺再加 148px, 所以断口不超过 240px。 */

    /* ---------------- 房间 0: 遗忘之城 · 外墙 ---------------- */
    r = &g_rooms[0];
    strcpy(r->name, "遗忘之城 · 外墙");
    strcpy(r->sub, "曾经繁华的古城, 如今只剩下残垣断壁。");
    r->width = 2560; r->height = 720;
    r->skyTop = 0x00101838u; r->skyBot = 0x002A2C5Cu;
    r->spawnX = 200; r->spawnY = 648;
    r->exitX = 2470; r->next = 1;
    add_platform(r, -40, 650, 960, 70, 0, 0);      /* 地面 1 */
    add_platform(r, 1030, 650, 790, 70, 0, 0);     /* 地面 2 (断口 70px) */
    add_platform(r, 1950, 650, 660, 70, 0, 0);     /* 地面 3 (断口 120px) */
    add_platform(r, 560, 560, 200, 24, 0, 0);      /* 台 A: 抬升 90 */
    add_platform(r, 740, 468, 130, 16, 1, 2);      /* 台 B: 单向, 再抬 92 (别悬在坑口上方) */
    add_platform(r, 1240, 545, 200, 24, 0, 0);     /* 台 C: 抬升 105 */
    add_platform(r, 1560, 452, 190, 24, 0, 1);     /* 台 D: 抬升 93 */
    add_platform(r, 2080, 545, 220, 24, 0, 0);     /* 台 E */
    add_platform(r, 2350, 468, 150, 16, 1, 2);     /* 台 F */
    /* 第一关(教学): 地面巡逻兵 + 高台射手(远程教学) + 钟仆 */
    add_enemy(r, E_WRAITH, 760, 646);
    add_enemy(r, E_ARCHER, 660, 560);              /* 站在 (560,560) 的台子上 */
    add_enemy(r, E_SERVANT, 1500, 646);

    /* ---------------- 房间 1: 月光回廊 ---------------- */
    r = &g_rooms[1];
    strcpy(r->name, "月光回廊");
    strcpy(r->sub, "钟声从长廊尽头传来, 一声比一声近。");
    r->width = 2880; r->height = 720;
    r->skyTop = 0x00141A3Cu; r->skyBot = 0x00322A5Au;
    r->spawnX = 120; r->spawnY = 648;
    r->exitX = 2800; r->next = 2;
    add_platform(r, -40, 650, 840, 70, 0, 0);      /* 地面 1 (到 800) */
    add_platform(r, 970, 650, 900, 70, 0, 0);      /* 地面 2 (断口 170px) */
    add_platform(r, 2040, 650, 880, 70, 0, 0);     /* 地面 3 (断口 170px) */
    add_platform(r, 700, 556, 150, 16, 1, 2);      /* 岸台 (单向: 从下往上能穿过去) */
    add_platform(r, 856, 558, 114, 16, 1, 2);      /* 断口中央的落脚点(右端正好搭到对岸) */
    add_platform(r, 1160, 468, 160, 16, 1, 2);     /* 再抬 92 */
    add_platform(r, 1360, 386, 170, 16, 1, 2);     /* 再抬 82 */
    add_platform(r, 1926, 558, 114, 16, 1, 2);     /* 第二处断口的落脚点(搭到对岸) */
    add_platform(r, 1430, 555, 180, 24, 0, 1);
    add_platform(r, 1700, 465, 190, 24, 0, 1);     /* 与 555 组成两级 */
    add_platform(r, 2180, 555, 190, 24, 0, 0);
    add_platform(r, 2450, 462, 200, 24, 0, 0);
    /* 第二关(综合): 爬行者贴地冲, 飞虫空中俯冲, 法师站高台放追踪球, 巡逻兵守中段 */
    add_enemy(r, E_CRAWLER, 520, 646);
    add_enemy(r, E_FLYER, 1180, 400);
    add_enemy(r, E_MAGICFLY, 1500, 460);              /* 空中远程: 悬在台子上方 */
    add_enemy(r, E_WRAITH, 1740, 646);

    /* ---------------- 房间 2: 钟楼之巅 (BOSS) ---------------- */
    r = &g_rooms[2];
    strcpy(r->name, "钟楼之巅");
    strcpy(r->sub, "守钟人在这里等了很多年。");
    r->width = 1600; r->height = 720;
    r->skyTop = 0x000E0A1Eu; r->skyBot = 0x00281A3Cu;
    r->spawnX = 160; r->spawnY = 648;
    r->exitX = -1; r->next = -1;
    r->hasBoss = 1;
    r->dark = 1;
    add_platform(r, -40, 650, 1680, 70, 0, 0);     /* 竞技场地面 */
    add_platform(r, 150, 560, 210, 24, 0, 1);      /* 左台阶 (抬 90) */
    add_platform(r, 1240, 560, 210, 24, 0, 1);     /* 右台阶 */
    add_platform(r, 640, 470, 300, 24, 0, 1);      /* 中央高台 (从台阶再抬 90) */

    /* 房间图(邻接矩阵), 由 next 链自动生成双向边 */
    for (i = 0; i < ROOM_MAX; i++) {
        j = g_rooms[i].next;
        if (j >= 0 && j < ROOM_MAX) { adj[i][j] = 1; adj[j][i] = 1; }
    }
}

/* 广度优先搜索: 求两房间之间的最短通关路线长度(边数+1), 不可达返回 0 */
int room_path_len(int from, int to)
{
    int dist[ROOM_MAX];
    int queue[ROOM_MAX];
    int head = 0, tail = 0;
    int i;
    if (from < 0 || from >= ROOM_MAX || to < 0 || to >= ROOM_MAX) return 0;
    for (i = 0; i < ROOM_MAX; i++) dist[i] = -1;
    dist[from] = 0;
    queue[tail++] = from;
    while (head < tail) {
        int cur = queue[head++];
        if (cur == to) return dist[cur] + 1;
        for (i = 0; i < ROOM_MAX; i++)
            if (adj[cur][i] && dist[i] < 0) {
                dist[i] = dist[cur] + 1;
                queue[tail++] = i;
            }
    }
    return 0;
}

const char* room_node_name(int idx)
{
    if (idx < 0 || idx >= ROOM_MAX) return "";
    return g_rooms[idx].name;
}

const wchar_t* room_name_w(int idx)
{
    static const wchar_t* W[ROOM_MAX] = {
        L"遗忘之城 · 外墙", L"月光回廊", L"钟楼之巅"
    };
    if (idx < 0 || idx >= ROOM_MAX) return L"";
    return W[idx];
}

void room_load(int idx)
{
    int i;
    if (idx < 0 || idx >= ROOM_MAX) return;
    g_roomIndex = idx;
    g_room = &g_rooms[idx];
    enemy_clear();
    for (i = 0; i < g_room->enCount; i++) {
        int type = g_room->en[i].type;
        /* 自适应难度: 简单模式下第一个房间少放一只怪 */
        if (g_difficulty < 0 && idx == ROOM_BAND && i == 0) continue;
        enemy_spawn(type, g_room->en[i].x, g_room->en[i].y);
    }
    if (g_room->hasBoss) {
        boss_reset();
    } else {
        /* 离开 BOSS 关必须把 BOSS 本体彻底清掉: 只切房间不清它的话,
           那个 96x170 的判定框会留在场景里, 玩家在普通房间挥剑就会
           "凭空"弹出伤害数字(画面里根本没有怪) —— 上挑把判定框拉高之后更明显 */
        boss_clear();
    }
    fx_clear();
    cam_set(g_room->spawnX - SCR_W * 0.5f, 0);
}
