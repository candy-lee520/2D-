/* prj1: source file "prj1200.cpp"
   contains player_new(), player_step(), player_draw()
   玩家模块: 移动 / 跳跃(可变跳) / 冲刺(无敌帧) / 三方向攻击 / 下劈弹跳 / 受击。
   手感三件套: 加速度、顿帧、震屏 —— 全部在命中时触发。
*/
#include "prj1a.h"
#include "prj1b.h"

Enemy g_enemies[MAX_ENEMY];
int   g_enemyCount = 0;
Boss  g_boss;

static int swingHit[MAX_ENEMY];      /* 本次挥砍已命中的敌人, 防止一刀多段 */
static int swingBossHit = 0;

void player_new(float x, float y)
{
    Player* p = &g_player;
    memset(p, 0, sizeof(Player));
    p->x = x; p->y = y;
    p->w = 32.0f; p->h = 58.0f;
    p->face = 1;
    p->hpMax = 5 + g_extraHp;
    if (p->hpMax > 8) p->hpMax = 8;
    p->hp = p->hpMax;
    p->onGround = 0;
    p->atkPhase = 0;
    p->airJump = 1;
    p->trailHead = 0;
    memset(swingHit, 0, sizeof(swingHit));
    swingBossHit = 0;
}

void player_hurt(int dmg, int dir)
{
    Player* p = &g_player;
    if (p->iframe > 0.0f || p->dashTimer > 0.0f) return;
    p->hp -= dmg;
    p->iframe = 1.0f;
    p->vx = (float)(-dir) * 300.0f;
    p->vy = -320.0f;
    p->onGround = 0;
    g_hitsTaken++;
    fx_burst(p->x, p->y - p->h * 0.5f, 14, 0x00E04A5Au, 260.0f);
    fx_shake(14.0f);
    fx_hitstop(0.07f);
    if (p->hp <= 0) {
        p->hp = 0;
        death_start();            /* 不立刻跳结算: 先播死亡演出(白闪+魂光+压暗) */
    }
}

/* 习得技能(由 prj1050.cpp 的场景互动调用) */
void skill_learn(int sk)
{
    g_player.skill |= sk;
    if (sk == SK_DJUMP) g_player.airJump = 1;
}

/* ============================================================
   四段连击: 每一段的前摇 / 命中窗 / 后摇 / 伤害 / 判定框 / 前冲
   都不一样。这是"一套完整攻击"的数据来源, 改手感只改这张表。
   ============================================================ */
typedef struct tagComboStep {
    float windup, active, recover;  /* 三个阶段的时长 */
    int   dmg;                      /* 伤害 */
    float w, h;                     /* 判定框宽高 */
    float ox;                       /* 判定框前移量 */
    float oy;                       /* 判定框高度(相对脚底, 负值向上) */
    float lunge;                    /* 命中瞬间的前冲速度 */
    float lungeT;                   /* 前冲持续时长(=突进位移) */
    float hitstop;                  /* 顿帧 */
    float shake;                    /* 震屏 */
    float knock;                    /* 击退倍率 */
} ComboStep;

static const ComboStep COMBO[5] = {    /* 第 5 行是蓄力斩, 不算在四段连击里 */
/*  前摇   命中   后摇   伤害  宽    高    前移  高度    前冲  前冲时 顿帧   震屏  击退 */
  { 0.05f, 0.08f, 0.10f,  3,  62.f, 80.f,  8.f, -1.32f, 310.f, 0.09f, 0.03f,  4.0f, 1.0f },  /* 一段: 横斩(位移 = 三段的一半) */
  { 0.04f, 0.08f, 0.11f,  3,  66.f, 76.f,  8.f, -1.28f,   0.f, 0.00f, 0.03f,  4.5f, 1.1f },  /* 二段: 反手(原地) */
  { 0.06f, 0.09f, 0.16f,  4,  74.f, 78.f, 10.f, -1.30f, 620.f, 0.09f, 0.05f,  6.0f, 1.4f },  /* 三段: 横劈突进 */
  { 0.10f, 0.10f, 0.26f,  6,  80.f, 96.f, 10.f, -1.46f,   0.f, 0.00f, 0.08f, 10.0f, 2.0f }   /* 四段: 终结重斩(原地) */
  ,{ 0.05f, 0.14f, 0.26f, 12, 150.f, 124.f, 18.f, -1.45f, 520.f, 0.14f, 0.10f, 14.0f, 2.6f }   /* 蓄力斩: 横扫一大片, 伤害是普通一段的 4 倍 */
};

#define COMBO_WINDOW 0.55f          /* 上一段结束后, 还允许接下一段的时间 */

/* 开始第 stage 段 */
static void start_swing(int stage)
{
    Player* p = &g_player;
    const ComboStep* s = &COMBO[stage];
    p->atkStage  = stage;
    p->comboStep = stage;
    p->atkPhase  = 1;
    p->atkTotal  = s->windup + s->active + s->recover;
    p->atkTimer  = p->atkTotal;
    p->comboTimer = 0.0f;
    p->atkDown   = 0;
    memset(swingHit, 0, sizeof(swingHit));
    swingBossHit = 0;
}

/* 攻击判定: 根据当前朝向/上下方向取一个矩形, 与敌人、BOSS 求交 */
void player_attack_box(float* hx, float* hy, float* hw, float* hh)
{
    Player* p = &g_player;
    if (p->atkUp) {
        /* 上挑: 一条竖着的窄框, 从脚踝一路罩到头顶上方 120px —— 地面小怪和半空中的都挑得到 */
        *hw = 64.0f; *hh = 116.0f;
        *hx = p->x - *hw * 0.5f + (float)p->face * 18.0f;
        *hy = p->y - 120.0f;
    } else if (p->atkDown) {
        /* 下劈: 判定框罩住"身体正下方 + 前下方"一大片。
           突进速度很快, 框偏前会从敌人头上掠过去, 所以中间偏前进 14px, 左右都罩住 */
        *hw = 78.0f; *hh = 54.0f;
        *hx = p->x - *hw * 0.5f + (float)p->face * 14.0f;
        *hy = p->y - 20.0f;
    } else {
        const ComboStep* s = &COMBO[p->atkStage];
        *hw = s->w; *hh = s->h;
        *hx = (p->face > 0) ? (p->x + s->ox) : (p->x - s->ox - *hw);
        *hy = p->y + p->h * s->oy;
    }
}

/* 目标是不是还在镜头里(留 40px 余量)。上挑的竖框很高, 不加这一条会出现
   "屏幕上啥也没有, 却弹出一个伤害数字" —— 打的是画面外/被建筑挡住的怪。 */
static int hit_on_screen(float x, float y)
{
    return (x > cam_x() - 40.0f && x < cam_x() + (float)SCR_W + 40.0f &&
            y > cam_y() - 60.0f && y < cam_y() + (float)SCR_H + 60.0f);
}

/* 线段与矩形是否相交(Liang-Barsky 裁剪)。
   比"采样几个点"可靠: 采样点稀疏时会漏掉"怪刚好处在平台顶面下几像素"这种情形。 */
static int seg_hits_rect(float x0, float y0, float x1, float y1,
                         float rx, float ry, float rw, float rh)
{
    float dx = x1 - x0, dy = y1 - y0;
    float p[4], q[4], t0 = 0.0f, t1 = 1.0f;
    int i;
    p[0] = -dx; q[0] = x0 - rx;
    p[1] =  dx; q[1] = rx + rw - x0;
    p[2] = -dy; q[2] = y0 - ry;
    p[3] =  dy; q[3] = ry + rh - y0;
    for (i = 0; i < 4; i++) {
        if (p[i] > -0.0001f && p[i] < 0.0001f) {
            if (q[i] < 0.0f) return 0;              /* 与该边平行且在矩形外 */
        } else {
            float t = q[i] / p[i];
            if (p[i] < 0.0f) {
                if (t > t1) return 0;
                if (t > t0) t0 = t;
            } else {
                if (t < t0) return 0;
                if (t < t1) t1 = t;
            }
        }
    }
    return (t0 <= t1) ? 1 : 0;
}

/* 剑刃到目标之间有没有被"厚"平台挡住。
   薄台阶(oneway 或厚度 < 24)不挡; 挡住就不出伤害 —— 这与"看得见才打得到"一致,
   也顺手修掉隔着地板挑人的问题。 */
static int hit_los_blocked(float x0, float y0, float x1, float y1)
{
    int i;
    for (i = 0; i < g_room->plCount; i++) {
        Platform* pl = &g_room->pl[i];
        if (pl->oneway) continue;
        if (pl->h < 24.0f) continue;
        if (seg_hits_rect(x0, y0, x1, y1, pl->x, pl->y, pl->w, pl->h)) return 1;
    }
    return 0;
}

static void do_attack_hits(void)
{
    Player* p = &g_player;
    float hx, hy, hw, hh;
    int i;
    int hitAny = 0;
    const ComboStep* s = &COMBO[p->atkStage];
    int dmg  = p->atkDown ? 3 : (p->atkUp ? UPPER_DMG : s->dmg);
    float kn = p->atkDown ? 1.0f : (p->atkUp ? 0.5f : s->knock);
    float hs = p->atkDown ? 0.03f : (p->atkUp ? 0.05f : s->hitstop);
    float sk = p->atkDown ? 4.0f : (p->atkUp ? 5.0f : s->shake);
    unsigned int dcol = (p->atkUp || (p->atkStage >= 2 && !p->atkDown)) ? 0x00FFE8A0u : 0x00F0E0B0u;

    player_attack_box(&hx, &hy, &hw, &hh);

    for (i = 0; i < g_enemyCount; i++) {
        Enemy* e = &g_enemies[i];
        if (!e->alive || swingHit[i]) continue;
        if (!col_overlap(hx, hy, hw, hh, e->x - e->w * 0.5f, e->y - e->h, e->w, e->h)) continue;
        /* 只打"看得见"的怪: 判定框再高, 也不该隔着地板把上一层平台的怪挑下来 */
        if (!hit_on_screen(e->x, e->y - e->h * 0.5f)) continue;
        if (hit_los_blocked(p->x, p->y - p->h * 0.55f, e->x, e->y - e->h * 0.5f)) continue;
        swingHit[i] = 1;
        e->hp -= dmg;
        e->hurt = 0.22f;
        if (p->atkUp) {
            /* 上挑: 把小怪挑到空中。击飞期间它不接管 AI、不出招、也没有接触伤害
               (那段逻辑在 enemy_step 里被 launchT 整段跳过), 落回原地才算结束 */
            float kdir = (e->x >= p->x) ? 1.0f : -1.0f;
            e->state   = 0;
            e->timer   = 0.0f;
            e->launchT = UPPER_LAUNCH_T;
            e->launchHomeY = e->y;      /* 落回被挑起时的高度, 不是出生点(飞虫不会瞬移回巢) */
            e->vy      = UPPER_LAUNCH;
            e->vx      = kdir * 150.0f;
            e->y      -= 2.0f;
            fx_ring_burst(e->x, e->y - e->h * 0.5f, 8, 0x00E8F0FFu);
            fx_burst(e->x, e->y - e->h * 0.4f, 12, 0x00D0E0FFu, 260.0f);
        } else {
            /* 击退: 沿"玩家指向敌人"的方向推开, 并给一段硬直, 让击退看得见。
               第四段的重斩推得最远 */
            float kdir = (e->x >= p->x) ? 1.0f : -1.0f;
            e->vx = kdir * 520.0f * kn;
            e->timer = 0.24f;
            e->x += kdir * 4.0f * kn;
        }
        g_hitsDone++;
        p->soul = (p->soul < 9) ? p->soul + 1 : 9;
        fx_damage(e->x, e->y - e->h - 6.0f, dmg, dcol);
        fx_burst(e->x, e->y - e->h * 0.5f, 8 + (int)(kn * 6.0f), 0x00C07AD0u, 200.0f + kn * 60.0f);
        fx_hitstop(hs);
        fx_shake(sk);
        hitAny = 1;
    }

    if (g_boss.alive && !swingBossHit && !g_boss.invuln && g_boss.state != B_TRANS) {
        Boss* b = &g_boss;
        if (col_overlap(hx, hy, hw, hh, b->x - b->w * 0.5f, b->y - b->h, b->w, b->h) &&
            hit_on_screen(b->x, b->y - b->h * 0.5f)) {
            swingBossHit = 1;
            b->hp -= dmg + 1;
            b->hurt = 0.18f;
            g_hitsDone++;
            p->soul = (p->soul < 9) ? p->soul + 1 : 9;
            fx_damage(b->x, b->y - b->h - 10.0f, dmg + 1, dcol);
            fx_burst(b->x, b->y - b->h * 0.6f, 16, 0x00E0B060u, 300.0f);
            fx_hitstop(hs + 0.01f);
            fx_shake(sk + 3.0f);
            hitAny = 1;
        }
    }

    /* 下劈命中: 结束突进, 向斜上方弹起并带一点前冲, 可以连踩 */
    if (hitAny && p->atkDown) {
        p->diveTimer = 0.0f;
        p->vy = POGO_V;
        p->vx = (float)p->face * 300.0f;
        p->dashCd = 0.0f;
        fx_ring_burst(p->x + (float)p->face * 18.0f, p->y + 10.0f, 10, 0x00FFFFFFu);
        fx_shake(5.0f);
    }
}

/* 是否正处在挥砍中(前摇 / 命中 / 后摇都算) —— 剑刃在场就能格挡 */
int player_is_swinging(void)
{
    return (g_player.atkPhase != 0 && g_player.hp > 0);
}

void player_step(float dt)
{
    Player* p = &g_player;
    float ax = 0.0f;
    int left, right, down, jl, jr, up;
    float target = 0.0f;

    if (p->hp <= 0) return;

    left   = key_down('A') || key_down(VK_LEFT);
    right  = key_down('D') || key_down(VK_RIGHT);
    down   = key_down('S') || key_down(VK_DOWN);
    jl     = key_down('J');
    jr     = key_press_game('J');
    up     = key_down('W');
    /* W 是给「上挑」用的: 单按 W 不做任何事, 但只要 0.16 秒内跟上 J 就算上挑。
       按住 W 再点 J、W 和 J 几乎同时、先点 W 再点 J, 三种按法都吃得下 */
    if (key_press_game('W')) p->upTap = UPPER_TAP;

    if (p->iframe > 0.0f) p->iframe -= dt;
    if (p->dashCd > 0.0f) p->dashCd -= dt;
    if (p->atkTimer > 0.0f) p->atkTimer -= dt;
    if (p->downTap > 0.0f) p->downTap -= dt;
    if (p->upTap > 0.0f) p->upTap -= dt;
    if (p->dropTimer > 0.0f) p->dropTimer -= dt;
    if (p->windFx > 0.0f) p->windFx -= dt;
    if (p->waveFx > 0.0f) p->waveFx -= dt;

    /* ---------- 下下穿平台: 站在薄平台上连按两下 S 就落下去 ---------- */
    if (key_press_game('S') || key_press_game(VK_DOWN)) {
        if (p->downTap > 0.0f && p->onGround && p->dropTimer <= 0.0f && col_on_thin(p)) {
            p->dropTimer = 0.20f;
            p->downTap = 0.0f;
            p->onGround = 0;
            p->vy = 40.0f;              /* 给一点向下的初速, 免得下一帧又被接住 */
            p->y += 4.0f;
        } else {
            p->downTap = 0.32f;
        }
    }

    /* ---------- 冲刺 ---------- */
    if (p->dashTimer > 0.0f) {
        p->dashTimer -= dt;
        p->vx = (float)p->face * DASH_SPEED;
        p->vy = 0.0f;
        p->trailX[p->trailHead] = p->x;
        p->trailY[p->trailHead] = p->y;
        p->trailHead = (p->trailHead + 1) % 8;
        if (rnd01() < 0.6f)
            fx_burst(p->x - p->face * 12.0f, p->y - p->h * 0.5f, 1, 0x0090A0E0u, 60.0f);
        if (p->dashTimer <= 0.0f) p->vx = (float)p->face * RUN_SPEED;   /* 冲刺结束回到跑速, 不要急刹 */
    } else if (p->diveTimer > 0.0f) {
        /* ---------- 下劈突进: 斜下方冲刺, 期间锁死速度 ---------- */
        p->diveTimer -= dt;
        p->vx = (float)p->face * DIVE_VX;
        p->vy = DIVE_VY;
        if (rnd01() < 0.8f)
            fx_burst(p->x + (float)p->face * 10.0f, p->y - p->h * 0.35f, 1, 0x0080B0FFu, 90.0f);
        p->trailX[p->trailHead] = p->x;
        p->trailY[p->trailHead] = p->y;
        p->trailHead = (p->trailHead + 1) % 8;
    } else {
        /* ---------- 水平移动 ---------- */
        if (left && !right)  { target = -RUN_SPEED; p->face = -1; }
        if (right && !left)  { target = RUN_SPEED;  p->face = 1; }
        if (p->charging) target *= 0.30f;          /* 蓄力时只能慢慢挪 */
        if (target != 0.0f) {
            if (p->vx * target < 0.0f) ax = (float)(target > 0 ? 1 : -1) * RUN_ACCEL * 1.8f;
            else                       ax = (float)(target > 0 ? 1 : -1) * RUN_ACCEL;
            p->vx += ax * dt;
            if (target > 0.0f && p->vx > RUN_SPEED)  p->vx = RUN_SPEED;
            if (target < 0.0f && p->vx < -RUN_SPEED) p->vx = -RUN_SPEED;
        } else {
            /* 松手减速: 地面摩擦大, 空中几乎保持惯性(横版动作手感的关键) */
            /* 出刀期间的水平摩擦按地面算 —— 否则空中的残余速度几乎不衰减, 同样一刀会滑出比地面远得多的一段 */
            float f = ((p->onGround || p->atkPhase != 0 || p->lungeTimer > 0.0f) ? 12.0f : 2.0f) * dt;
            if (f > 1.0f) f = 1.0f;
            p->vx -= p->vx * f;
            if (fabsf(p->vx) < 8.0f) p->vx = 0.0f;
        }
    }

    /* ---------- 跳跃: 可变跳 + 土狼时间 ---------- */
    if (p->onGround) p->coyote = 0.10f;
    else if (p->coyote > 0.0f) p->coyote -= dt;

    /* ---------- 二段跳(习得后): 离开地面(土狼时间已过)再按一次空格 ---------- */
    if (key_press_game(VK_SPACE) && (p->skill & SK_DJUMP) && !p->onGround && p->coyote <= 0.0f &&
        p->airJump > 0 && p->dashTimer <= 0.0f && p->diveTimer <= 0.0f) {
        p->airJump--;
        p->vy = JUMP_V * 0.92f;
        p->jumpHold = 1;
        p->jumpTimer = 0.0f;
        p->atkPhase = 0;                  /* 挂在半空出刀时也能接二段跳 */
        p->atkDown = 0;
        p->windFx = 0.35f;
        fx_ring_burst(p->x, p->y - 4.0f, 12, 0x00C8E0FFu);
    }

    /* 跳跃缓冲: 落地前 0.12 秒内按下的空格会在落地瞬间兑现, 不用卡帧按 */
    if (key_press_game(VK_SPACE)) p->jumpBuf = 0.12f;
    if (p->jumpBuf > 0.0f) p->jumpBuf -= dt;
    if (p->jumpBuf > 0.0f && p->dashTimer <= 0.0f && (p->onGround || p->coyote > 0.0f)) {
        p->jumpBuf = 0.0f;
        p->vy = JUMP_V;
        p->onGround = 0;
        p->coyote = 0.0f;
        p->jumpHold = 1;
        p->jumpTimer = 0.0f;
        fx_dust(p->x, p->y, 8);
    }
    if (p->jumpHold) {
        p->jumpTimer += dt;
        if (!key_down(VK_SPACE) && p->jumpTimer > 0.06f) {
            p->jumpHold = 0;
            if (p->vy < -180.0f) p->vy = -180.0f;     /* 松手即截断上升 */
        }
        if (p->jumpTimer > 0.22f) p->jumpHold = 0;
    }

    /* ---------- 冲刺触发(带 0.16 秒输入缓冲) ----------
       冷却结束前就按下也算数: 连着按 L 不会出现按了没反应的那一下 */
    if (key_press_game('L')) p->dashBuf = 0.16f;
    if (p->dashBuf > 0.0f) p->dashBuf -= dt;
    if (p->dashBuf > 0.0f && p->dashCd <= 0.0f && p->dashTimer <= 0.0f) {
        p->dashTimer = DASH_TIME;
        p->dashCd = DASH_CD;
        p->iframe = DASH_IFRAME;
        p->atkPhase = 0;
        p->dashBuf = 0.0f;
        fx_shake(1.5f);
    }
    /* ---------- 蓄力斩(习得后): 按住 K 蓄力, 松开释放 ----------
       蓄力期间不能普通攻击、只能慢慢挪; 冲刺会打断蓄力。
       蓄力不足 CHARGE_MIN 秒就松开 = 取消, 不斩。 */
    if ((p->skill & SK_CHARGE) && p->hp > 0) {
        if (p->charging) {
            if (p->dashTimer > 0.0f) {
                p->charging = 0;
                p->chargeT = 0.0f;
            } else if (key_down('K')) {
                if (p->atkPhase == 0) p->chargeT += dt;
            } else {
                int ready = (p->chargeT >= CHARGE_MIN);
                p->charging = 0;
                p->chargeT = 0.0f;
                if (ready) {
                    start_swing(4);
                    p->waveFx = 0.42f;
                    fx_ring_burst(p->x + (float)p->face * 26.0f, p->y - p->h * 0.6f, 16, 0x00C8B0FFu);
                    fx_shake(9.0f);
                }
            }
        } else if (key_down('K') && p->atkPhase == 0 && p->dashTimer <= 0.0f && p->diveTimer <= 0.0f) {
            p->charging = 1;
            p->chargeT = 0.0f;
        }
    }

    /* ---------- 四段连击 ----------
       1 段横斩 → 2 段反手 → 3 段上挑 → 4 段终结重斩。
       衔接规则: 后摇阶段可以直接取消接下一段; 一段打完 0.55 秒内再按也能接上,
       超时或者空挥就从头开始。下劈(S+J)独立于连段, 不算段数。 */
    if (jr && !p->charging && p->dashTimer <= 0.0f && p->diveTimer <= 0.0f &&
        (p->atkPhase == 0 || p->atkPhase == 3)) {

        if (up || p->upTap > 0.0f) {
            /* ---------- 上挑 (W + J) ----------
               独立于四段连击: 剑从下往上撩, 判定框是一条竖着的窄框, 命中把小怪挑到空中;
               自己也会往上蹿一小段(46px 左右), 接得上空中连段, 落地才算这一下结束。 */
            p->atkPhase  = 1;
            p->atkUp     = 1;
            p->atkDown   = 0;
            p->atkStage  = 0;
            p->atkTotal  = UPPER_WINDUP + UPPER_ACTIVE + UPPER_RECOVER;
            p->atkTimer  = p->atkTotal;
            p->comboTimer = 0.0f;
            p->comboStep  = 0;
            p->upTap      = 0.0f;
            memset(swingHit, 0, sizeof(swingHit));
            swingBossHit = 0;
            /* 向上的位移: 地面起手才抬升(空中已经用掉额度就不再抬, 防止一路踩着上挑升天);
               速度由 upRiseT 在 0.16 秒里平滑收到 0, 不是一下弹上去 */
            if (p->onGround || !p->upUsed) {
                p->upRiseT = UPPER_RISE;
                p->vy = UPPER_LIFT;
                p->onGround = 0;
                fx_dust(p->x, p->y, 4);
                fx_ring_burst(p->x, p->y, 6, 0x00FFE8B0u);
            }
            p->upUsed = 1;
            fx_burst(p->x + (float)p->face * 10.0f, p->y - 6.0f, 7, 0x00C8D8FFu, 180.0f);
        } else if (down && !p->onGround) {
            /* 下劈突进 */
            p->atkPhase = 1;
            p->atkDown  = 1;
            p->atkTotal = ATK_WINDUP + ATK_ACTIVE + ATK_RECOVER;
            p->atkTimer = p->atkTotal;
            p->comboTimer = 0.0f;
            memset(swingHit, 0, sizeof(swingHit));
            swingBossHit = 0;
            p->diveTimer = DIVE_TIME;
            p->vx = (float)p->face * DIVE_VX;
            p->vy = DIVE_VY;
            p->jumpHold = 0;
            p->onGround = 0;
            fx_burst(p->x + (float)p->face * 8.0f, p->y - 10.0f, 8, 0x00A0C8FFu, 160.0f);
            fx_shake(2.0f);
        } else {
            int next;
            int airNow = !p->onGround;
            if (airNow && p->airCombo == 2) {
                /* 空中只允许打一整套: 四段走完必须落地才能再出刀 */
            } else {
                if (p->atkPhase == 3 || p->comboTimer > 0.0f) next = (p->comboStep < 3) ? p->comboStep + 1 : 0;   /* 蓄力斩(4 号)打完回到第一段 */
                else                                          next = 0;
                start_swing(next);
                if (airNow) {
                    if (next == 3) p->airCombo = 2;        /* 打完第四段 = 这套用完了 */
                    else if (p->airCombo == 0) p->airCombo = 1;
                }
            }
        }
    }

    if (p->atkPhase != 0) {
        const ComboStep* s = &COMBO[p->atkStage];
        float passed = p->atkTotal - p->atkTimer;
        float wStart = p->atkDown ? ATK_WINDUP : (p->atkUp ? UPPER_WINDUP : s->windup);
        float wLen   = p->atkDown ? ATK_ACTIVE : (p->atkUp ? UPPER_ACTIVE : s->active);

        if (passed >= wStart && passed < wStart + wLen) {
            if (p->atkPhase == 1) {
                /* 刚进命中窗: 前冲一下, 同时打开连段窗口 */
                if (s->lunge > 0.0f && !p->atkUp) {   /* 位移为 0 的段 / 上挑: 不接管速度 */
                    p->lungeTimer = s->lungeT;
                    p->lungeVx = (float)p->face * s->lunge;
                }
                p->comboTimer = COMBO_WINDOW;
                if (!p->atkDown && !p->atkUp && p->atkStage == 3) fx_shake(6.0f);
            }
            p->atkPhase = 2;          /* 命中窗: 每帧检测, swingHit 保证一刀一段 */
            do_attack_hits();
        } else if (passed >= wStart + wLen) {
            p->atkPhase = 3;          /* 后摇 */
        }
        if (p->atkTimer <= 0.0f) { p->atkPhase = 0; p->atkDown = 0; p->atkUp = 0; }
    }

    /* 连段窗口倒计时: 只在没出刀的时候走 */
    if (p->atkPhase == 0 && p->comboTimer > 0.0f) {
        p->comboTimer -= dt;
        if (p->comboTimer <= 0.0f) { p->comboTimer = 0.0f; p->comboStep = 0; }
    }

    /* ---------- 回血: 消耗 5 点回响 ---------- */
    if (key_press_game('E') && p->soul >= 5 && p->hp < p->hpMax) {
        p->soul -= 5;
        p->hp++;
        fx_burst(p->x, p->y - p->h * 0.5f, 12, 0x00F0E0C0u, 120.0f);
    }

    /* ---------- 挥砍前冲: 命中窗前给一小段向前的速度 ---------- */
    if (p->lungeTimer > 0.0f) {
        p->lungeTimer -= dt;
        p->vx = p->lungeVx;
    }

    /* ---------- 重力与位移 ---------- */
    if (p->dashTimer <= 0.0f && p->diveTimer <= 0.0f) {
        if (p->upRiseT > 0.0f) {
            /* 上挑的上升段: 速度从 UPPER_LIFT 平滑收到 0, 不用重力硬拽,
               所以起手不是"啪一下被弹起来", 而是像被剑气带上去, 到顶自然往下掉 */
            p->upRiseT -= dt;
            if (p->upRiseT < 0.0f) p->upRiseT = 0.0f;
            p->vy = UPPER_LIFT * (p->upRiseT / UPPER_RISE);
        } else {
            p->vy += GRAVITY * dt;
            if (p->vy > 1500.0f) p->vy = 1500.0f;
            /* 空中出刀不掉落: 只掐住下坠, 上升照旧 —— 跳起后先升到顶, 在顶点挂住, 一套打完才落。
               上挑例外: 它要有一段"上去再回来"的弧线, 挂住会显得僵 */
            if (!p->onGround && p->atkPhase != 0 && !p->atkDown && !p->atkUp && p->vy > 0.0f)
                p->vy = 0.0f;
        }
    }
    p->onGround = col_move(p, p->vx * dt, p->vy * dt);
    if (p->onGround) {
        if (p->vy > 260.0f) fx_dust(p->x, p->y, 6);
        if (p->diveTimer > 0.0f) {          /* 突进撞地: 立刻停下 */
            p->diveTimer = 0.0f;
            fx_burst(p->x, p->y, 6, 0x00889098u, 120.0f);
        }
        p->vy = 0.0f;
        p->airCombo = 0;                    /* 落地: 空中连段额度恢复 */
        p->airJump = 1;                     /* 落地: 二段跳次数恢复 */
        p->upUsed = 0;                      /* 落地: 上挑的"抬升"额度恢复 */
        p->upRiseT = 0.0f;
    }

    /* 掉出房间底部 */
    if (p->y > 820.0f) {
        p->hp = 0;
        death_start();
    }
}

/* 主角「旅人」(按设定图): 白发 + 红围巾 + 深色长外套(红色内衬) + 白衬衫红领带 +
   腰带金扣 + 长刀。供游戏与主菜单共用。
   bx,by = 脚底中心(屏幕坐标), H = 身高, sway = 围巾和外套下摆的飘动量。
   朝向取 g_player.face: 围巾、外套下摆都往背后飘。 */
void hero_pose(float bx, float by, float H, float sway)
{
    float pk[40];
    float s = H * ((g_player.face < 0) ? -1.0f : 1.0f);    /* 带方向的水平比例: +s 朝面前 */
    float flut = sway;
    float br = (float)sin((double)(g_time * 2.1f)) * H * 0.004f;   /* 呼吸 */
    unsigned int coat   = 0x0018203Au;       /* 外套: 近黑的藏青(比背景亮一档, 不然糊在一起) */
    unsigned int coatHi = 0x00384878u;       /* 受光的边 */
    unsigned int coatDk = 0x000C1020u;       /* 阴影 */
    unsigned int rim    = 0x00607AAEu;       /* 月光打在轮廓上的边 */
    unsigned int red    = 0x00BC2A34u;       /* 围巾 / 内衬的红 */
    unsigned int redHi  = 0x00EE5C64u;
    unsigned int redDk  = 0x006C141Eu;
    unsigned int hairC  = 0x00FAF8FFu;
    unsigned int hairSh = 0x00C4C2D8u;
    unsigned int skin   = 0x00F0D8C0u;
    unsigned int skinSh = 0x00BE9880u;
    unsigned int shirt  = 0x00F2F0F6u;
    unsigned int gold   = 0x00D8AE58u;
    unsigned int boot   = 0x001A2238u;

    /* ---- 1. 围巾: 绕颈的一圈 + 一条向后飘的飘带(收着尖, 不拉成一块板) ---- */
    pk[0] = bx - s * 0.020f; pk[1] = by - H * 0.792f;
    pk[2] = bx - s * 0.150f + flut * 0.35f; pk[3] = by - H * 0.782f;
    pk[4] = bx - s * 0.268f + flut * 0.90f; pk[5] = by - H * 0.690f;
    pk[6] = bx - s * 0.330f + flut * 1.30f; pk[7] = by - H * 0.596f;
    pk[8] = bx - s * 0.300f + flut * 1.15f; pk[9] = by - H * 0.556f;
    pk[10] = bx - s * 0.262f + flut * 0.95f; pk[11] = by - H * 0.612f;
    pk[12] = bx - s * 0.196f + flut * 0.60f; pk[13] = by - H * 0.712f;
    pk[14] = bx - s * 0.060f; pk[15] = by - H * 0.742f;
    gfx_poly(pk, 8, redDk, 250);
    /* 飘带的亮面(比底面窄一圈, 形成厚度) */
    pk[0] = bx - s * 0.030f; pk[1] = by - H * 0.788f;
    pk[2] = bx - s * 0.152f + flut * 0.35f; pk[3] = by - H * 0.772f;
    pk[4] = bx - s * 0.256f + flut * 0.85f; pk[5] = by - H * 0.686f;
    pk[6] = bx - s * 0.300f + flut * 1.15f; pk[7] = by - H * 0.606f;
    pk[8] = bx - s * 0.266f + flut * 0.95f; pk[9] = by - H * 0.622f;
    pk[10] = bx - s * 0.176f + flut * 0.55f; pk[11] = by - H * 0.718f;
    gfx_poly(pk, 6, red, 252);
    gfx_line(bx - s * 0.070f, by - H * 0.780f, bx - s * 0.262f + flut * 1.05f, by - H * 0.620f, 1.1f, redHi, 210);
    /* 身前翻出来的那一段(短) */
    pk[0] = bx + s * 0.020f; pk[1] = by - H * 0.796f;
    pk[2] = bx + s * 0.112f; pk[3] = by - H * 0.766f;
    pk[4] = bx + s * 0.086f + flut * 0.25f; pk[5] = by - H * 0.664f;
    pk[6] = bx + s * 0.020f; pk[7] = by - H * 0.712f;
    gfx_poly(pk, 4, red, 250);

    /* ---- 2. 外套后摆: 破口锯齿 + 轮廓上的月光边 ---- */
    pk[0] = bx - s * 0.040f; pk[1] = by - H * 0.770f;
    pk[2] = bx - s * 0.196f + flut * 0.42f; pk[3] = by - H * 0.500f;
    pk[4] = bx - s * 0.284f + flut * 0.86f; pk[5] = by - H * 0.240f;
    pk[6] = bx - s * 0.222f + flut * 0.76f; pk[7] = by - H * 0.306f;
    pk[8] = bx - s * 0.176f + flut * 0.62f; pk[9] = by - H * 0.150f;
    pk[10] = bx - s * 0.100f + flut * 0.38f; pk[11] = by - H * 0.214f;
    pk[12] = bx - s * 0.020f; pk[13] = by - H * 0.360f;
    gfx_poly(pk, 7, coat, 255);
    /* 下摆内侧露出的红衬: 只留一道细边, 不要整块 */
    gfx_line(bx - s * 0.282f + flut * 0.86f, by - H * 0.244f,
             bx - s * 0.178f + flut * 0.62f, by - H * 0.154f, 2.4f, red, 230);
    gfx_line(bx - s * 0.178f + flut * 0.62f, by - H * 0.154f,
             bx - s * 0.104f + flut * 0.38f, by - H * 0.218f, 2.2f, red, 210);
    /* 外沿的月光边(设定图里后背那一线冷光) */
    gfx_line(bx - s * 0.044f, by - H * 0.766f, bx - s * 0.284f + flut * 0.86f, by - H * 0.242f, 1.3f, rim, 150);

    /* ---- 3. 腿 + 靴(先画, 藏在外套后面) ---- */
    if (g_player.onGround) {
        float ph = (float)sin((double)(g_time * 13.0f)) * (fabsf(g_player.vx) > 20.0f ? H * 0.10f : H * 0.01f);
        gfx_line(bx - s * 0.045f, by - H * 0.245f, bx - s * 0.050f + ph, by - H * 0.035f, 4.4f, coatDk, 255);
        gfx_line(bx + s * 0.045f, by - H * 0.245f, bx + s * 0.050f - ph, by - H * 0.035f, 4.4f, coatDk, 255);
        gfx_line(bx - s * 0.045f, by - H * 0.245f, bx - s * 0.050f + ph, by - H * 0.035f, 1.2f, rim, 90);
        /* 靴: 深色块 + 金扣 */
        gfx_rect_a(bx - s * 0.050f + ph - H * 0.034f, by - H * 0.034f, H * 0.072f, H * 0.034f, boot, 255);
        gfx_rect_a(bx + s * 0.050f - ph - H * 0.038f, by - H * 0.034f, H * 0.072f, H * 0.034f, boot, 255);
        gfx_px((int)(bx - s * 0.050f + ph), (int)(by - H * 0.022f), gold);
        gfx_px((int)(bx + s * 0.050f - ph), (int)(by - H * 0.022f), gold);
    } else {
        gfx_line(bx - s * 0.045f, by - H * 0.245f, bx - s * 0.105f, by - H * 0.060f, 4.4f, coatDk, 255);
        gfx_line(bx + s * 0.045f, by - H * 0.245f, bx + s * 0.115f, by - H * 0.100f, 4.4f, coatDk, 255);
        gfx_rect_a(bx - s * 0.105f - H * 0.034f, by - H * 0.062f, H * 0.078f, H * 0.032f, boot, 255);
        gfx_rect_a(bx + s * 0.115f - H * 0.038f, by - H * 0.102f, H * 0.078f, H * 0.032f, boot, 255);
    }

    /* ---- 4. 外套躯干 ---- */
    pk[0] = bx - s * 0.105f; pk[1] = by - H * 0.780f;
    pk[2] = bx + s * 0.105f; pk[3] = by - H * 0.780f;
    pk[4] = bx + s * 0.120f; pk[5] = by - H * 0.470f;
    pk[6] = bx - s * 0.120f; pk[7] = by - H * 0.470f;
    gfx_poly(pk, 4, coat, 255);
    /* 右侧受光边 + 左侧暗边: 让躯干有圆柱感 */
    gfx_line(bx + s * 0.100f, by - H * 0.768f, bx + s * 0.114f, by - H * 0.478f, 1.6f, coatHi, 200);
    gfx_line(bx - s * 0.100f, by - H * 0.768f, bx - s * 0.114f, by - H * 0.478f, 1.6f, coatDk, 230);
    /* 立起来的领子 */
    pk[0] = bx - s * 0.105f; pk[1] = by - H * 0.780f;
    pk[2] = bx - s * 0.086f; pk[3] = by - H * 0.858f;
    pk[4] = bx + s * 0.086f; pk[5] = by - H * 0.858f;
    pk[6] = bx + s * 0.105f; pk[7] = by - H * 0.780f;
    gfx_poly(pk, 4, coatDk, 250);
    gfx_line(bx - s * 0.088f, by - H * 0.850f, bx + s * 0.088f, by - H * 0.850f, 1.2f, coatHi, 160);

    /* 白衬衫的 V 领 + 红领带 */
    pk[0] = bx - s * 0.042f; pk[1] = by - H * 0.788f;
    pk[2] = bx + s * 0.042f; pk[3] = by - H * 0.788f;
    pk[4] = bx;              pk[5] = by - H * 0.615f;
    gfx_poly(pk, 3, shirt, 250);
    pk[0] = bx;              pk[1] = by - H * 0.782f;
    pk[2] = bx - s * 0.016f; pk[3] = by - H * 0.660f;
    pk[4] = bx + s * 0.016f; pk[5] = by - H * 0.660f;
    gfx_poly(pk, 3, red, 245);
    /* 外套的翻领: 两条斜压住衬衫 */
    gfx_line(bx - s * 0.052f, by - H * 0.792f, bx - s * 0.012f, by - H * 0.612f, 2.4f, coat, 255);
    gfx_line(bx + s * 0.052f, by - H * 0.792f, bx + s * 0.012f, by - H * 0.612f, 2.4f, coat, 255);

    /* 腰带 + 金扣 + 胸前的红菱 */
    gfx_rect_a(bx - s * 0.120f, by - H * 0.500f, s * 0.240f, H * 0.042f, 0x00242C48u, 250);
    gfx_rect_a(bx - s * 0.022f, by - H * 0.496f, s * 0.044f, H * 0.034f, gold, 240);
    gfx_diamond(bx + s * 0.058f, by - H * 0.662f, H * 0.024f, red, 235);
    gfx_diamond(bx + s * 0.058f, by - H * 0.662f, H * 0.011f, redHi, 240);

    /* ---- 5. 手臂: 后手垂在身侧, 前手(握剑手)在体前 ---- */
    gfx_line(bx - s * 0.088f, by - H * 0.752f + br, bx - s * 0.128f, by - H * 0.522f, 3.0f, coatDk, 255);
    gfx_circle(bx - s * 0.130f, by - H * 0.510f, H * 0.028f, 0x00101628u, 255);   /* 手套 */
    gfx_line(bx + s * 0.082f, by - H * 0.752f + br, bx + s * 0.140f, by - H * 0.508f, 3.4f, coat, 255);
    gfx_circle(bx + s * 0.140f, by - H * 0.502f, H * 0.030f, skin, 250);           /* 露出来的手 */

    /* ---- 6. 红围巾绕颈一圈 ---- */
    gfx_rect_a(bx - s * 0.100f, by - H * 0.800f + br, s * 0.200f, H * 0.060f, red, 255);
    gfx_circle(bx + s * 0.044f, by - H * 0.780f + br, H * 0.034f, redHi, 255);
    gfx_line(bx - s * 0.096f, by - H * 0.796f + br, bx + s * 0.096f, by - H * 0.796f + br, 1.2f, redHi, 130);

    /* ---- 7. 头: 脸 + 白发(一大团带 5 个发尖) ---- */
    gfx_circle(bx + s * 0.010f, by - H * 0.888f + br, H * 0.084f, skin, 252);
    gfx_circle(bx - s * 0.034f, by - H * 0.882f + br, H * 0.056f, skinSh, 80);     /* 后侧的阴影 */
    /* 白发主体 */
    pk[0] = bx + s * 0.098f;  pk[1] = by - H * 0.930f + br;
    pk[2] = bx + s * 0.116f;  pk[3] = by - H * 0.986f + br;
    pk[4] = bx + s * 0.050f;  pk[5] = by - H * 0.960f + br;
    pk[6] = bx + s * 0.060f;  pk[7] = by - H * 1.046f + br;
    pk[8] = bx - s * 0.004f;  pk[9] = by - H * 0.986f + br;
    pk[10] = bx - s * 0.048f; pk[11] = by - H * 1.048f + br;
    pk[12] = bx - s * 0.072f; pk[13] = by - H * 0.972f + br;
    pk[14] = bx - s * 0.126f; pk[15] = by - H * 1.008f + br;
    pk[16] = bx - s * 0.116f; pk[17] = by - H * 0.918f + br;
    pk[18] = bx - s * 0.058f; pk[19] = by - H * 0.940f + br;
    pk[20] = bx + s * 0.044f; pk[21] = by - H * 0.950f + br;
    gfx_poly(pk, 11, hairC, 254);
    /* 发根阴影 + 两缕垂到脸侧的碎发 */
    pk[0] = bx - s * 0.010f; pk[1] = by - H * 0.996f + br;
    pk[2] = bx - s * 0.098f; pk[3] = by - H * 0.960f + br;
    pk[4] = bx - s * 0.076f; pk[5] = by - H * 0.932f + br;
    gfx_poly(pk, 3, hairSh, 130);
    gfx_line(bx + s * 0.092f, by - H * 0.926f + br, bx + s * 0.110f, by - H * 0.842f + br, 2.2f, hairC, 250);
    gfx_line(bx - s * 0.092f, by - H * 0.930f + br, bx - s * 0.124f, by - H * 0.834f + br, 2.6f, hairC, 250);
    gfx_line(bx - s * 0.124f, by - H * 0.834f + br, bx - s * 0.106f, by - H * 0.794f + br, 1.6f, hairSh, 200);
    /* 刘海: 一排尖压在额头上 */
    pk[0] = bx - s * 0.080f;  pk[1] = by - H * 0.948f + br;
    pk[2] = bx - s * 0.026f;  pk[3] = by - H * 0.894f + br;
    pk[4] = bx + s * 0.012f;  pk[5] = by - H * 0.928f + br;
    pk[6] = bx + s * 0.056f;  pk[7] = by - H * 0.888f + br;
    pk[8] = bx + s * 0.094f;  pk[9] = by - H * 0.932f + br;
    pk[10] = bx + s * 0.070f; pk[11] = by - H * 0.996f + br;
    pk[12] = bx - s * 0.060f; pk[13] = by - H * 0.996f + br;
    gfx_poly(pk, 7, hairC, 252);
    /* 眼: 眼窝暗线 + 红瞳 + 高光; 眉压低 */
    gfx_line(bx + s * 0.026f, by - H * 0.894f + br, bx + s * 0.076f, by - H * 0.890f + br, 2.2f, 0x002E2038u, 180);
    gfx_line(bx + s * 0.034f, by - H * 0.878f + br, bx + s * 0.072f, by - H * 0.876f + br, 2.0f, 0x00B01E2Eu, 255);
    gfx_px((int)(bx + s * 0.060f), (int)(by - H * 0.884f + br), 0x00FFDCE4u);
    gfx_line(bx - s * 0.012f, by - H * 0.876f + br, bx - s * 0.000f, by - H * 0.876f + br, 1.8f, 0x00801A28u, 210);
    gfx_px((int)(bx + s * 0.038f), (int)(by - H * 0.844f + br), 0x00A87A6Au);   /* 嘴 */
}

/* 剑气弧: 三段叠加 —— 外层彩色晕 + 中层刃光 + 白色内芯,
   再沿弧的切线甩几片碎光。a0 = 起始角, head = 当前剑尖角, sweep = 扫掠方向。 */
static void slash_arc(float bx, float cy, float r, float a0, float head, float sweep,
                      float thick, unsigned int bladeCol, unsigned int glowCol)
{
    float ang = a0;
    float step = (sweep > 0.0f) ? 0.14f : -0.14f;
    float mid = (a0 + head) * 0.5f;
    int guard = 0;

    /* 1. 外晕: 粗、暗、跟着弧走一圈 */
    while (guard++ < 56) {
        float an2 = ang + step;
        float x1, y1, x2, y2;
        if (sweep > 0.0f && an2 > head) an2 = head;
        if (sweep < 0.0f && an2 < head) an2 = head;
        x1 = bx + (float)cos((double)ang) * r;
        y1 = cy + (float)sin((double)ang) * r;
        x2 = bx + (float)cos((double)an2) * r;
        y2 = cy + (float)sin((double)an2) * r;
        gfx_line(x1, y1, x2, y2, thick * 2.6f, glowCol, 26);
        gfx_line(x1, y1, x2, y2, thick * 1.7f, glowCol, 46);
        gfx_line(x1, y1, x2, y2, thick * 1.05f, bladeCol, 150);
        gfx_line(x1, y1, x2, y2, thick * 0.55f, 0x00FFFFFFu, 255);
        if (fabsf(an2 - head) < 0.01f) break;
        ang = an2;
    }
    /* 2. 弧中间再补一层更亮的窄弧, 让刀光有"厚度" */
    ang = mid - (head - a0) * 0.28f;
    guard = 0;
    while (guard++ < 40) {
        float an2 = ang + step * 0.8f;
        float x1, y1, x2, y2;
        if (sweep > 0.0f && an2 > head) an2 = head;
        if (sweep < 0.0f && an2 < head) an2 = head;
        x1 = bx + (float)cos((double)ang) * r * 0.86f;
        y1 = cy + (float)sin((double)ang) * r * 0.86f;
        x2 = bx + (float)cos((double)an2) * r * 0.86f;
        y2 = cy + (float)sin((double)an2) * r * 0.86f;
        gfx_line(x1, y1, x2, y2, thick * 0.42f, 0x00FFFFFFu, 255);
        if (fabsf(an2 - head) < 0.02f) break;
        ang = an2;
    }
    /* 3. 沿切线甩出去的三片碎光 */
    {
        int i;
        for (i = 0; i < 3; i++) {
            float a = head - sweep * (0.10f + 0.16f * (float)i);
            float px = bx + (float)cos((double)a) * r * (1.0f + 0.10f * (float)i);
            float py = cy + (float)sin((double)a) * r * (1.0f + 0.10f * (float)i);
            gfx_glow(px, py, thick * (1.4f + 0.5f * (float)i), glowCol, 70 - i * 18);
        }
    }
}

/* 主角「旅人」: 白发、红围巾、深色长外套 —— 全部用多边形现场画, 无贴图 */
void player_draw(void)
{
    Player* p = &g_player;
    float bx = p->x - cam_x();
    float by = p->y - cam_y();
    float t = g_time;
    float H = p->h;
    float sway;
    int i;

    /* 死亡演出开始后遗体不再绘制, 由魂光粒子代替 */
    if (death_active() && g_deathT > 0.05f) return;

    /* 冲刺残影: 越靠后的越淡, 同时拖出围巾的红线 */
    for (i = 0; i < 8; i++) {
        float tx = p->trailX[i] - cam_x();
        float ty = p->trailY[i] - cam_y();
        if (p->trailX[i] == 0.0f && p->trailY[i] == 0.0f) continue;
        gfx_rect_a(tx - H * 0.17f, ty - H * 0.97f, H * 0.34f, H * 0.97f, 0x0090B0FFu, 13);
        gfx_rect_a(tx - H * 0.17f, ty - H * 0.96f, H * 0.10f, H * 0.40f, 0x00C0303Au, 10);
    }

    /* 地面阴影 */
    gfx_ellipse(bx, by + 2.0f, H * 0.24f, H * 0.07f, 0x00000000u, 80);

    sway = (float)sin((double)(t * 5.5f)) * 2.2f - p->vx * 0.035f;
    if (sway > 12.0f) sway = 12.0f;
    if (sway < -12.0f) sway = -12.0f;

    /* 身体(腿、外套、躯干、头都在里面) */
    hero_pose(bx, by, H, sway);

    /* 不出刀的时候, 长刀斜挂在身侧 */
    if (p->atkPhase == 0 && !p->charging) {
        float f = (float)p->face;
        float hx = bx + H * 0.14f * f;
        float hy = by - H * 0.50f;
        float tx = hx + f * H * 0.20f, ty = hy + H * 0.40f;
        gfx_line(hx, hy, tx, ty, 3.4f, 0x00BFBCC8u, 235);          /* 刀身的暗边 */
        gfx_line(hx, hy, tx - f * H * 0.006f, ty, 1.6f, 0x00F2F0F8u, 250);  /* 刃口反光 */
        gfx_line(hx - f * H * 0.03f, hy + H * 0.012f, hx + f * H * 0.035f, hy + H * 0.012f, 3.2f, 0x00D8AE58u, 245);  /* 护手 */
        gfx_line(hx, hy - H * 0.045f, hx, hy + H * 0.010f, 3.0f, 0x00201830u, 250);  /* 握柄 */
        gfx_circle(hx, hy - H * 0.050f, H * 0.014f, 0x00D8AE58u, 240);                /* 柄头 */
    }

    /* ---- 蓄力: 剑收到身后, 紫色剑气向手汇聚, 蓄满时手心发白 ---- */
    if (p->charging) {
        float k = clampf(p->chargeT / CHARGE_FULL, 0.0f, 1.0f);
        float fs = (float)p->face;
        float hx = bx + fs * H * 0.16f, hy = by - H * 0.50f;
        float r = H * (1.10f - 0.85f * k);
        float a = t * 9.0f;
        gfx_line(hx, hy, bx - fs * H * 0.62f, by - H * 0.64f, 3.6f, 0x00BFBCC8u, 235);
        gfx_line(hx, hy, bx - fs * H * 0.62f, by - H * 0.64f, 1.6f, 0x00F4F2FFu, 210);
        gfx_line(bx - fs * H * 0.04f, by - H * 0.515f, bx + fs * H * 0.03f, by - H * 0.515f, 3.0f, 0x00D8AE58u, 240);
        gfx_glow(hx, hy, H * (0.30f + 0.34f * k), 0x009860FFu, (int)(110.0f + 140.0f * k));
        for (i = 0; i < 9; i++) {
            float ang = a + (float)i * 0.6981f;
            float ca = (float)cos((double)ang), sa = (float)sin((double)ang);
            gfx_line(hx + ca * r, hy + sa * r, hx + ca * (r - H * 0.34f), hy + sa * (r - H * 0.34f),
                     2.5f, 0x00E6D8FFu, (int)(110.0f + 130.0f * k));
        }
        /* 脚下汇聚的气旋 */
        gfx_ring(bx, by - 2.0f, H * (0.30f + 0.10f * k), H * 0.09f, 0x00A070FFu, (int)(80.0f + 90.0f * k));
        if (k >= 1.0f)
            gfx_ring(hx, hy, H * 0.16f, H * 0.20f, 0x00FFFFFFu, 150 + (int)(90.0f * (float)sin((double)(t * 18.0f))));
    }

    /* ---- 技能特效: 蓄力斩的冲击环 / 二段跳的风环 ---- */
    if (p->waveFx > 0.0f) {
        float k = 1.0f - p->waveFx / 0.42f;
        float cx = bx + (float)p->face * H * 0.40f;
        gfx_ring(cx, by - H * 0.60f, H * (0.30f + 1.30f * k), H * (0.36f + 1.30f * k), 0x00C8B0FFu, (int)(220.0f * (1.0f - k)));
        gfx_ring(cx, by - H * 0.60f, H * (0.20f + 1.00f * k), H * (0.24f + 1.00f * k), 0x00F0E8FFu, (int)(150.0f * (1.0f - k)));
    }
    if (p->windFx > 0.0f) {
        float k = 1.0f - p->windFx / 0.35f;
        gfx_ring(bx, by, 14.0f + 74.0f * k, 17.0f + 74.0f * k, 0x00C8E0FFu, (int)(210.0f * (1.0f - k)));
        gfx_ring(bx, by, 8.0f + 48.0f * k, 10.0f + 48.0f * k, 0x00FFFFFFu, (int)(160.0f * (1.0f - k)));
        /* 起跳时脚下踢起的风刃 */
        for (i = 0; i < 6; i++) {
            float an = 0.4f + (float)i * 1.05f;
            float r0 = 10.0f + 40.0f * k, r1 = r0 + 18.0f;
            gfx_line(bx + (float)cos((double)an) * r0, by + (float)sin((double)an) * r0 * 0.35f,
                     bx + (float)cos((double)an) * r1, by + (float)sin((double)an) * r1 * 0.35f,
                     2.0f, 0x00E8F4FFu, (int)(180.0f * (1.0f - k)));
        }
    }

    /* ---- 剑 ---- */
    if (p->atkPhase != 0) {
        float passed = p->atkTotal - p->atkTimer;
        float k = clampf(passed / (p->atkTotal * 0.75f), 0.0f, 1.0f);
        if (p->atkDown) {
            /* 斜下方突进: 剑从肩部斜插到前下方, 带一道拖尾 */
            float f = (p->face > 0) ? 1.0f : -1.0f;
            float x0 = bx - f * 10.0f, y0 = by - H * 0.72f;
            float x1 = bx + f * H * 0.66f, y1 = by + H * 0.26f;
            gfx_glow(x1, y1, 36.0f, 0x0098B8FFu, 140);
            gfx_line(x0, y0, x1, y1, 9.0f, 0x0098B8FFu, 90);
            gfx_line(x0, y0, x1, y1, 7.0f, 0x00E8E0C0u, 190);
            gfx_line(x0, y0, x1, y1, 3.0f, 0x00FFFFFFu, 245);
            gfx_line(x0 + f * 8.0f, y0 + 16.0f, x1 - f * 10.0f, y1 - 12.0f, 2.0f, 0x00C0D8FFu, 90);
            gfx_glow(x0 + f * 10.0f, y0 + 10.0f, 24.0f, 0x00D8E8FFu, 80);
        } else {
            /* 四段各有各的弧线: 横斩 / 反手 / 上挑 / 竖劈 */
            int   st = p->atkStage;
            float f  = (p->face > 0) ? 1.0f : -1.0f;
            float a0, sweep, r, cy2, thick, rad;
            unsigned int bladeCol, glowCol;

            switch (st) {
            case 0:  a0 = -1.55f; sweep =  2.90f; r = H * 0.94f; cy2 = by - H * 0.46f;
                     thick = 4.5f; rad = 22.0f; bladeCol = 0x00EAF0FFu; glowCol = 0x008C7CFFu; break;
            case 1:  a0 =  1.35f; sweep = -2.90f; r = H * 0.96f; cy2 = by - H * 0.44f;
                     thick = 4.5f; rad = 22.0f; bladeCol = 0x00EAF0FFu; glowCol = 0x008C7CFFu; break;
            case 2:  a0 = -1.45f; sweep =  3.00f; r = H * 1.08f; cy2 = by - H * 0.46f;
                     thick = 5.5f; rad = 26.0f; bladeCol = 0x00FFF2D6u; glowCol = 0x00B08CFFu; break;
            case 4:  a0 = -2.40f; sweep =  3.60f; r = H * 1.55f; cy2 = by - H * 0.50f;      /* 蓄力斩: 设定图那种大紫月牙 */
                     thick = 9.5f; rad = 48.0f; bladeCol = 0x00F2E8FFu; glowCol = 0x00965CFFu; break;
            default: a0 = -2.30f; sweep =  3.30f; r = H * 1.26f; cy2 = by - H * 0.52f;
                     thick = 7.0f; rad = 34.0f; bladeCol = 0x00FFF8E4u; glowCol = 0x00C898FFu; break;
            }
            /* 上挑: 从脚前起手, 一路撩到头顶上方 —— 竖着的一道大弧 */
            if (p->atkUp) {
                a0 = 0.42f; sweep = -2.05f; r = H * 1.14f; cy2 = by - H * 0.46f;
                thick = 5.5f; rad = 30.0f; bladeCol = 0x00FFF6DCu; glowCol = 0x00FFB060u;
            }
            /* 朝向镜像 */
            a0 = (f > 0.0f) ? a0 : (3.14159f - a0 - sweep);
            {
                float head = a0 + sweep * k;      /* 剑尖当前角度 */
                slash_arc(bx, cy2, r, a0, head, sweep, thick, bladeCol, glowCol);
                /* 剑刃本体: 从手到剑尖 */
                gfx_line(bx + (float)cos((double)head) * H * 0.22f,
                         cy2 + (float)sin((double)head) * H * 0.22f,
                         bx + (float)cos((double)head) * r,
                         cy2 + (float)sin((double)head) * r,
                         thick * 0.55f, 0x00FFFFFFu, 245);
                gfx_glow(bx + (float)cos((double)head) * r,
                         cy2 + (float)sin((double)head) * r, rad, glowCol, 140);
                if (st == 3)
                    gfx_glow(bx + (float)cos((double)head) * r * 0.6f,
                             cy2 + (float)sin((double)head) * r * 0.6f, rad * 1.6f, 0x00FFB050u, 70);
                if (st == 4) {
                    /* 蓄力斩: 弧心再炸一圈紫电 */
                    float hx2 = bx + (float)cos((double)head) * r * 0.72f;
                    float hy2 = cy2 + (float)sin((double)head) * r * 0.72f;
                    int j;
                    for (j = 0; j < 7; j++) {
                        float an = (float)j * 0.8976f + t * 6.0f;
                        gfx_line(hx2, hy2,
                                 hx2 + (float)cos((double)an) * rad * 1.5f,
                                 hy2 + (float)sin((double)an) * rad * 1.5f,
                                 2.2f, 0x00D8C0FFu, 150);
                    }
                    gfx_ring(hx2, hy2, rad * 0.5f, rad * 0.62f, 0x00F4ECFFu, 170);
                }
                if (p->atkUp) {
                    /* 上挑带起来的气流: 脚前四道竖线往上抽, 越往上越淡 */
                    int j;
                    for (j = 0; j < 5; j++) {
                        float lx = bx + f * (12.0f + (float)j * 12.0f) - f * 6.0f * k;
                        float ly = by - H * 0.05f - k * H * 0.34f;
                        gfx_line(lx, ly, lx - f * 4.0f, ly - H * (0.30f + 0.10f * (float)j),
                                 2.4f, 0x00FFE8B0u, (int)(170.0f - 26.0f * (float)j));
                    }
                }
            }
        }
    }
}
