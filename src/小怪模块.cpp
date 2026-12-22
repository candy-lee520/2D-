/* prj1: source file "prj1300.cpp"
   contains enemy_clear(), enemy_spawn(), enemy_step(), enemy_draw()
   敌人模块: 六种杂兵, 全部用几何体现场画, 全部在定长数组里复用, 不 malloc。

     巡逻兵   地面  来回走, 靠得近就追
     钟仆     地面  钟形身体, 见人就冲
     射手     地面  站桩远程, 蓄力 0.35 秒后丢一根骨刺
     尖刺飞虫 空中  空中游弋, 周期性朝玩家俯冲
     爬行者   地面  贴地高速突进, 个子矮
     法师     空中  缓慢飘, 每 2.6 秒放一颗追踪光球
*/
#include "prj1a.h"
#include "prj1b.h"

static EProj eproj[MAX_EPROJ];

/* 是否飞行单位(不受重力、不参与地面钳制) */
static int is_air(int type)
{
    return (type == E_FLYER || type == E_MAGICFLY);
}

/* ---------------- 敌人投射物 ---------------- */
void eproj_clear(void)
{
    memset(eproj, 0, sizeof(eproj));
}

static EProj* eproj_new(void)
{
    int i;
    for (i = 0; i < MAX_EPROJ; i++)
        if (!eproj[i].active) return &eproj[i];
    return NULL;
}

void eproj_spawn(int type, float x, float y, float vx, float vy, int dmg, float life)
{
    EProj* q = eproj_new();
    if (!q) return;
    q->active = 1;
    q->type = type;
    q->dmg = dmg;
    q->x = x; q->y = y;
    q->vx = vx; q->vy = vy;
    q->life = life;
    q->t = 0.0f;
}

void eproj_step(float dt)
{
    Player* p = &g_player;
    int i;
    for (i = 0; i < MAX_EPROJ; i++) {
        EProj* q = &eproj[i];
        if (!q->active) continue;
        q->t += dt;
        q->life -= dt;

        if (q->type == EP_SPIKE) {
            q->vy += 260.0f * dt;                 /* 骨刺略微下坠 */
        } else if (q->type == EP_BOLT) {
            /* 魔弹: 纯直线, 速度已经给定, 不做任何转向 */
        } else {
            /* 光球: 朝玩家缓慢转向(追踪), 但转得不快, 跑位能甩掉 */
            float dx = p->x - q->x;
            float dy = (p->y - p->h * 0.45f) - q->y;
            float len = (float)sqrt((double)(dx * dx + dy * dy)) + 0.001f;
            float spd = 150.0f;
            dx = dx / len * spd;
            dy = dy / len * spd;
            q->vx += (dx - q->vx) * 1.1f * dt;
            q->vy += (dy - q->vy) * 1.1f * dt;
        }
        q->x += q->vx * dt;
        q->y += q->vy * dt;

        if (q->x < -40.0f || q->x > g_room->width + 40.0f || q->y > 780.0f || q->y < -80.0f)
            q->life = 0.0f;

        /* 挥剑格挡: 只要人还在出刀, 剑刃扫到飞行物就把它打碎 */
        if (q->life > 0.0f && player_is_swinging()) {
            float hx, hy, hw, hh;
            player_attack_box(&hx, &hy, &hw, &hh);
            if (col_overlap(q->x - 9.0f, q->y - 9.0f, 18.0f, 18.0f, hx, hy, hw, hh)) {
                g_parry++;
                p->soul = (p->soul < 9) ? p->soul + 1 : 9;   /* 格挡回一点回响 */
                fx_burst(q->x, q->y, 12, 0x00D8E8FFu, 220.0f);
                fx_ring_burst(q->x, q->y, 6, 0x00FFFFFFu);
                fx_hitstop(0.035f);
                fx_shake(3.5f);
                q->life = 0.0f;
                q->active = 0;
                continue;
            }
        }

        if (q->life > 0.0f && p->hp > 0 &&
            col_overlap(p->x - p->w * 0.5f, p->y - p->h, p->w, p->h,
                        q->x - 7.0f, q->y - 7.0f, 14.0f, 14.0f)) {
            player_hurt(1, (p->x > q->x) ? 1 : -1);
            q->life = 0.0f;
        }
        if (q->life <= 0.0f) q->active = 0;
    }
}

void eproj_draw(void)
{
    int i;
    float cx = cam_x(), cy = cam_y();
    for (i = 0; i < MAX_EPROJ; i++) {
        EProj* q = &eproj[i];
        float px, py, ang, k;
        if (!q->active) continue;
        px = q->x - cx;
        py = q->y - cy;
        k = (q->life > 0.5f) ? 1.0f : q->life * 2.0f;
        if (q->type == EP_SPIKE) {
            /* 骨刺: 一根带尖的骨钉, 朝速度方向 */
            ang = (float)atan2((double)q->vy, (double)q->vx);
            gfx_glow(px, py, 14.0f, 0x00D8E0FFu, (int)(70 * k));
            gfx_line(px - (float)cos((double)ang) * 9.0f, py - (float)sin((double)ang) * 9.0f,
                     px + (float)cos((double)ang) * 13.0f, py + (float)sin((double)ang) * 13.0f,
                     3.0f, 0x00F0EAD8u, (int)(240 * k));
            gfx_circle(px + (float)cos((double)ang) * 13.0f,
                       py + (float)sin((double)ang) * 13.0f, 2.0f, 0x00FFFFFFu, (int)(240 * k));
        } else if (q->type == EP_BOLT) {
            /* 魔弹: 紫色小梭子 + 一条短拖尾 */
            float vx = q->vx, vy = q->vy;
            float len = (float)sqrt((double)(vx * vx + vy * vy)) + 1.0f;
            vx /= len; vy /= len;
            gfx_glow(px, py, 16.0f, 0x00B080FFu, (int)(120 * k));
            gfx_line(px - vx * 16.0f, py - vy * 16.0f, px + vx * 7.0f, py + vy * 7.0f,
                     3.0f, 0x00B890FFu, (int)(200 * k));
            gfx_circle(px + vx * 6.0f, py + vy * 6.0f, 4.0f, 0x00F0E0FFu, (int)(245 * k));
        } else {
            /* 光球 */
            gfx_glow(px, py, 30.0f, 0x00A070FFu, (int)(120 * k));
            gfx_circle(px, py, 7.0f, 0x00C8A8FFu, (int)(220 * k));
            gfx_circle(px, py, 3.5f, 0x00F0E8FFu, (int)(245 * k));
            gfx_ring(px, py, 9.0f, 11.0f, 0x009070E0u, (int)(90 * k));
        }
    }
}

/* ---------------- 敌人本体 ---------------- */
void enemy_clear(void)
{
    g_enemyCount = 0;
    memset(g_enemies, 0, sizeof(g_enemies));
    eproj_clear();
}

void enemy_spawn(int type, float x, float y)
{
    Enemy* e;
    if (g_enemyCount >= MAX_ENEMY) return;
    e = &g_enemies[g_enemyCount++];
    memset(e, 0, sizeof(Enemy));
    e->type = type;
    e->x = x; e->y = y;
    e->homeX = x;
    e->baseY = y;
    e->launchHomeY = y;                    /* 记下初始高度(击飞时会被覆盖成当时的高度) */
    e->alive = 1;
    e->face = -1;
    e->state = 0;
    e->atkCd = 0.0f;
    e->fireCd = 0.8f + rnd01() * 0.9f;     /* 错开第一次出手 */

    switch (type) {
    case E_SERVANT: e->w = 46.0f; e->h = 62.0f; e->hpMax = 9; break;
    case E_ARCHER:  e->w = 38.0f; e->h = 52.0f; e->hpMax = 6; break;
    case E_FLYER:   e->w = 34.0f; e->h = 34.0f; e->hpMax = 5; break;
    case E_CRAWLER: e->w = 42.0f; e->h = 26.0f; e->hpMax = 5; break;
    case E_MAGICFLY: e->w = 34.0f; e->h = 34.0f; e->hpMax = 6; break;
    default:        e->w = 40.0f; e->h = 48.0f; e->hpMax = 6; break;
    }
    e->hp = e->hpMax;
}

void enemy_reset(void)
{
    enemy_clear();
}

int enemy_count_alive(void)
{
    int i, n = 0;
    for (i = 0; i < g_enemyCount; i++) if (g_enemies[i].alive) n++;
    return n;
}

void enemy_step(float dt)
{
    Player* p = &g_player;
    int i;
    for (i = 0; i < g_enemyCount; i++) {
        Enemy* e = &g_enemies[i];
        float dx, dy;
        if (!e->alive) continue;
        if (e->hurt > 0.0f) e->hurt -= dt;
        if (e->atkCd > 0.0f) e->atkCd -= dt;
        if (e->fireCd > 0.0f) e->fireCd -= dt;

        /* 死亡结算放在最前面: 被击退时被打死也能立刻消失 */
        if (e->hp <= 0) {
            e->alive = 0;
            g_kills++;
            fx_burst(e->x, e->y - e->h * 0.5f, 22, 0x00A070D0u, 300.0f);
            fx_ring_burst(e->x, e->y - e->h * 0.5f, 10, 0x00E0C0FFu);
            fx_shake(6.0f);
            fx_hitstop(0.05f);
            continue;
        }

        /* ---------- 被上挑挑飞: 这一段里整只怪都在空中, 不接管 AI、不出招、也没有接触伤害 ----------
           击飞是纯表现 + 控场, 落地后照常行动; BOSS 不走这条路径, 所以它免疫击飞。 */
        if (e->launchT > 0.0f) {
            e->launchT -= dt;
            e->vy += 1900.0f * dt;                  /* 和玩家同一套重力 */
            e->y += e->vy * dt;
            e->x += e->vx * dt;
            e->vx -= e->vx * 2.4f * dt;
            if (e->x < e->homeX - 300.0f) e->x = e->homeX - 300.0f;
            if (e->x > e->homeX + 300.0f) e->x = e->homeX + 300.0f;
            if (e->y >= e->launchHomeY && e->vy > 0.0f) {   /* 落回被挑起时的高度: 结束击飞 */
                e->y = e->launchHomeY;
                e->vy = 0.0f;
                e->vx = 0.0f;
                e->launchT = 0.0f;
                e->timer = 0.14f;
                fx_dust(e->x, e->y, 5);
                fx_burst(e->x, e->y - 6.0f, 6, 0x00B0A0D0u, 120.0f);
            }
            continue;
        }

        dx = p->x - e->x;
        dy = (p->y - p->h * 0.5f) - (e->y - e->h * 0.5f);

        /* 受击硬直: 被击退后先滑行一段, 这期间不接管 AI。
           注意状态 1 是"蓄力/俯冲", 不能被硬直打断, 否则技能会哑火 */
        if (e->timer > 0.0f && e->state == 0) {
            e->timer -= dt;
            e->vx -= e->vx * 7.0f * dt;
            e->x += e->vx * dt;
            if (!is_air(e->type)) {
                if (e->x > e->homeX + 260.0f) { e->x = e->homeX + 260.0f; e->vx = 0.0f; }
                if (e->x < e->homeX - 260.0f) { e->x = e->homeX - 260.0f; e->vx = 0.0f; }
            }
            if (p->hp > 0 &&
                col_overlap(p->x - p->w * 0.5f, p->y - p->h, p->w, p->h,
                            e->x - e->w * 0.5f, e->y - e->h, e->w, e->h)) {
                player_hurt(1, (dx > 0.0f) ? 1 : -1);
            }
            continue;
        }

        switch (e->type) {

        case E_SERVANT:
            /* 钟仆: 玩家进入 340px 就冲锋 */
            if (fabsf(dx) < 340.0f && p->hp > 0) {
                e->state = 1;
                e->face = (dx > 0.0f) ? 1 : -1;
                e->vx = (float)e->face * 200.0f;
            } else {
                e->state = 0;
                e->vx *= 0.9f;
            }
            e->x += e->vx * dt;
            if (e->x > e->homeX + 260.0f) { e->x = e->homeX + 260.0f; e->face = -1; }
            if (e->x < e->homeX - 260.0f) { e->x = e->homeX - 260.0f; e->face = 1; }
            break;

        case E_ARCHER:
            /* 射手: 站桩, 蓄力 0.35 秒丢骨刺 */
            e->face = (dx > 0.0f) ? 1 : -1;
            e->vx = 0.0f;
            if (e->state == 1) {
                e->timer -= dt;
                if (e->timer <= 0.0f) {
                    float vx = p->x - e->x;
                    float vy = dy - 10.0f;
                    float len = (float)sqrt((double)(vx * vx + vy * vy)) + 0.001f;
                    eproj_spawn(EP_SPIKE, e->x + (float)e->face * 14.0f, e->y - e->h * 0.62f,
                               vx / len * 430.0f, vy / len * 430.0f, 1, 2.4f);
                    e->state = 0;
                    e->fireCd = 1.9f;
                    fx_burst(e->x + (float)e->face * 16.0f, e->y - e->h * 0.62f, 4, 0x00C8D8FFu, 120.0f);
                }
            } else if (e->fireCd <= 0.0f && fabsf(dx) < 560.0f && fabsf(dy) < 240.0f && p->hp > 0) {
                e->state = 1;
                e->timer = 0.35f;
            }
            break;

        case E_FLYER:
            /* 尖刺飞虫: 空中游弋, 周期性俯冲 */
            if (e->state == 1) {
                e->timer -= dt;
                e->vy += 900.0f * dt;
                e->y += e->vy * dt;
                e->x += e->vx * dt;
                if (e->timer <= 0.0f || e->y > 700.0f) {
                    e->state = 0;
                    e->vy = 0.0f;
                    e->baseY = e->y - 30.0f;
                    e->fireCd = 2.2f;
                }
            } else {
                e->face = (dx > 0.0f) ? 1 : -1;
                e->y = e->baseY + (float)sin((double)(g_time * 2.2f + e->homeX * 0.01f)) * 12.0f;
                e->vx = (fabsf(dx) > 70.0f) ? (float)e->face * 95.0f : 0.0f;
                e->x += e->vx * dt;
                if (e->fireCd <= 0.0f && fabsf(dx) < 330.0f && p->hp > 0) {
                    e->state = 1;
                    e->timer = 0.80f;
                    e->vy = 380.0f;
                    e->vx = (float)e->face * 130.0f;
                }
            }
            if (e->x < 20.0f) e->x = 20.0f;
            if (e->x > g_room->width - 20.0f) e->x = g_room->width - 20.0f;
            break;

        case E_CRAWLER:
            /* 爬行者: 贴地高速突进 */
            if (fabsf(dx) < 460.0f && p->hp > 0) {
                e->face = (dx > 0.0f) ? 1 : -1;
                e->vx = (float)e->face * 270.0f;
            } else {
                e->vx *= 0.92f;
            }
            e->x += e->vx * dt;
            if (e->x > e->homeX + 300.0f) e->x = e->homeX + 300.0f;
            if (e->x < e->homeX - 300.0f) e->x = e->homeX - 300.0f;
            break;

        case E_MAGICFLY:
            /* 魔法飞虫: 空中保持距离, 每 2.4 秒朝玩家打一发"双联魔弹"(扇形两发) */
            e->face = (dx > 0.0f) ? 1 : -1;
            e->y = e->baseY + (float)sin((double)(g_time * 3.1f + e->homeX * 0.02f)) * 10.0f;
            if (fabsf(dx) < 150.0f)      e->vx = -(float)e->face * 120.0f;   /* 太近就退 */
            else if (fabsf(dx) > 340.0f) e->vx =  (float)e->face * 90.0f;    /* 太远就靠 */
            else                         e->vx = 0.0f;
            e->x += e->vx * dt;
            if (e->fireCd <= 0.0f && fabsf(dx) < 520.0f && p->hp > 0) {
                float vx = p->x - e->x;
                float vy = dy;
                float len = (float)sqrt((double)(vx * vx + vy * vy)) + 0.001f;
                float ux = vx / len, uy = vy / len;
                float cs = 0.985f, sn = 0.174f;        /* ±10 度 */
                eproj_spawn(EP_BOLT, e->x + ux * 14.0f, e->y - e->h * 0.55f,
                            (ux * cs - uy * sn) * 320.0f, (ux * sn + uy * cs) * 320.0f, 1, 2.6f);
                eproj_spawn(EP_BOLT, e->x + ux * 14.0f, e->y - e->h * 0.55f,
                            (ux * cs + uy * sn) * 320.0f, (-ux * sn + uy * cs) * 320.0f, 1, 2.6f);
                e->fireCd = 2.4f;
                fx_burst(e->x + ux * 16.0f, e->y - e->h * 0.55f, 5, 0x00C090FFu, 130.0f);
            }
            if (e->x < 20.0f) e->x = 20.0f;
            if (e->x > g_room->width - 20.0f) e->x = g_room->width - 20.0f;
            break;

        default: /* E_WRAITH 巡逻兵 */
            if (fabsf(dx) < 300.0f && p->hp > 0) {
                e->face = (dx > 0.0f) ? 1 : -1;
                e->vx = (float)e->face * 90.0f;
            } else {
                if (e->x > e->homeX + 130.0f) e->face = -1;
                if (e->x < e->homeX - 130.0f) e->face = 1;
                e->vx = (float)e->face * 60.0f;
            }
            e->x += e->vx * dt;
            if (e->x > e->homeX + 260.0f) { e->x = e->homeX + 260.0f; e->face = -1; }
            if (e->x < e->homeX - 260.0f) { e->x = e->homeX - 260.0f; e->face = 1; }
            break;
        }

        /* 与玩家接触: 造成伤害 */
        if (p->hp > 0 &&
            col_overlap(p->x - p->w * 0.5f, p->y - p->h, p->w, p->h,
                        e->x - e->w * 0.5f, e->y - e->h, e->w, e->h)) {
            player_hurt(1, (dx > 0.0f) ? 1 : -1);
        }
    }
}

/* ---------------- 绘制: 六种轮廓各不相同 ---------------- */
static void draw_wraith(float bx, float by, float H, float t)
{
    float pk[14];
    float bob = (float)sin((double)t) * 3.0f;
    unsigned int body = 0x00282A4Eu;
    pk[0]  = bx - H * 0.30f; pk[1]  = by - 1.0f;
    pk[2]  = bx - H * 0.18f; pk[3]  = by - H * 0.46f + bob;
    pk[4]  = bx - H * 0.10f; pk[5]  = by - H * 0.74f + bob;
    pk[6]  = bx;             pk[7]  = by - H * 0.80f + bob;
    pk[8]  = bx + H * 0.10f; pk[9]  = by - H * 0.74f + bob;
    pk[10] = bx + H * 0.18f; pk[11] = by - H * 0.46f + bob;
    pk[12] = bx + H * 0.30f; pk[13] = by - 1.0f;
    gfx_poly(pk, 7, body, 250);
    /* 长矛 */
    gfx_line(bx + H * 0.16f, by - H * 0.10f, bx + H * 0.46f, by - H * 0.66f, 2.5f, 0x00786A50u, 220);
    gfx_circle(bx + H * 0.48f, by - H * 0.70f, 2.5f, 0x00C8B080u, 235);
    /* 兜帽阴影里的眼 */
    gfx_glow(bx, by - H * 0.62f + bob, H * 0.28f, 0x009070E0u, 70);
    gfx_circle(bx - H * 0.05f, by - H * 0.66f + bob, H * 0.030f, 0x00FFC8FFu, 255);
    gfx_circle(bx + H * 0.05f, by - H * 0.66f + bob, H * 0.030f, 0x00FFC8FFu, 255);
}

static void draw_servant(float bx, float by, float H, float t)
{
    float pk[12];
    float bob = (float)sin((double)t) * 2.0f;
    unsigned int body = 0x00322648u;
    pk[0]  = bx - H * 0.24f; pk[1]  = by - H * 0.14f + bob;
    pk[2]  = bx - H * 0.30f; pk[3]  = by - H * 0.02f;
    pk[4]  = bx + H * 0.30f; pk[5]  = by - H * 0.02f;
    pk[6]  = bx + H * 0.24f; pk[7]  = by - H * 0.14f + bob;
    pk[8]  = bx + H * 0.14f; pk[9]  = by - H * 0.66f + bob;
    pk[10] = bx - H * 0.14f; pk[11] = by - H * 0.66f + bob;
    gfx_poly(pk, 6, body, 255);
    gfx_rect_a(bx - H * 0.30f, by - H * 0.06f, H * 0.60f, H * 0.05f, 0x00120E1Cu, 220);
    gfx_line(bx - H * 0.07f, by - H * 0.66f + bob, bx, by - H * 0.80f + bob, 3.5f, 0x009A8A5Au, 230);
    gfx_line(bx + H * 0.07f, by - H * 0.66f + bob, bx, by - H * 0.80f + bob, 3.5f, 0x009A8A5Au, 230);
    gfx_glow(bx, by - H * 0.34f + bob, H * 0.30f, 0x00E0A050u, 120);
    gfx_circle(bx - H * 0.06f, by - H * 0.38f + bob, H * 0.035f, 0x00FFE0A0u, 255);
    gfx_circle(bx + H * 0.06f, by - H * 0.38f + bob, H * 0.035f, 0x00FFE0A0u, 255);
    gfx_line(bx, by - H * 0.30f, bx + (float)sin((double)t) * H * 0.10f,
             by - H * 0.10f, 3.0f, 0x00806A40u, 200);
}

static void draw_archer(float bx, float by, float H, float t, int face, float charge)
{
    float pk[8];
    unsigned int body = 0x002A3050u;
    float bob = (float)sin((double)t * 0.7f) * 1.5f;
    float f = (float)face;
    pk[0] = bx - H * 0.16f; pk[1] = by - H * 0.72f + bob;
    pk[2] = bx + H * 0.16f; pk[3] = by - H * 0.72f + bob;
    pk[4] = bx + H * 0.26f; pk[5] = by - 1.0f;
    pk[6] = bx - H * 0.26f; pk[7] = by - 1.0f;
    gfx_poly(pk, 4, body, 255);
    gfx_circle(bx, by - H * 0.80f + bob, H * 0.10f, 0x001A1E34u, 255);
    gfx_circle(bx + f * H * 0.03f, by - H * 0.80f + bob, H * 0.025f, 0x00FFD8A0u, 255);
    /* 弓: 一段弧 + 一根弦 */
    {
        float cx2 = bx + f * H * 0.22f;
        float cy2 = by - H * 0.52f;
        float r = H * 0.30f;
        float ang;
        for (ang = -1.1f; ang < 1.1f; ang += 0.18f) {
            float a1 = ang, a2 = ang + 0.18f;
            gfx_line(cx2 + f * (float)cos((double)a1) * r * 0.55f, cy2 + (float)sin((double)a1) * r,
                     cx2 + f * (float)cos((double)a2) * r * 0.55f, cy2 + (float)sin((double)a2) * r,
                     2.5f, 0x00C8B080u, 230);
        }
        gfx_line(cx2 + f * (float)cos((double)-1.1) * r * 0.55f, cy2 + (float)sin((double)-1.1) * r,
                 cx2 + f * (float)cos((double)1.1) * r * 0.55f, cy2 + (float)sin((double)1.1) * r,
                 1.5f, 0x00887A60u, 180);
        if (charge > 0.0f) {
            gfx_glow(cx2, cy2, 20.0f, 0x00E0E8FFu, (int)(140 * charge));
            gfx_line(cx2 - f * 10.0f, cy2, cx2 + f * 14.0f, cy2, 2.5f, 0x00FFFFFFu, (int)(240 * charge));
        }
    }
}

static void draw_flyer(float bx, float by, float H, float t)
{
    float r = H * 0.30f;
    float wing = (float)sin((double)(t * 9.0f));
    float ang;
    gfx_line(bx - r * 0.8f, by - H * 0.55f, bx - r * 2.0f, by - H * 0.75f + wing * 6.0f, 3.0f, 0x00605080u, 170);
    gfx_line(bx + r * 0.8f, by - H * 0.55f, bx + r * 2.0f, by - H * 0.75f - wing * 6.0f, 3.0f, 0x00605080u, 170);
    gfx_circle(bx, by - H * 0.55f, r * 1.25f, 0x009060E0u, 40);
    gfx_circle(bx, by - H * 0.55f, r, 0x003A2A5Cu, 250);
    for (ang = 0.0f; ang < 6.28f; ang += 0.9f) {
        gfx_line(bx + (float)cos((double)ang) * r, by - H * 0.55f + (float)sin((double)ang) * r,
                 bx + (float)cos((double)ang) * r * 1.7f,
                 by - H * 0.55f + (float)sin((double)ang) * r * 1.7f,
                 2.5f, 0x008070B0u, 220);
    }
    gfx_circle(bx - r * 0.30f, by - H * 0.60f, r * 0.22f, 0x00FFE0FFu, 255);
    gfx_circle(bx + r * 0.30f, by - H * 0.60f, r * 0.22f, 0x00FFE0FFu, 255);
    gfx_glow(bx, by - H * 0.58f, r * 2.0f, 0x00A070E0u, 60);
}

static void draw_crawler(float bx, float by, float H, float t)
{
    float w = H * 1.6f;
    float leg = (float)sin((double)(t * 14.0f)) * 3.0f;
    int k;
    for (k = 0; k < 4; k++) {
        float lx = bx - w * 0.32f + (float)k * w * 0.21f;
        gfx_line(lx, by - H * 0.45f, lx + ((k % 2) ? leg : -leg), by, 2.5f, 0x002A2438u, 230);
    }
    gfx_circle(bx, by - H * 0.45f, H * 0.55f, 0x00362E4Au, 250);
    gfx_circle(bx, by - H * 0.48f, H * 0.42f, 0x004A3E62u, 120);
    for (k = -2; k <= 2; k++) {
        gfx_line(bx + (float)k * H * 0.18f, by - H * 0.75f,
                 bx + (float)k * H * 0.18f, by - H * 1.05f, 2.5f, 0x00807AA8u, 210);
    }
    gfx_glow(bx, by - H * 0.40f, H * 0.5f, 0x00C05080u, 60);
    gfx_circle(bx - H * 0.14f, by - H * 0.42f, H * 0.06f, 0x00FFB090u, 255);
    gfx_circle(bx + H * 0.14f, by - H * 0.42f, H * 0.06f, 0x00FFB090u, 255);
}

/* 魔法飞虫: 小蛾子 —— 两片扇动的薄翅 + 发光的腹部 + 两根触角 */
static void draw_magicfly(float bx, float by, float H, float t)
{
    float r = H * 0.26f;
    float wing = (float)sin((double)(t * 13.0f));
    float cy2 = by - H * 0.45f;
    /* 薄翅: 半透明, 会扇 */
    gfx_poly(NULL, 0, 0, 0);
    gfx_line(bx, cy2 - r * 0.2f, bx - r * 2.3f, cy2 - r * (1.5f + wing * 0.7f), 3.5f, 0x008070C0u, 130);
    gfx_line(bx, cy2 - r * 0.2f, bx + r * 2.3f, cy2 - r * (1.5f + wing * 0.7f), 3.5f, 0x008070C0u, 130);
    gfx_line(bx, cy2, bx - r * 2.0f, cy2 + r * (1.1f + wing * 0.5f), 2.5f, 0x00605890u, 110);
    gfx_line(bx, cy2, bx + r * 2.0f, cy2 + r * (1.1f + wing * 0.5f), 2.5f, 0x00605890u, 110);
    /* 身体 */
    gfx_circle(bx, cy2, r, 0x002E2450u, 250);
    gfx_circle(bx, cy2 + r * 0.5f, r * 0.55f, 0x00D0A0FFu, 200);
    gfx_glow(bx, cy2 + r * 0.5f, r * 2.2f, 0x00A070FFu, 110);
    /* 触角 */
    gfx_line(bx - r * 0.3f, cy2 - r * 0.8f, bx - r * 0.8f, cy2 - r * 1.9f, 1.5f, 0x008070A0u, 220);
    gfx_line(bx + r * 0.3f, cy2 - r * 0.8f, bx + r * 0.8f, cy2 - r * 1.9f, 1.5f, 0x008070A0u, 220);
    /* 复眼 */
    gfx_circle(bx - r * 0.35f, cy2 - r * 0.3f, r * 0.20f, 0x00FFE8FFu, 255);
    gfx_circle(bx + r * 0.35f, cy2 - r * 0.3f, r * 0.20f, 0x00FFE8FFu, 255);
}

void enemy_draw(void)
{
    int i;
    float cx = cam_x(), cy = cam_y();
    for (i = 0; i < g_enemyCount; i++) {
        Enemy* e = &g_enemies[i];
        float bx, by, H, t;
        if (!e->alive) continue;
        bx = e->x - cx;
        by = e->y - cy;
        H  = e->h;
        t  = g_time * 3.0f + (float)i;

        gfx_circle(bx, by + 2.0f, H * 0.30f, 0x00000000u, 110);

        switch (e->type) {
        case E_SERVANT: draw_servant(bx, by, H, t); break;
        case E_ARCHER:  draw_archer(bx, by, H, t, e->face, (e->state == 1) ? 1.0f : 0.0f); break;
        case E_FLYER:   draw_flyer(bx, by, H, t); break;
        case E_CRAWLER: draw_crawler(bx, by, H, t); break;
        case E_MAGICFLY: draw_magicfly(bx, by, H, t); break;
        default:        draw_wraith(bx, by, H, t); break;
        }

        /* 受击白闪 */
        if (e->hurt > 0.0f)
            gfx_rect_a(bx - e->w * 0.5f, by - e->h, e->w, e->h, 0x00FFFFFFu, 70);

        /* 血条(受伤后才显示) */
        if (e->hp < e->hpMax) {
            gfx_rect(bx - H * 0.34f, by - H - 16.0f, H * 0.68f, 4.0f, 0x00101420u);
            gfx_rect(bx - H * 0.34f, by - H - 16.0f,
                     H * 0.68f * (float)e->hp / (float)e->hpMax, 4.0f, 0x00D05060u);
        }
    }
    eproj_draw();
}
