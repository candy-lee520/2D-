/* prj1: source file "prj1700.cpp"
   contains fx_burst(), fx_damage(), fx_step(), fx_draw()
   粒子与特效: 对象池(数组 + alive 标志), 全程不 malloc。
   火花/尘土/光点/伤害数字四类, 是"炫"的主要来源。
*/
#include "prj1a.h"
#include "prj1b.h"

static Particle pool[MAX_PARTICLE];
static int      poolCount = 0;
static DamageNum dmg[MAX_DAMAGE];
static int      dmgCount = 0;

void fx_clear(void)
{
    poolCount = 0;
    dmgCount = 0;
    memset(pool, 0, sizeof(pool));
    memset(dmg, 0, sizeof(dmg));
    g_shake = 0.0f;
    g_quake = 0.0f;
}

void fx_burst(float x, float y, int n, unsigned int c, float spd)
{
    int i;
    for (i = 0; i < n && poolCount < MAX_PARTICLE; i++) {
        Particle* p = &pool[poolCount++];
        float ang = rnd01() * 6.28318f;
        float v = spd * (0.35f + rnd01() * 0.9f);
        p->x = x; p->y = y;
        p->vx = (float)cos((double)ang) * v;
        p->vy = (float)sin((double)ang) * v - 40.0f;
        p->lifeMax = 0.35f + rnd01() * 0.5f;
        p->life = p->lifeMax;
        p->size = 1.5f + rnd01() * 2.5f;
        p->color = c;
        p->kind = (rnd01() < 0.25f) ? 2 : 0;
    }
}

void fx_ring_burst(float x, float y, int n, unsigned int c)
{
    int i;
    for (i = 0; i < n && poolCount < MAX_PARTICLE; i++) {
        Particle* p = &pool[poolCount++];
        float ang = 6.28318f * (float)i / (float)n;
        p->x = x; p->y = y;
        p->vx = (float)cos((double)ang) * 180.0f;
        p->vy = (float)sin((double)ang) * 180.0f;
        p->lifeMax = 0.35f;
        p->life = p->lifeMax;
        p->size = 2.0f;
        p->color = c;
        p->kind = 2;
    }
}

void fx_dust(float x, float y, int n)
{
    int i;
    for (i = 0; i < n && poolCount < MAX_PARTICLE; i++) {
        Particle* p = &pool[poolCount++];
        p->x = x + (rnd01() - 0.5f) * 18.0f;
        p->y = y;
        p->vx = (rnd01() - 0.5f) * 90.0f;
        p->vy = -30.0f - rnd01() * 50.0f;
        p->lifeMax = 0.30f + rnd01() * 0.25f;
        p->life = p->lifeMax;
        p->size = 2.0f + rnd01() * 2.0f;
        p->color = 0x008880A0u;
        p->kind = 1;
    }
}

void fx_damage(float x, float y, int v, unsigned int c)
{
    DamageNum* d;
    if (dmgCount >= MAX_DAMAGE) {
        /* 池满: 覆盖最老的一条 */
        memmove(&dmg[0], &dmg[1], sizeof(DamageNum) * (MAX_DAMAGE - 1));
        dmgCount = MAX_DAMAGE - 1;
    }
    d = &dmg[dmgCount++];
    d->x = x + (rnd01() - 0.5f) * 12.0f;
    d->y = y;
    d->vy = -90.0f;
    d->life = 0.75f;
    d->value = v;
    d->color = c;
}

void fx_shake(float amp)
{
    if (amp > g_shake) g_shake = amp;
}

void fx_hitstop(float t)
{
    if (t > g_hitstop) g_hitstop = t;
}

void fx_step(float dt)
{
    int i, j;
    for (i = 0; i < poolCount; i++) {
        Particle* p = &pool[i];
        p->life -= dt;
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        if (p->kind == 0) p->vy += 900.0f * dt;
        else if (p->kind == 1) p->vy += 120.0f * dt;
        else p->vy += 60.0f * dt;
        p->vx *= (1.0f - 2.2f * dt);
    }
    /* 压缩: 把死掉的粒子用队尾元素填掉 */
    for (i = 0, j = 0; i < poolCount; i++) {
        if (pool[i].life > 0.0f) {
            if (i != j) pool[j] = pool[i];
            j++;
        }
    }
    poolCount = j;

    for (i = 0; i < dmgCount; i++) {
        dmg[i].life -= dt;
        dmg[i].y += dmg[i].vy * dt;
        dmg[i].vy += 120.0f * dt;
    }
    for (i = 0, j = 0; i < dmgCount; i++) {
        if (dmg[i].life > 0.0f) {
            if (i != j) dmg[j] = dmg[i];
            j++;
        }
    }
    dmgCount = j;
}

void fx_draw(void)
{
    int i;
    float cx = cam_x(), cy = cam_y();
    wchar_t buf[16];
    for (i = 0; i < poolCount; i++) {
        Particle* p = &pool[i];
        float k = p->life / p->lifeMax;
        int a = (int)(k * 255.0f);
        if (a <= 4) continue;
        gfx_circle(p->x - cx, p->y - cy, p->size * (0.4f + k * 0.8f), p->color, a);
    }
    for (i = 0; i < dmgCount; i++) {
        DamageNum* d = &dmg[i];
        int a = (int)((d->life / 0.75f) * 255.0f);
        if (a <= 10) continue;
        swprintf(buf, 16, L"%d", d->value);
        gfx_text_c((int)(d->x - cx), (int)(d->y - cy), buf, 20,
                   (a > 128) ? d->color : dim_color(d->color, 0.7f), 1);
    }
}
