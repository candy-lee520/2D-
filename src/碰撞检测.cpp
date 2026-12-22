/* prj1: source file "prj1210.cpp"
   contains col_overlap(), col_move(), col_ground_at()
   碰撞检测: 轴对齐包围盒(AABB) + 分轴移动 + 单向平台。
   三条特殊规则(手感相关, 答辩时讲得清):
     1) 上升阶段不做竖直碰撞 —— 跳上去不会被平台底"卡头"
     2) 下劈突进期间穿过所有薄平台(台阶/栈道), 一直落到地面才停
     3) 单向平台只在"下落且上一帧脚底还在平台顶之上"时接住
*/
#include "prj1a.h"
#include "prj1b.h"

int col_overlap(float ax, float ay, float aw, float ah,
                float bx, float by, float bw, float bh)
{
    return (ax < bx + bw) && (ax + aw > bx) && (ay < by + bh) && (ay + ah > by);
}

int col_point_solid(float x, float y)
{
    int i;
    for (i = 0; i < g_room->plCount; i++) {
        Platform* p = &g_room->pl[i];
        if (x >= p->x && x <= p->x + p->w && y >= p->y && y <= p->y + p->h)
            return TRUE;
    }
    return FALSE;
}

/* 厚平台 = 地面(高 70), 薄平台 = 台阶 / 栈道(高 16~24) */
static int is_floor(Platform* pl)
{
    return pl->h >= 60.0f;
}

/* 移动玩家并解决碰撞。返回 1 表示本帧落到地面 */
int col_move(Player* p, float dx, float dy)
{
    int i;
    int ground = 0;
    float left;
    float prevBottom = p->y;
    int diving = (p->diveTimer > 0.0f || p->dropTimer > 0.0f);
    int ascending = (dy < -1.0f);

    /* ---- X 轴 ---- */
    p->x += dx;
    left = p->x - p->w * 0.5f;
    for (i = 0; i < g_room->plCount; i++) {
        Platform* pl = &g_room->pl[i];
        if (pl->oneway) continue;                       /* 单向平台不挡横向 */
        if (!is_floor(pl)) continue;                    /* 薄台阶只从上面站, 侧面挡人太恶心 */
        if (diving && !is_floor(pl)) continue;          /* 下劈: 穿过薄平台 */
        if (ascending && p->y > pl->y) continue;        /* 上升: 已在平台高度里, 不再横推 */
        if (col_overlap(left, p->y - p->h, p->w, p->h, pl->x, pl->y, pl->w, pl->h)) {
            if (dx > 0.0f)      p->x = pl->x - p->w * 0.5f;
            else if (dx < 0.0f) p->x = pl->x + pl->w + p->w * 0.5f;
            left = p->x - p->w * 0.5f;
        }
    }
    /* 房间左右边界 */
    if (p->x - p->w * 0.5f < 0.0f)  p->x = p->w * 0.5f;
    if (p->x + p->w * 0.5f > g_room->width) p->x = g_room->width - p->w * 0.5f;
    left = p->x - p->w * 0.5f;

    /* ---- Y 轴: 只处理下落, 上升一律穿过 ---- */
    p->y += dy;
    if (dy > 0.0f) {
        for (i = 0; i < g_room->plCount; i++) {
            Platform* pl = &g_room->pl[i];
            if (diving && !is_floor(pl)) continue;      /* 下劈: 穿过薄平台, 直到地面 */
            if (prevBottom > pl->y + 2.0f) continue;   /* 只从上面接: 蹭到侧面/底面不吸附到顶面 */
            if (col_overlap(left, p->y - p->h, p->w, p->h, pl->x, pl->y, pl->w, pl->h)) {
                p->y = pl->y;
                ground = 1;
            }
        }
    }
    return ground;
}

/* 脚下 2px 是否有支撑(用于土狼时间与站立判定) */
int col_ground_at(Player* p)
{
    int i;
    float left = p->x - p->w * 0.5f;
    for (i = 0; i < g_room->plCount; i++) {
        Platform* pl = &g_room->pl[i];
        if (!col_overlap(left, p->y, p->w, 2.0f, pl->x, pl->y, pl->w, pl->h)) continue;
        if (p->y <= pl->y + 4.0f && p->y >= pl->y - 4.0f) return TRUE;
    }
    return FALSE;
}

/* 脚下踩的是不是薄平台(台阶/栈道) —— 用来决定能不能用"下下"穿下去 */
int col_on_thin(Player* p)
{
    int i;
    float left = p->x - p->w * 0.5f;
    for (i = 0; i < g_room->plCount; i++) {
        Platform* pl = &g_room->pl[i];
        if (is_floor(pl)) continue;
        if (!col_overlap(left, p->y, p->w, 2.0f, pl->x, pl->y, pl->w, pl->h)) continue;
        if (p->y <= pl->y + 4.0f && p->y >= pl->y - 4.0f) return TRUE;
    }
    return FALSE;
}
