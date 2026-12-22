/* prj1: source file "prj1400.cpp"
   contains boss_reset(), boss_step(), boss_draw()
   BOSS「守钟人」三阶段有限状态机:
     IDLE -> (抽招) -> 冲撞 / 掷刃 / 冲击波 / 招牌技 -> RECOVER -> IDLE
   阶段按血量线切换(三段按 64% / 36% 切, 首尾两段等长, 中间稍短):
     P1 100~64%「守钟人」  冲撞 + 掷刃 + 地面预警柱
     P2 64~36%「堕化」     连撞×2 + 扇形掷刃 + 天降落雷 + 双向冲击波
     P3 36~0%「终焉」      连撞×3 + 巨钟降临过场 + 虚空风暴(弹跳球) + 旋涡弹幕
*/
#include "prj1a.h"
#include "prj1b.h"

#define PROJ_MAX 64
#define P_BLADE  BPROJ_BLADE
#define P_WAVE   BPROJ_WAVE
#define P_RITE   BPROJ_RITE
#define P_BOUNCE BPROJ_BOUNCE
#define P_PILLAR BPROJ_PILLAR
#define P_FALL   BPROJ_FALL
#define P_FISSURE BPROJ_FISSURE

/* 巨钟砸地时的余震时长与强度 */
#define QUAKE_TIME 1.5f
#define QUAKE_AMP  17.0f

typedef struct tagProj {
    int   active;
    int   type;
    float x, y, vx, vy;
    float life;
    float t;
    float r;
    int   dir;
    int   bounced;       /* 弹跳球已经弹过几次(>1 就消失) */
    float warn;          /* 预警时长(地面柱 / 落雷): 这段时间里只是"预告", 不伤人 */
} Proj;

static Proj proj[PROJ_MAX];
static float bossDieTimer = 0.0f;

static void proj_clear(void)
{
    memset(proj, 0, sizeof(proj));
    bossDieTimer = 0.0f;
}

static Proj* proj_new(void)
{
    int i;
    for (i = 0; i < PROJ_MAX; i++)
        if (!proj[i].active) return &proj[i];
    return NULL;
}

/* 弹幕生成器(实现在文件后面, 自检接口 boss_force_summon 要先用) */
static void spawn_blades(int n);
static void spawn_waves(void);
static void spawn_bounces(int n);
static void spawn_pillars(int n);
static void spawn_fissure(Boss* b, int dir);
static void spawn_waves3(void);
static void spawn_minions(Boss* b);
static int  boss_dmg(Boss* b);

void boss_reset(void)
{
    Boss* b = &g_boss;
    memset(b, 0, sizeof(Boss));
    b->x = 1240.0f;
    b->y = 650.0f;
    b->w = 96.0f;
    b->h = 170.0f;
    /* 三段血量 75 / 59 / 76(首尾两段等长, 中间略短),
       总共 210 点(上一版 132 的 1.6 倍, 最初版 72 的近 3 倍); 难度加成按比例放大。 */
    b->hpMax = 210 + 210 * g_bossHpBonus / 100;
    b->hpMark2 = b->hpMax * 64 / 100;      /* 剩 64% 时进二阶段 */
    b->hpMark3 = b->hpMax * 36 / 100;      /* 剩 36% 时进三阶段 */
    b->hp = b->hpMax;
    b->alive = 1;
    b->phase = 1;
    b->state = B_IDLE;
    b->timer = 1.2f;
    b->face = -1;
    b->lastAtk = -1;
    b->rage = 0;
    proj_clear();
}

int boss_alive(void) { return g_boss.alive; }

/* 离开 BOSS 关: 把 BOSS 本体和它的弹幕一起清干净。
   不这么做的话, 那个 96x170 的判定框会留在场景里, 玩家在普通房间挥剑就会
   凭空弹出伤害数字(画面上根本没有怪) —— 上挑把判定框拉高之后更明显。 */
void boss_clear(void)
{
    memset(&g_boss, 0, sizeof(Boss));
    proj_clear();
}

/* ---------- 自检接口 ---------- */
int boss_proj_count(void)
{
    int i, n = 0;
    for (i = 0; i < PROJ_MAX; i++) if (proj[i].active) n++;
    return n;
}

int boss_proj_type_count(int type)
{
    int i, n = 0;
    for (i = 0; i < PROJ_MAX; i++)
        if (proj[i].active && proj[i].type == type) n++;
    return n;
}

/* 场上已经弹过一次的弹跳球数量(自检里用来确认"真的弹回来了") */
int boss_proj_bounced(void)
{
    int i, n = 0;
    for (i = 0; i < PROJ_MAX; i++)
        if (proj[i].active && proj[i].type == P_BOUNCE && proj[i].bounced >= 1) n++;
    return n;
}

/* 自检用: 当前狂化状态下的冲撞伤害 */
int boss_contact_dmg(void) { return boss_dmg(&g_boss); }
float boss_quake(void) { return g_quake; }

/* 试玩 AI 用: 查询第 idx 个弹幕, 返回 1 表示这个位置是活的 */
int boss_proj_info(int idx, float* x, float* y, float* vx, float* vy,
                   float* warnLeft, int* type)
{
    Proj* q;
    if (idx < 0 || idx >= PROJ_MAX) return 0;
    q = &proj[idx];
    if (!q->active) return 0;
    if (x) *x = q->x;
    if (y) *y = q->y;
    if (vx) *vx = q->vx;
    if (vy) *vy = q->vy;
    if (warnLeft) *warnLeft = (q->warn > q->t) ? (q->warn - q->t) : 0.0f;
    if (type) *type = q->type;
    return 1;
}

/* 自检用: 立刻让 BOSS 放指定招式(不经过出招权重表), 返回 1 表示放出去了 */
int boss_force_summon(int kind)
{
    Boss* b = &g_boss;
    if (!b->alive) return 0;
    b->sumCount = 0;
    if (kind == BATK_PILLAR) {
        b->state = B_SUMMON; b->sumKind = BATK_PILLAR; b->timer = 1.30f;
        spawn_pillars(3);
        return 1;
    }
    if (kind == BATK_FALL) {
        b->state = B_SUMMON; b->sumKind = BATK_FALL; b->timer = 1.10f;
        return 1;
    }
    if (kind == BATK_SPIRAL) {
        b->state = B_SUMMON; b->sumKind = BATK_SPIRAL; b->timer = 1.55f;
        return 1;
    }
    if (kind == BATK_THROW)   { spawn_blades(4); return 1; }
    if (kind == BATK_WAVE)    { spawn_waves();   return 1; }
    if (kind == BATK_BOUNCE)  { spawn_bounces(3); return 1; }
    if (kind == BATK_FISSURE) {
        b->state = B_SUMMON; b->sumKind = BATK_FISSURE; b->timer = 1.20f;
        spawn_fissure(b, b->face);
        return 1;
    }
    if (kind == BATK_WAVE3) {
        b->state = B_SUMMON; b->sumKind = BATK_WAVE3; b->timer = 1.40f;
        spawn_waves3();
        return 1;
    }
    if (kind == BATK_MINION) {
        b->state = B_SUMMON; b->sumKind = BATK_MINION; b->timer = 0.90f;
        spawn_minions(b);
        return 1;
    }
    if (kind == BATK_PULL) {
        b->state = B_PULL; b->timer = 1.05f; b->pullT = 0.55f;
        return 1;
    }
    return 0;
}

/* ---------- 弹幕: 掷刃 ---------- */
static void spawn_blades(int n)
{
    int i;
    for (i = 0; i < n; i++) {
        Proj* p = proj_new();
        if (!p) return;
        p->active = 1;
        p->type = P_BLADE;
        p->x = g_boss.x;
        p->y = g_boss.y - g_boss.h * 0.55f;
        /* 扇形: 中间飞得直、两边散得开 */
        p->vx = (float)g_boss.face * (360.0f + i * 70.0f);
        p->vy = -300.0f + (float)i * 120.0f;
        p->life = 2.8f;
        p->t = 0.0f;
        p->r = 13.0f;
        p->dir = g_boss.face;
        p->warn = 0.0f;
        p->bounced = 0;
    }
}

/* ---------- 弹幕: 贴地冲击波 ---------- */
static void spawn_waves(void)
{
    int k;
    for (k = -1; k <= 1; k += 2) {
        Proj* p = proj_new();
        if (!p) continue;
        p->active = 1;
        p->type = P_WAVE;
        p->x = g_boss.x + (float)k * 40.0f;
        p->y = 650.0f;
        p->vx = (float)k * 560.0f;
        p->vy = 0.0f;
        p->life = 1.8f;
        p->t = 0.0f;
        p->r = 18.0f;
        p->dir = k;
        p->warn = 0.0f;
        p->bounced = 0;
    }
    set_msg(L"落地冲击波 —— 用冲刺无敌帧穿过");
}

/* ---------- 弹幕: 弹跳虚空球(落在砸地/台阶上会弹一次) ---------- */
static void spawn_bounces(int n)
{
    int i;
    for (i = 0; i < n; i++) {
        Proj* p = proj_new();
        float sp;
        if (!p) return;
        p->active = 1;
        p->type = P_BOUNCE;
        p->x = g_boss.x + (g_boss.x < g_player.x ? 30.0f : -30.0f);
        p->y = g_boss.y - g_boss.h * 0.45f;
        /* 朝玩家方向抛出, 落地后弹起来还能再打一次 */
        sp = (g_boss.phase >= 3) ? 300.0f : 250.0f;
        p->vx = (g_player.x > g_boss.x ? 1.0f : -1.0f) * (sp + (float)i * 40.0f);
        p->vy = -170.0f - (float)i * 30.0f;
        p->life = 4.0f;
        p->t = 0.0f;
        p->r = 15.0f;
        p->dir = (g_player.x > g_boss.x) ? 1 : -1;
        p->bounced = 0;
        p->warn = 0.0f;
    }
}

/* ---------- 弹幕: 地面预警柱(先亮 0.6 秒预警, 再炸开) ---------- */
static void spawn_pillars(int n)
{
    int i;
    for (i = 0; i < n; i++) {
        Proj* p = proj_new();
        float around;
        if (!p) return;
        p->active = 1;
        p->type = P_PILLAR;
        /* 第一根压在玩家脚下, 其余按偏移散开: 站着不动必吃, 走开就躲掉 */
        around = (i == 0) ? 0.0f : ((i == 1) ? -150.0f : 150.0f * (float)(i - 1));
        p->x = g_player.x + around;
        if (p->x < 70.0f) p->x = 70.0f;
        if (p->x > g_room->width - 70.0f) p->x = g_room->width - 70.0f;
        p->y = 650.0f;
        p->vx = 0.0f;
        p->vy = 0.0f;
        p->life = 1.05f;
        p->t = 0.0f;
        p->r = 34.0f;
        p->dir = 0;
        p->warn = 0.6f;
        p->bounced = 0;
    }
    set_msg(L"地面在开裂 —— 离开发光的柱子");
}

/* ---------- 弹幕: 天降落雷(从画面上方砸下, 地面有预警线) ---------- */
static void spawn_falls(int n)
{
    int i;
    for (i = 0; i < n; i++) {
        Proj* p = proj_new();
        float fx;
        if (!p) return;
        p->active = 1;
        p->type = P_FALL;
        /* 一半瞄着玩家当前站位, 一半按间隔铺开 */
        if (i % 2 == 0) fx = g_player.x + (rnd01() - 0.5f) * 60.0f;
        else            fx = g_boss.x + (float)(i / 2 - 1) * 190.0f + (rnd01() - 0.5f) * 40.0f;
        if (fx < 50.0f) fx = 50.0f;
        if (fx > g_room->width - 50.0f) fx = g_room->width - 50.0f;
        p->x = fx;
        p->y = -60.0f - (float)i * 26.0f;
        p->vx = 0.0f;
        p->vy = 620.0f + (float)i * 40.0f;
        p->life = 3.0f;
        p->t = 0.0f;
        p->r = 15.0f;
        p->dir = 0;
        p->warn = 0.0f;
        p->bounced = 0;
    }
    set_msg(L"落雷 —— 看地面预警线跑开");
}

/* ---------- 弹幕: 旋涡弹幕(双臂螺旋, 分 4 波旋转放出) ---------- */
static void spawn_spiral(Boss* b, int waveIdx)
{
    int i;
    for (i = 0; i < 6; i++) {
        Proj* p = proj_new();
        float a = (float)i * 1.0472f + (float)waveIdx * 0.42f + b->hoverT;
        if (!p) return;
        p->active = 1;
        p->type = P_RITE;
        p->x = b->x;
        p->y = b->y - b->h * 0.5f;
        p->vx = (float)cos((double)a) * 380.0f;
        p->vy = (float)sin((double)a) * 300.0f;
        p->life = 2.6f;
        p->t = 0.0f;
        p->r = 13.0f;
        p->dir = 0;
        p->warn = 0.0f;
        p->bounced = 0;
    }
}

/* 地裂: 从钟身脚下朝玩家方向, 沿着地面一路裂过去 ——
   每一下都比上一个晚 0.09 秒亮起来, 看起来就是"一道裂缝在追你"。
   dir = +1 朝右, -1 朝左。 */
static void spawn_fissure(Boss* b, int dir)
{
    int i, n = (b->phase >= 3) ? 5 : 4;
    float dist = fabsf(g_player.x - b->x) - 52.0f;
    float step;
    if (dist < 140.0f) dist = 140.0f;         /* 玩家贴脸: 就地裂一段 */
    if (dist > 900.0f) dist = 900.0f;
    step = dist / (float)n;
    for (i = 0; i < n; i++) {
        Proj* p = proj_new();
        if (!p) return;
        p->active = 1;
        p->type = P_FISSURE;
        p->x = b->x + (float)dir * (52.0f + step * (float)(i + 1));
        p->y = 650.0f;
        p->vx = 0.0f;
        p->vy = 0.0f;
        p->r = 26.0f;
        p->warn = 0.30f + i * 0.09f;      /* 依次亮起: 看起来就是一道裂缝在追人 */
        p->t = 0.0f;
        p->life = p->warn + 0.55f;
        p->dir = dir;
        p->bounced = 0;
        if (p->x < 40.0f || p->x > g_room->width - 40.0f) { p->active = 0; }
    }
}

/* 三重冲击波: 两侧各三道, 间隔 0.22 秒, 只能连着跳两下再冲刺 */
static void spawn_waves3(void)
{
    int i, k;
    for (k = 0; k < 3; k++) {
        for (i = 0; i < 2; i++) {
            Proj* p = proj_new();
            if (!p) return;
            p->active = 1;
            p->type = P_WAVE;
            p->x = g_boss.x;
            p->y = 650.0f - 26.0f;
            p->vx = (i == 0) ? 470.0f + k * 40.0f : -470.0f - k * 40.0f;
            p->vy = 0.0f;
            p->r = 34.0f;
            p->warn = (float)k * 0.22f;    /* 前 0.44 秒是"还没起来"的预警 */
            p->t = 0.0f;
            p->life = 0.22f * 3.0f + 3.2f;
            p->dir = (i == 0) ? 1 : -1;
            p->bounced = 0;
        }
    }
}

/* 召唤: 从钟身两侧放出钟仆/飞虫, 场上最多同时 3 只, 免得堆成刷怪场 */
static void spawn_minions(Boss* b)
{
    int i, n = (b->phase >= 3) ? 2 : 1;
    if (enemy_count_alive() >= 3) return;
    for (i = 0; i < n; i++) {
        float mx = b->x - 120.0f - i * 90.0f;
        if (mx < 60.0f) mx = 60.0f;
        if (b->phase >= 3 && i == 1) enemy_spawn(E_FLYER, b->x - 210.0f, 470.0f);
        else                         enemy_spawn(E_SERVANT, mx, 650.0f);
    }
    fx_burst(b->x - 100.0f, 600.0f, 18, 0x00C080FFu, 220.0f);
}

/* 阶段切换的过场: 擦掉场上弹幕, 打断当前动作, 1.5 秒内双方都不能伤害对方 */
static void start_transition(Boss* b)
{
    int i;
    b->state = B_TRANS;
    b->timer = 1.5f;
    b->vx = 0.0f;
    b->flash = 1.0f;
    b->invuln = 1;                 /* 变身期间打不动 BOSS */
    for (i = 0; i < PROJ_MAX; i++) proj[i].active = 0;
    fx_burst(b->x, b->y - b->h * 0.5f, 40, 0x00C080FFu, 380.0f);
    fx_ring_burst(b->x, b->y - b->h * 0.5f, 16, 0x00E8D8FFu);
    fx_shake(14.0f);
    fx_hitstop(0.12f);
    if (b->phase == 2) set_msg(L"守钟人 · 堕化 —— 完全黑暗化");
    else               set_msg(L"守钟人 · 终焉 —— 虚空之神");
}

/* 慢进慢出 0~1 */
static float ease01(float k)
{
    if (k < 0.0f) k = 0.0f;
    if (k > 1.0f) k = 1.0f;
    return k * k * (3.0f - 2.0f * k);
}

/* ---------- 出招节奏与伤害 ---------- */
/* 两次出招之间的空档: 阶段越高越短; 狂化再乘 0.72, 变成"几乎不给喘息" */
static float boss_idle_gap(Boss* b)
{
    float g = (b->phase == 1) ? 0.85f : ((b->phase == 2) ? 0.55f : 0.34f);
    if (b->rage) g *= 0.80f;
    return g;
}

/* BOSS 贴身冲撞扣几格血: 平时 1 格, 狂化后 2 格(弹幕始终 1 格, 狂化靠密度压制) */
static int boss_dmg(Boss* b)
{
    return (b->rage) ? 2 : 1;
}

/* ---------- 出招选择: 每个阶段一套权重表 ----------
   用"上一招不重复"的规则压住连续同招, 再把权重表写开, 玩家能慢慢摸清
   "这一阶段他会干什么", 但又不是每一次都一模一样。
   狂化(rage)时: 冲撞权重降、大招权重升 —— 越到后面越不给喘息。 */
static int boss_pick(Boss* b)
{
    /*        DASH THROW WAVE PILLAR FALL SPIRAL BOUNCE FISSURE PULL WAVE3 MINION */
    static const int w1[BATK_MAX] = { 44, 20,  0,  26,   0,   0,     0,    0,      10,   0,     0 };
    static const int w2[BATK_MAX] = { 26, 16, 13,   6,  20,   0,     0,    9,      14,   8,     8 };
    static const int w3[BATK_MAX] = { 20,  8, 14,   0,  13,  22,     8,    7,       8,  10,     6 };
    const int* w = (b->phase == 1) ? w1 : ((b->phase == 2) ? w2 : w3);
    int total = 0, k, pick;

    for (k = 0; k < BATK_MAX; k++) {
        if (k == b->lastAtk) continue;         /* 不连着放同一招 */
        total += w[k];
    }
    if (total <= 0) return BATK_DASH;
    pick = (int)(rnd01() * (float)total);
    for (k = 0; k < BATK_MAX; k++) {
        if (k == b->lastAtk) continue;
        if (pick < w[k]) return k;
        pick -= w[k];
    }
    return BATK_DASH;
}

/* 招牌技在场上持续放: 落雷分两批、旋涡分批、地裂一路裂过去 */
static void boss_summon_tick(Boss* b, float e)
{
    if (b->sumKind == BATK_FALL) {
        if (b->sumCount == 0 && e >= 0.05f) { spawn_falls(4); b->sumCount = 1; }
        else if (b->sumCount == 1 && e >= 0.55f) { spawn_falls(4); b->sumCount = 2; }
    } else if (b->sumKind == BATK_SPIRAL) {
        int want = (int)(e / 0.26f) + 1;
        int cap = (b->phase >= 3) ? 5 : 3;
        if (want > cap) want = cap;
        while (b->sumCount < want) {
            spawn_spiral(b, b->sumCount);
            b->sumCount++;
        }
    } else if (b->sumKind == BATK_FISSURE) {
        /* 地裂: 0.35s 后再补一波, 方向反过来 —— 前后夹击, 逼玩家跳起来换位 */
        if (b->sumCount == 0 && e >= 0.38f) { spawn_fissure(b, -b->face); b->sumCount = 1; }
    }
}

/* 巨钟降临(进第三阶段的专属过场):
   一口巨钟从画面上方缓缓降到场地中央, BOSS 飞起到钟的上方,
   再缓缓下降, 与钟接触的一瞬间触发变身过场(B_TRANS)。
   整段里 BOSS 无敌、不出招, 玩家的攻击也打不出伤害。 */
static void start_bell(Boss* b)
{
    int i;
    b->phase = 3;
    b->state = B_BELL;
    b->timer = 2.7f;               /* 1.4s 钟降 + 1.1s BOSS 降 + 0.2s 接触停 */
    b->invuln = 1;
    b->vx = 0.0f;
    b->bellX = g_room->width * 0.5f;
    b->bellY = -BELL_H;            /* 钟心从场外高处开始 */
    b->bellFade = 0.0f;
    b->riteWave = 0;
    b->dashCount = 0;              /* 借用做"接触特效已放"标记 */
    b->flash = 0.0f;
    b->quakeT = 0.0f;
    for (i = 0; i < PROJ_MAX; i++) proj[i].active = 0;
    fx_shake(8.0f);
    set_msg(L"巨钟自天而降 —— 守钟人归位钟身");
}

/* 大招专用冲击波: 比常规落地波慢一点(460), 给跳跃留反应时间 */
static void spawn_rite_waves(Boss* b)
{
    int k;
    for (k = -1; k <= 1; k += 2) {
        Proj* p = proj_new();
        if (!p) continue;
        p->active = 1;
        p->type = P_WAVE;
        p->x = b->bellX + (float)k * 40.0f;
        p->y = 650.0f;
        p->vx = (float)k * 460.0f;
        p->vy = 0.0f;
        p->life = 1.8f;
        p->t = 0.0f;
        p->r = 18.0f;
        p->dir = k;
    }
}

/* 空中大招的一波: 16 枚虚空弹放射 + 两侧地面冲击波 + 3 枚弹跳球。
   此时 BOSS 无敌但玩家不无敌 —— 靠跳跃躲冲击波、靠挥剑格挡虚空弹、
   弹跳球落地还会再回来一次, 所以不能一直站在原地。
   狂化后放射数 +4、弹跳球 +2、冲击波变两道。 */
static void spawn_rite(Boss* b)
{
    int i, n = 16, nb = 3;
    if (b->rage) { n = 20; nb = 3; }
    for (i = 0; i < n; i++) {
        Proj* p = proj_new();
        float a = (float)i * (6.2832f / (float)n) + (float)b->riteWave * 0.20f;
        if (!p) break;
        p->active = 1;
        p->type = P_RITE;
        p->x = b->x;
        p->y = b->y - b->h * 0.5f;
        p->vx = (float)cos((double)a) * (450.0f + (float)b->riteWave * 40.0f);
        p->vy = (float)sin((double)a) * (450.0f + (float)b->riteWave * 40.0f);
        p->life = 2.4f;
        p->t = 0.0f;
        p->r = 14.0f;
        p->dir = 0;
        p->warn = 0.0f;
        p->bounced = 0;
    }
    spawn_rite_waves(b);
    if (b->rage) {
        Proj* p = proj_new();
        if (p) {                      /* 狂化: 再来一道更快的第二波 */
            p->active = 1; p->type = P_WAVE; p->x = b->bellX; p->y = 650.0f;
            p->vx = (b->x < 640.0f) ? 640.0f : -640.0f; p->vy = 0.0f;
            p->life = 1.8f; p->t = 0.0f; p->r = 18.0f; p->warn = 0.0f;
            p->bounced = 0; p->dir = (p->vx > 0.0f) ? 1 : -1;
        }
    }
    spawn_bounces(nb);
    fx_shake(9.0f);
    fx_ring_burst(b->x, b->y - b->h * 0.5f, 14, 0x00C8A0FFu);
}

void boss_step(float dt)
{
    Boss* b = &g_boss;
    Player* p = &g_player;
    int i;

    if (!b->alive) {
        bossDieTimer += dt;
        if (bossDieTimer > 1.4f && g_state == S_PLAY) game_finish(R_WIN);
        return;
    }
    if (b->hurt > 0.0f) b->hurt -= dt;
    if (b->glow > 0.0f) b->glow -= dt * 1.6f;
    if (b->contactCd > 0.0f) b->contactCd -= dt;
    if (b->flash > 0.0f) b->flash -= dt * 0.7f;
    if (b->bellFade > 0.0f) {
        b->bellFade += dt * 0.8f;          /* 落地后巨钟缓缓沉入地面 */
        if (b->bellFade >= 1.0f) b->bellFade = 1.0f;
    }
    b->hoverT += dt;

    /* 巨钟砸地之后的余震: 1.5 秒内持续把 g_quake 顶起来(幅度按剩余时间衰减),
       相机那边再把 g_quake 变成低频摇晃 —— 整个世界跟着钟一起震。 */
    if (b->quakeT > 0.0f) {
        float k;
        b->quakeT -= dt;
        if (b->quakeT < 0.0f) b->quakeT = 0.0f;
        k = b->quakeT / QUAKE_TIME;
        if (QUAKE_AMP * k > g_quake) g_quake = QUAKE_AMP * k;
        if (k > 0.55f && rnd01() < 0.25f)          /* 扬尘一直在往下掉 */
            fx_burst(b->bellX + (rnd01() - 0.5f) * BELL_H * 1.4f, 648.0f,
                     1, 0x00988060u, 120.0f);
    }

    /* 阶段: 按绝对血量线切(三段不等长 72/54/72), 不再用等分比例 */
    {
        int np = (b->hp > b->hpMark2) ? 1 : ((b->hp > b->hpMark3) ? 2 : 3);
        if (np > b->phase && b->state != B_TRANS &&
            b->state != B_BELL && b->state != B_RITE) {
            if (np == 3) start_bell(b);    /* 第三阶段走巨钟过场 */
            else { b->phase = np; start_transition(b); }
        }
    }

    /* 狂化: 三阶段血见底 —— 出手更快, 而且每一击两格血 */
    if (!b->rage && b->phase == 3 && b->hp > 0 && b->hp <= b->hpMax / 5 &&
        b->state != B_TRANS && b->state != B_BELL) {
        b->rage = 1;
        fx_shake(18.0f);
        fx_ring_burst(b->x, b->y - b->h * 0.5f, 24, 0x00FF8090u);
        fx_burst(b->x, b->y - b->h * 0.5f, 36, 0x00FF6080u, 420.0f);
        fx_hitstop(0.12f);
        set_msg(L"守钟人狂化了 —— 出手更快, 撞上就是两格血");
    }

    b->timer -= dt;
    switch (b->state) {
    case B_TRANS:
        /* 变身过场: 站定、不攻击、不可被选中 */
        b->vx *= 0.6f;
        if (rnd01() < 0.5f)
            fx_burst(b->x + (rnd01() - 0.5f) * b->w,
                     b->y - b->h * 0.5f + (rnd01() - 0.5f) * b->h,
                     2, 0x00B070FFu, 170.0f);
        if (b->timer <= 0.0f) {
            if (b->phase == 3) {
                /* 与巨钟融合完成: 升空开大招, 无敌但玩家不无敌 */
                b->state = B_RITE;
                b->timer = 4.6f;
                b->riteWave = 0;
                set_msg(L"虚空风暴 —— 钟鸣扫过全场, 跳起躲避!");
            } else {
                b->state = B_IDLE;
                b->timer = 0.9f;
                b->invuln = 0;
            }
        }
        break;
    case B_BELL: {
        /* 0~1.4s 巨钟降落; 0~1.1s BOSS 升起; 1.4~2.5s BOSS 缓缓落到钟顶;
           2.5s 接触爆发; 2.6s 切入变身过场 */
        float e = 2.7f - b->timer;
        float restY = 650.0f - BELL_H * 0.5f;      /* 钟心落定位置: 钟口贴地 */
        b->vx = 0.0f;
        b->bellY = -BELL_H + (restY + BELL_H) * ease01(e / 1.4f);
        b->x += (b->bellX - b->x) * dt * 3.0f;
        if (e < 1.1f)      b->y = 650.0f - 222.0f * ease01(e / 1.1f);
        else if (e < 1.4f) b->y = 428.0f;
        else if (e < 2.5f) b->y = 428.0f + 70.0f * ease01((e - 1.4f) / 1.1f);
        else               b->y = 498.0f;      /* 钟顶(吊环下沿), 脚踩实 */
        if (e >= 0.9f && rnd01() < 0.35f)
            fx_burst(b->x + (rnd01() - 0.5f) * b->w, b->y - b->h * 0.5f, 2, 0x00B070FFu, 150.0f);

        /* ---- 巨钟砸地: 整个世界震一下, 再余震一秒半 ---- */
        if (e >= 1.4f && b->quakeT <= 0.0f) {
            b->quakeT = QUAKE_TIME;        /* 开启余震(在下面持续抬高 g_quake) */
            g_quake = QUAKE_AMP;
            fx_shake(26.0f);               /* 高频抖动: 砸下去那一下的"冲击" */
            fx_hitstop(0.10f);
            fx_ring_burst(b->bellX, 650.0f, 26, 0x00D8C8A0u);      /* 地面冲击环 */
            fx_burst(b->bellX, 652.0f, 46, 0x00907850u, 460.0f);   /* 扬起的尘土 */
            fx_burst(b->bellX, 640.0f, 20, 0x00D8C8A0u, 300.0f);
            plat_shake_window(6.0f);       /* 窗口本身也抖一下, 冲击感更强 */
            set_msg(L"轰 —— 巨钟砸进地面");
        }
        if (e >= 2.5f && b->dashCount == 0) {
            b->dashCount = 1;
            b->flash = 1.0f;
            fx_ring_burst(b->x, b->y, 20, 0x00E8D8FFu);
            fx_burst(b->bellX, restY, 40, 0x00B080FFu, 420.0f);
            fx_shake(16.0f);
            g_quake = (g_quake > 9.0f) ? g_quake : 9.0f;
            fx_hitstop(0.15f);
        }
        if (e >= 2.6f) start_transition(b);
        break;
    }
    case B_RITE: {
        /* 空中大招 4.0s: 前 3.2s 悬空放三波远程, 最后 0.8s 落回地面 */
        float e = 4.0f - b->timer;
        b->vx = 0.0f;
        b->x += (b->bellX - b->x) * dt * 4.0f;
        if (e < 3.2f) b->y += (300.0f - b->y) * dt * 3.0f;
        else          b->y += (650.0f - b->y) * dt * 6.0f;
        if (b->riteWave < 3 && e > 0.4f + (float)b->riteWave * 1.0f) {
            spawn_rite(b);
            b->riteWave++;
        }
        if (b->timer <= 0.0f) {
            b->state = B_IDLE;
            b->timer = 1.0f;
            b->invuln = 0;             /* 落地: 解除无敌, 正常三阶段交战 */
            b->y = 650.0f;
            if (!b->rite2) b->bellFade = 0.001f;   /* 巨钟完成使命, 沉入地面淡出 */
            g_quake = (g_quake > 7.0f) ? g_quake : 7.0f;   /* 落地也震一下 */
            fx_shake(12.0f);
            fx_burst(650.0f, 652.0f, 24, 0x00888060u, 320.0f);
            set_msg(L"守钟人落地 —— 无敌解除, 终焉之战开始");
        }
        break;
    }
    case B_IDLE: {
        /* 悬浮: 三阶段起脚不落地, 轻微上下浮动 */
        if (b->phase == 3) {
            float hy = 650.0f - 30.0f - (float)sin((double)b->hoverT * 2.2) * 14.0f;
            b->y += (hy - b->y) * dt * 3.0f;
        }
        /* 三阶段掉到一半血: 钟鸣再起, 第二次空中大招(不等到死才放第二回) */
        if (b->phase == 3 && !b->rite2 && b->hp > 0 && b->hp <= b->hpMax * 3 / 10 &&
            b->state == B_IDLE) {
            b->rite2 = 1;
            b->state = B_RITE;
            b->timer = 3.4f;
            b->riteWave = 0;
            b->invuln = 1;
            b->flash = 1.0f;
            b->bellX = g_room->width * 0.5f;
            b->y = 470.0f;
            fx_shake(16.0f);
            fx_ring_burst(b->x, b->y, 22, 0x00C8B0FFu);
            fx_hitstop(0.10f);
            set_msg(L"钟鸣再起 —— 虚空风暴 · 第二响");
            break;
        }
        if (b->timer <= 0.0f) {
            int atk = boss_pick(b);
            b->lastAtk = atk;
            b->dashCount = 0;
            b->sumCount = 0;
            b->glow = 1.0f;
            if (atk == BATK_DASH) {
                b->state = B_WINDUP;
                b->timer = (b->phase == 3) ? 0.30f : 0.52f;
            } else if (atk == BATK_THROW) {
                b->state = B_THROW;
                b->timer = 0.62f;
                spawn_blades((b->phase >= 3) ? 5 : 3);
                set_msg(L"守钟人掷出了回旋刃");
            } else if (atk == BATK_WAVE) {
                b->state = B_WAVE;
                b->timer = 0.85f;
                spawn_waves();
            } else if (atk == BATK_WAVE3) {
                b->state = B_SUMMON;
                b->sumKind = BATK_WAVE3;
                b->timer = 1.40f;
                spawn_waves3();
                set_msg(L"三重冲击波 —— 连跳两下再冲刺");
            } else if (atk == BATK_PILLAR) {
                b->state = B_SUMMON;
                b->sumKind = BATK_PILLAR;
                b->timer = 1.20f;
                spawn_pillars((b->phase >= 2) ? 3 : 2);
                set_msg(L"地面在开裂 —— 离开发光的柱子");
            } else if (atk == BATK_FALL) {
                b->state = B_SUMMON;
                b->sumKind = BATK_FALL;
                b->timer = 1.10f;
                set_msg(L"落雷 —— 看地面预警线跑开");
            } else if (atk == BATK_FISSURE) {
                b->state = B_SUMMON;
                b->sumKind = BATK_FISSURE;
                b->timer = 1.20f;
                spawn_fissure(b, b->face);
                set_msg(L"地裂 —— 裂缝追着你跑, 跳过去");
            } else if (atk == BATK_PULL) {
                b->state = B_PULL;
                b->timer = 1.05f;
                b->pullT = 0.55f;
                set_msg(L"虚空引力 —— 它在把你往钟身上拽");
            } else if (atk == BATK_MINION) {
                b->state = B_SUMMON;
                b->sumKind = BATK_MINION;
                b->timer = 0.90f;
                spawn_minions(b);
                set_msg(L"守钟人唤来了钟仆");
            } else {
                b->state = B_SUMMON;
                b->sumKind = BATK_SPIRAL;
                b->timer = 1.55f;
                set_msg(L"旋涡弹幕 —— 顺着缝钻");
            }
        } else {
            b->face = (p->x < b->x) ? -1 : 1;
            b->vx = (float)b->face * (34.0f + b->phase * 10.0f);
        }
        break;
    }
    case B_WINDUP:
        b->vx *= 0.85f;
        b->face = (p->x < b->x) ? -1 : 1;
        if (b->timer <= 0.0f) {
            b->state = B_DASH;
            b->timer = 0.30f;
            b->vx = (float)b->face * (900.0f + b->phase * 90.0f);
            fx_shake(5.0f);
        }
        break;
    case B_DASH:
        if (b->timer <= 0.0f) {
            b->state = B_RECOVER;
            b->timer = 0.42f;
            b->vx *= 0.1f;
            b->dashCount++;
        }
        break;
    case B_RECOVER:
        b->vx *= 0.80f;
        if (b->timer <= 0.0f) {
            if (b->phase == 3 && b->dashCount < 5) {
                b->state = B_WINDUP;
                b->timer = 0.24f;
                b->glow = 1.0f;
            } else if (b->phase == 3) {
                b->state = B_WAVE;
                b->timer = 0.85f;
                spawn_waves();
                b->lastAtk = BATK_WAVE;
            } else if (b->phase == 2 && b->dashCount < 3) {
                /* 堕化: 冲撞接第二段, 二阶段不再是"撞一下就站住" */
                b->state = B_WINDUP;
                b->timer = 0.30f;
                b->glow = 1.0f;
            } else if (b->phase == 2 && rnd01() < 0.45f) {
                b->state = B_THROW;
                b->timer = 0.62f;
                spawn_blades(5);
                b->lastAtk = BATK_THROW;
            } else {
                b->state = B_IDLE;
                b->timer = boss_idle_gap(b);
            }
        }
        break;
    case B_THROW:
        b->vx *= 0.85f;
        if (b->timer <= 0.0f) { b->state = B_IDLE; b->timer = boss_idle_gap(b); }
        break;
    case B_WAVE:
        b->vx *= 0.85f;
        if (b->timer <= 0.0f) { b->state = B_IDLE; b->timer = boss_idle_gap(b); }
        break;
    case B_PULL: {
        /* 引力拉扯: 0.55 秒内把玩家往钟身方向吸, 然后一记冲撞重砸 */
        b->vx *= 0.86f;
        b->face = (p->x < b->x) ? -1 : 1;
        if (b->pullT > 0.0f) {
            float dirx = (b->x > p->x) ? 1.0f : -1.0f;
            p->vx += dirx * 1500.0f * dt;
            if (p->vx > 620.0f) p->vx = 620.0f;
            if (p->vx < -620.0f) p->vx = -620.0f;
            if (p->onGround) p->vx *= 0.92f;   /* 站着被拽也会滑过去 */
            b->pullT -= dt;
            if ((int)(b->timer * 20.0f) % 3 == 0) fx_burst(b->x, b->y - b->h * 0.4f, 1, 0x00A070FFu, 160.0f);
            if (b->pullT <= 0.0f) {
                /* 收尾: 顺着吸力方向撞过去 */
                b->state = B_DASH;
                b->timer = 0.34f;
                b->vx = (float)b->face * 1080.0f;
                b->dashCount = 99;              /* 这一撞之后不再接连刺 */
                fx_shake(8.0f);
            }
        }
        break;
    }
    case B_SUMMON: {
        float e = 0.0f;
        b->vx *= 0.86f;
        b->face = (p->x < b->x) ? -1 : 1;
        /* 各分支自己的时长(用于分批放弹) */
        if (b->sumKind == BATK_FALL)   e = 1.10f - b->timer;
        else if (b->sumKind == BATK_SPIRAL) e = 1.55f - b->timer;
        else if (b->sumKind == BATK_FISSURE) e = 0.48f - b->timer;
        boss_summon_tick(b, e);
        if (b->timer <= 0.0f) {
            b->state = B_IDLE;
            b->timer = boss_idle_gap(b);
        }
        break;
    }
    }

    /* 位移与边界 */
    b->x += b->vx * dt;
    if (b->x < 120.0f) { b->x = 120.0f; b->vx = 0.0f; if (b->state == B_DASH) b->timer = 0.0f; }
    if (b->x > g_room->width - 120.0f) {
        b->x = g_room->width - 120.0f; b->vx = 0.0f;
        if (b->state == B_DASH) b->timer = 0.0f;
    }

    /* 身体接触伤害: 只在"冲撞(DASH)"时才有伤害, 且一轮冲撞链只吃一下
       (contactCd 0.9s 冷却) —— 三连撞不该把满血玩家直接抬走。
       守钟人站着、蓄力、后摇、扔刃、放冲击波的时候, 撞上去不掉血 ——
       玩家可以贴身贴脸打, 不必被一个站桩的躯干逼退。 */
    if (p->hp > 0 && b->contactCd <= 0.0f && b->state == B_DASH &&
        col_overlap(p->x - p->w * 0.5f, p->y - p->h, p->w, p->h,
                    b->x - b->w * 0.5f, b->y - b->h, b->w, b->h)) {
        player_hurt(boss_dmg(b), (p->x > b->x) ? 1 : -1);
        b->contactCd = 0.9f;
    }

    /* 投射物 */
    for (i = 0; i < PROJ_MAX; i++) {
        Proj* q = &proj[i];
        if (!q->active) continue;
        q->t += dt;
        q->life -= dt;
        if (q->type == P_BLADE) {
            /* 回旋: 0.55s 后反向加速飞回 boss */
            if (q->t > 0.55f) {
                float bx = b->x - q->x, by = (b->y - b->h * 0.5f) - q->y;
                float len = (float)sqrt((double)(bx * bx + by * by)) + 1.0f;
                q->vx += bx / len * 1600.0f * dt;
                q->vy += by / len * 1600.0f * dt;
                if (len < 60.0f) q->life = 0.0f;
            } else {
                q->vy += 300.0f * dt;
            }
            q->x += q->vx * dt;
            q->y += q->vy * dt;
        } else if (q->type == P_RITE) {
            /* 虚空弹: 直线放射, 略微下坠 */
            q->x += q->vx * dt;
            q->y += q->vy * dt;
            q->vy += 60.0f * dt;
            if (q->y > 660.0f) q->life = 0.0f;
        } else if (q->type == P_BOUNCE) {
            /* 弹跳虚空球: 受重力, 撞地/台阶弹一次, 第二次落地才消失 */
            float py = q->y;
            q->vy += 980.0f * dt;
            q->x += q->vx * dt;
            q->y += q->vy * dt;
            if (q->vy > 0.0f) {
                if (q->y >= 650.0f) {                    /* 地面 */
                    if (q->bounced >= 1) { q->life = 0.0f; }
                    else {
                        q->bounced++;
                        q->y = 650.0f;
                        q->vy = -430.0f;
                        q->vx *= 0.85f;
                        fx_burst(q->x, 650.0f, 8, 0x00C0A0FFu, 180.0f);
                        fx_ring_burst(q->x, 650.0f, 6, 0x00E0D8FFu);
                        fx_shake(3.0f);
                    }
                } else {
                    /* 台阶/钟柱的顶面: 从上方穿下来才算踩上 */
                    int k;
                    for (k = 0; k < g_room->plCount; k++) {
                        Platform* pf = &g_room->pl[k];
                        if (q->x < pf->x || q->x > pf->x + pf->w) continue;
                        if (py > pf->y || q->y < pf->y) continue;
                        if (q->bounced >= 1) { q->life = 0.0f; }
                        else {
                            q->bounced++;
                            q->y = pf->y;
                            q->vy = -430.0f;
                            q->vx *= 0.85f;
                            fx_burst(q->x, pf->y, 8, 0x00C0A0FFu, 180.0f);
                            fx_shake(3.0f);
                        }
                        break;
                    }
                }
            }
            if (q->y > 680.0f) q->life = 0.0f;
        } else if (q->type == P_FALL) {
            /* 落雷: 从天上砸下来, 触地炸开 */
            q->x += q->vx * dt;
            q->y += q->vy * dt;
            q->vy += 320.0f * dt;
            if (q->y >= 646.0f) {
                q->y = 646.0f;
                fx_burst(q->x, 646.0f, 14, 0x00D8C890u, 260.0f);
                fx_ring_burst(q->x, 646.0f, 10, 0x00F0E0B0u);
                fx_shake(4.0f);
                /* 落地后留一小段时间的余波判定(站在落点会吃伤害) */
                q->life = 0.0f;
                q->active = 0;
                continue;
            }
        } else if (q->type == P_PILLAR) {
            /* 地面预警柱: 前 0.6s 只有预警(不伤人), 之后炸开 0.45s */
            q->y = 650.0f;
            if (q->t >= q->warn && q->t - dt < q->warn) {
                fx_burst(q->x, 646.0f, 18, 0x00FFC060u, 300.0f);
                fx_ring_burst(q->x, 646.0f, 10, 0x00FFE0A0u);
                fx_shake(5.0f);
            }
        } else if (q->type == P_FISSURE) {
            /* 地裂: 沿地面依次炸开, 每一下都是一根矮一点的金色尖刺 */
            q->y = 650.0f;
            if (q->t >= q->warn && q->t - dt < q->warn) {
                fx_burst(q->x, 646.0f, 9, 0x00FFA050u, 220.0f);
                fx_ring_burst(q->x, 646.0f, 5, 0x00FFD8A0u);
                fx_shake(2.5f);
            }
        } else {
            q->x += q->vx * dt;
            q->y = 650.0f;
        }
        if (q->x < 0.0f || q->x > g_room->width) q->life = 0.0f;

        /* 预警阶段不挡也不伤人 */
        if (q->warn > 0.0f && q->t < q->warn) {
            if (q->life <= 0.0f) q->active = 0;
            continue;
        }

        /* 同样可以用剑格挡 BOSS 的回旋刃 / 冲击波 */
        if (q->life > 0.0f && player_is_swinging() && q->type != P_PILLAR && q->type != P_FISSURE) {
            float hx, hy, hw, hh2;
            player_attack_box(&hx, &hy, &hw, &hh2);
            if (col_overlap(q->x - q->r, q->y - (q->type == P_WAVE ? 34.0f : q->r), q->r * 2.0f,
                            (q->type == P_WAVE ? 34.0f : q->r * 2.0f), hx, hy, hw, hh2)) {
                g_parry++;
                p->soul = (p->soul < 9) ? p->soul + 1 : 9;
                fx_burst(q->x, q->y, 14, 0x00D8E8FFu, 240.0f);
                fx_ring_burst(q->x, q->y, 8, 0x00FFFFFFu);
                fx_hitstop(0.04f);
                fx_shake(5.0f);
                q->life = 0.0f;
                q->active = 0;
                continue;
            }
        }

        if (q->life > 0.0f && p->hp > 0) {
            float hh = (q->type == P_WAVE) ? 34.0f : q->r * 2.0f;
            if (q->type == P_PILLAR) hh = 170.0f;       /* 柱子很高, 跳过去也没用 */
            if (q->type == P_FISSURE) hh = 108.0f;      /* 地裂矮一截: 掐准时间能跳过去 */
            if (col_overlap(p->x - p->w * 0.5f, p->y - p->h, p->w, p->h,
                            q->x - q->r, q->y - hh, q->r * 2.0f, hh)) {
                player_hurt(1, (p->x > q->x) ? 1 : -1);   /* 弹幕固定 1 格, 狂化只加密度 */
                q->life = 0.0f;
            }
        }
        if (q->life <= 0.0f) q->active = 0;
    }

    /* 死亡 */
    if (b->hp <= 0 && b->alive) {
        b->alive = 0;
        b->state = B_DEAD;
        g_kills++;
        fx_burst(b->x, b->y - b->h * 0.5f, 60, 0x00E0B060u, 480.0f);
        fx_ring_burst(b->x, b->y - b->h * 0.5f, 24, 0x00FFE0B0u);
        fx_shake(22.0f);
        fx_hitstop(0.20f);
        g_fade = 0.0f;
        set_msg(L"守钟人倒下了 —— 钟楼安静下来");
    }
}

void boss_draw(void)
{
    Boss* b = &g_boss;
    float bx = b->x - cam_x();
    float by = b->y - cam_y();
    float t = g_time;
    float H = b->h;
    unsigned int aura;
    int i;

    if (!b->alive && bossDieTimer > 1.2f) return;

    aura = (b->phase == 1) ? 0x005070E0u : ((b->phase == 2) ? 0x009060D0u : 0x00D078E0u);

    gfx_glow(bx, by - H * 0.45f, H * 0.95f, aura, b->phase == 3 ? 95 : 60);
    if (b->state == B_WINDUP) {
        float k = 1.0f - b->glow;
        if (k < 0.0f) k = 0.0f;
        gfx_glow(bx, by - H * 0.55f, H * 0.35f + k * H * 0.55f, 0x00FFFFFFu, (int)(k * 130));
    }
    /* 引力拉扯: 从玩家身上往钟身方向收的几条紫色流线, 一眼就能看出"在被吸" */
    if (b->state == B_PULL && b->pullT > 0.0f) {
        float pxs = g_player.x - cam_x();
        float pys = g_player.y - cam_y() - g_player.h * 0.5f;
        float cy2 = by - H * 0.5f;
        for (i = 0; i < 6; i++) {
            float f = (float)i / 5.0f;
            float ox = (float)sin((double)(t * 9.0f + (float)i)) * 26.0f;
            float oy = (float)cos((double)(t * 7.0f + (float)i * 1.7f)) * 22.0f;
            float mx = (pxs + bx) * 0.5f + ox;
            float my = (pys + cy2) * 0.5f + oy - f * 26.0f;
            gfx_line(pxs + ox * 0.4f, pys + oy * 0.4f, mx, my, 2.0f, 0x00B080FFu, 120);
            gfx_line(mx, my, bx, cy2, 2.0f, 0x00D0B0FFu, 170);
            gfx_circle(mx, my, 2.5f, 0x00E8D8FFu, 200);
        }
        gfx_glow(bx, cy2, H * 0.55f, 0x00A070FFu, 110);
    }

    gfx_circle(bx, by + 2.0f, H * 0.32f, 0x00000000u, 120);

    /* 巨钟: 降临过场 / 融合变身 / 空中大招期间都在场; 落地后沉入地面淡出 */
    if (b->state == B_BELL || b->state == B_RITE ||
        (b->state == B_TRANS && b->phase == 3) || b->bellFade > 0.0f) {
        float sink = b->bellFade * b->bellFade * 90.0f;
        boss_draw_bell(b->bellX - cam_x(),
                       b->bellY - cam_y() + BELL_H * 0.5f + sink,
                       BELL_H, t, b->bellFade);
    }

    if (b->state == B_TRANS) {
        float k = 1.0f - b->timer / 1.5f;
        float ka;
        const wchar_t* nm;
        unsigned int tc;
        if (k < 0.0f) k = 0.0f;
        gfx_glow(bx, by - H * 0.45f, H * (0.6f + k * 0.7f), 0x00FFFFFFu, (int)(k * 90));
        gfx_ring(bx, by - H * 0.45f, H * (0.30f + k * 0.9f), H * (0.36f + k * 0.9f),
                 0x00D8C0FFu, (int)(200 * (1.0f - k * 0.4f)));
        gfx_ring(bx, by - H * 0.45f, H * (0.14f + k * 0.5f), H * (0.18f + k * 0.5f),
                 0x00FFFFFFu, (int)(160 * (1.0f - k * 0.6f)));
        for (i = 0; i < 6; i++) {
            float a = (float)i * 1.047f + t * 2.4f;
            gfx_line(bx + (float)cos((double)a) * H * 0.2f,
                     by - H * 0.45f + (float)sin((double)a) * H * 0.2f,
                     bx + (float)cos((double)a) * H * (0.4f + k * 0.5f),
                     by - H * 0.45f + (float)sin((double)a) * H * (0.4f + k * 0.5f),
                     3.0f, 0x00E0D0FFu, 150);
        }
        /* 变身瞬间的全屏白闪(b->flash 由 start_transition 置 1, 随时间衰减) */
        if (b->flash > 0.0f)
            gfx_rect_a(0.0f, 0.0f, (float)SCR_W, (float)SCR_H, 0x00E8D8FFu,
                       (int)(80.0f * b->flash));
        /* 阶段名大字: 先淡入后淡出, 让"变身"这一刻有仪式感 */
        ka = (k < 0.25f) ? k / 0.25f : ((k > 0.72f) ? (1.0f - k) / 0.28f : 1.0f);
        if (ka < 0.0f) ka = 0.0f;
        if (ka > 1.0f) ka = 1.0f;
        if (ka > 0.02f) {
            nm = (b->phase == 2) ? L"堕 化 · 完 全 黑 暗 化" : L"终 焉 · 虚 空 之 神";
            tc = mix_color(0x000A0812u, 0x00F0E4FFu, ka);
            gfx_text_c(SCR_W / 2, 150 + (int)((1.0f - ka) * 10.0f), nm, 34, tc, 1);
            gfx_rect_a((float)SCR_W * 0.5f - 220.0f * ka, 196.0f, 440.0f * ka, 1.5f, tc,
                       (int)(110.0f * ka));
        }
    }

    if (b->phase == 1)      boss_draw_phase1(bx, by, H, t);
    else if (b->phase == 2) boss_draw_phase2(bx, by, H, t);
    else                    boss_draw_phase3(bx, by, H, t);

    if (b->hurt > 0.0f)
        gfx_rect_a(bx - b->w * 0.5f, by - b->h, b->w, b->h, 0x00FFFFFFu, 60);

    /* 投射物 */
    for (i = 0; i < PROJ_MAX; i++) {
        Proj* q = &proj[i];
        float px, py;
        if (!q->active) continue;
        px = q->x - cam_x();
        py = q->y - cam_y();
        if (q->type == P_BLADE) {
            float ang = q->t * 16.0f;
            gfx_glow(px, py, 26.0f, 0x00C0A0FFu, 130);
            gfx_line(px - (float)cos((double)ang) * 15.0f, py - (float)sin((double)ang) * 15.0f,
                     px + (float)cos((double)ang) * 15.0f, py + (float)sin((double)ang) * 15.0f,
                     4.0f, 0x00E8E0FFu, 245);
            gfx_line(px - (float)cos((double)(ang + 1.57)) * 13.0f,
                     py - (float)sin((double)(ang + 1.57)) * 13.0f,
                     px + (float)cos((double)(ang + 1.57)) * 13.0f,
                     py + (float)sin((double)(ang + 1.57)) * 13.0f,
                     4.0f, 0x00E8E0FFu, 245);
        } else if (q->type == P_RITE) {
            /* 虚空弹: 紫光晕 + 白芯菱形 */
            gfx_glow(px, py, 24.0f, 0x00A070FFu, 140);
            gfx_diamond(px, py, 9.0f, 0x00E0D0FFu, 240);
            gfx_circle(px, py, 3.5f, 0x00FFFFFFu, 255);
        } else if (q->type == P_BOUNCE) {
            /* 弹跳虚空球: 青紫光球, 弹过一次之后更亮一点(提示"它又回来了") */
            int a2 = (q->bounced > 0) ? 210 : 150;
            gfx_glow(px, py, 30.0f, 0x00B070FFu, a2);
            gfx_circle(px, py, 13.0f, 0x009060E0u, 190);
            gfx_circle(px, py, 8.5f, 0x00D0B0FFu, 230);
            gfx_circle(px - 2.5f, py - 2.5f, 3.5f, 0x00FFFFFFu, 245);
        } else if (q->type == P_PILLAR) {
            /* 地面预警柱: 先是一条细线(预警), 之后炸成一根光柱 */
            float k;
            if (q->t < q->warn) {
                k = q->t / q->warn;
                /* 预警: 地上越来越亮的一圈光斑 + 一道细细的竖直光, 亮到"不敢站着" */
                gfx_ellipse(px, 650.0f, 30.0f + k * 18.0f, 8.0f + k * 5.0f, 0x00FFD890u,
                            (int)(80.0f + 130.0f * k));
                gfx_ellipse(px, 650.0f, 13.0f + k * 9.0f, 4.0f + k * 3.0f, 0x00FFF0C8u,
                            (int)(120.0f + 120.0f * k));
                gfx_rect_a(px - 2.0f - k * 5.0f, 470.0f, 4.0f + k * 10.0f, 180.0f,
                           0x00FFD080u, (int)(55.0f + 140.0f * k));
                gfx_rect_a(px - 1.0f, 500.0f, 2.0f, 150.0f, 0x00FFFFFFu,
                           (int)(40.0f + 150.0f * k));
            } else {
                float pp[10];
                float wd;
                k = 1.0f - q->life / (1.05f - q->warn);
                if (k < 0.0f) k = 0.0f;
                /* 炸开: 底宽顶窄的一道金色岩柱 + 中间的白芯, 顶端随时间塌下来 */
                wd = 34.0f - k * 10.0f;
                pp[0] = px - wd;          pp[1] = 650.0f;
                pp[2] = px - wd * 0.40f;  pp[3] = 650.0f - 150.0f - k * 55.0f;
                pp[4] = px;               pp[5] = 650.0f - 212.0f - k * 40.0f;
                pp[6] = px + wd * 0.40f;  pp[7] = 650.0f - 150.0f - k * 55.0f;
                pp[8] = px + wd;          pp[9] = 650.0f;
                gfx_poly(pp, 5, 0x00FFC064u, (int)(205.0f * (1.0f - k * 0.85f)));
                gfx_glow(px, 560.0f, 74.0f, 0x00FFA040u, (int)(130.0f * (1.0f - k)));
                gfx_rect_a(px - 7.0f, 452.0f, 14.0f, 198.0f, 0x00FFF4D8u,
                           (int)(225.0f * (1.0f - k * 0.9f)));
                gfx_ellipse(px, 650.0f, 34.0f + k * 44.0f, 9.0f + k * 9.0f, 0x00FFE8C0u,
                            (int)(200.0f * (1.0f - k)));
            }
        } else if (q->type == P_FISSURE) {
            /* 地裂: 一道沿着地面裂开的金色裂口, 亮起时从缝里窜出尖刺 */
            float k;
            if (q->t < q->warn) {
                float a = q->t / q->warn;
                gfx_ellipse(px, 650.0f, 18.0f + a * 10.0f, 5.0f + a * 3.0f, 0x00FFA860u,
                            (int)(70.0f + 110.0f * a));
                gfx_rect_a(px - 3.0f, 646.0f, 6.0f, 4.0f, 0x00FFE0B0u, (int)(90.0f + 140.0f * a));
            } else {
                float pp[8];
                k = (q->t - q->warn) / (q->life - q->warn);
                if (k < 0.0f) k = 0.0f;
                if (k > 1.0f) k = 1.0f;
                /* 尖刺: 几根参差的三角, 越到后面越矮 */
                pp[0] = px - 20.0f; pp[1] = 650.0f;
                pp[2] = px - 6.0f;  pp[3] = 650.0f - (120.0f - k * 80.0f);
                pp[4] = px + 2.0f;  pp[5] = 650.0f;
                pp[6] = px + 12.0f; pp[7] = 650.0f - (74.0f - k * 50.0f);
                gfx_poly(pp, 4, 0x00FFB060u, (int)(210.0f * (1.0f - k * 0.8f)));
                pp[0] = px + 6.0f;  pp[1] = 650.0f;
                pp[2] = px + 16.0f; pp[3] = 650.0f - (96.0f - k * 66.0f);
                pp[4] = px + 24.0f; pp[5] = 650.0f;
                pp[6] = px + 24.0f; pp[7] = 650.0f;
                gfx_poly(pp, 4, 0x00FFD08Cu, (int)(190.0f * (1.0f - k * 0.8f)));
                gfx_ellipse(px, 650.0f, 26.0f + k * 12.0f, 8.0f, 0x00FFD8A0u,
                            (int)(200.0f * (1.0f - k)));
                gfx_glow(px, 610.0f, 46.0f, 0x00FF9040u, (int)(120.0f * (1.0f - k)));
            }
        } else if (q->type == P_FALL) {
            /* 落雷: 地面预警线 + 下落的雷柱 */
            float k = 1.0f;
            gfx_rect_a(px - 5.0f, py, 10.0f, 650.0f - py, 0x00FFD060u, 60);
            gfx_rect_a(px - 2.0f, py, 4.0f, 650.0f - py, 0x00FFF0C0u, 120);
            gfx_ellipse(px, 650.0f, 26.0f, 7.0f, 0x00FFC870u, 150);
            gfx_glow(px, py, 34.0f, 0x00FFC060u, 170);
            gfx_diamond(px, py, 11.0f, 0x00FFF4D0u, 250);
            k = 0.0f; (void)k;
        } else {
            float k = q->life / 1.8f;
            gfx_glow(px, py - 20.0f, 40.0f, 0x00FFB060u, (int)(140 * k));
            gfx_rect(px - 5.0f, py - 44.0f, 10.0f, 44.0f, 0x00FFD090u);
            gfx_rect_a(px - 16.0f, py - 38.0f, 32.0f, 34.0f, 0x00FF8040u, 100);
        }
    }
}
