/* prj1: head file "prj1b.h"
   《终焉之境》—— 只包含函数声明, 每条注明定义所在文件。
   每新增一个函数就在此加一行声明, 这是全工程唯一的接口约定。
*/
#ifndef PRJ1B_SOFTW05
#define PRJ1B_SOFTW05

#include "prj1a.h"

/* ---------- prj1900.cpp 公用函数 ---------- */
int          clamp_i(int v, int a, int b);
float        clampf(float v, float a, float b);
float        lerpf(float a, float b, float t);
float        rnd01(void);
int          rnd_i(int a, int b);
unsigned int mix_color(unsigned int a, unsigned int b, float t);
unsigned int dim_color(unsigned int c, float k);
int          YesOrNo(void);
void         newline(int n);
void         clrscr(void);
void         pause(void);
void         set_msg(const wchar_t* s);
const wchar_t* wide_of(const char* s);

/* ---------- prj1010.cpp 平台层: 窗口 / 位图 / 输入 / 计时 ---------- */
int    plat_init(HINSTANCE hInst);
void   plat_shutdown(void);
int    plat_pump(void);
unsigned int* plat_screen(void);
int    plat_w(void);
int    plat_h(void);
double plat_now(void);
void   plat_wait(double ms);      /* 精确等待: 高精度可等待定时器, 不受 Sleep 15.6ms 粒度影响 */
void   plat_present(void);
int    plat_vsync_on(void);
void   plat_toggle_fullscreen(void);
int    plat_is_fullscreen(void);
int    plat_fullscreen_test(const char* path);
void   plat_apply_saved_fullscreen(void);
int    key_down(int vk);
int    key_press(int vk);
int    key_press_game(int vk);
void   plat_game_consume(void);
int    plat_game_pending(void);
int    key_char(void);
void   plat_shake_window(float amp);
void   plat_shot(const char* path);
void   plat_set_key(int vk, int down);
void   plat_end_frame(void);
int    plat_load_png(const char* rel, int w, int h, unsigned int* dst);

/* ---------- prj1600.cpp 绘制基元与文字 ---------- */
void gfx_clear(unsigned int c);
void gfx_px(int x, int y, unsigned int c);
void gfx_rect(float x, float y, float w, float h, unsigned int c);
void gfx_rect_a(float x, float y, float w, float h, unsigned int c, int a);
void gfx_vgrad(float x, float y, float w, float h, unsigned int c0, unsigned int c1);
void gfx_circle(float cx, float cy, float r, unsigned int c, int a);
void gfx_ellipse(float cx, float cy, float rx, float ry, unsigned int c, int a);
void gfx_ring(float cx, float cy, float r0, float r1, unsigned int c, int a);
void gfx_line(float x0, float y0, float x1, float y1, float w, unsigned int c, int a);
void gfx_poly(float* pts, int n, unsigned int c, int a);
void gfx_glow(float cx, float cy, float r, unsigned int c, int a);
void gfx_diamond(float cx, float cy, float r, unsigned int c, int a);
void gfx_text(int x, int y, const wchar_t* s, int size, unsigned int c, int bold);
void gfx_text_c(int cx, int y, const wchar_t* s, int size, unsigned int c, int bold);
void gfx_text_r(int rx, int y, const wchar_t* s, int size, unsigned int c, int bold);
int  gfx_text_w(const wchar_t* s, int size, int bold);

/* ---------- prj1500.cpp 房间数据与房间图 ---------- */
void room_setup(void);
void room_load(int idx);
int  room_path_len(int from, int to);
int  room_next_of(int idx);
const char* room_node_name(int idx);
const wchar_t* room_name_w(int idx);

/* ---------- prj1210.cpp 碰撞 ---------- */
int col_overlap(float ax, float ay, float aw, float ah,
                float bx, float by, float bw, float bh);
int col_point_solid(float x, float y);
int col_move(Player* p, float dx, float dy);
int col_ground_at(Player* p);
int col_on_thin(Player* p);

/* ---------- prj1200.cpp 玩家 ---------- */
void player_new(float x, float y);
void player_step(float dt);
void player_draw(void);
void hero_pose(float bx, float by, float H, float sway);
void player_attack_box(float* hx, float* hy, float* hw, float* hh);
int  player_is_swinging(void);
void player_hurt(int dmg, int dir);

/* ---------- prj1300.cpp 敌人 ---------- */
void enemy_clear(void);
void enemy_spawn(int type, float x, float y);
void enemy_reset(void);
void enemy_step(float dt);
void enemy_draw(void);
int  enemy_count_alive(void);
void eproj_clear(void);
void eproj_step(float dt);
void eproj_draw(void);
void eproj_spawn(int type, float x, float y, float vx, float vy, int dmg, float life);

/* ---------- prj1400.cpp BOSS 守钟人 ---------- */
void boss_reset(void);
void boss_clear(void);
void boss_step(float dt);
void boss_draw(void);
void boss_draw_phase1(float bx, float by, float H, float t);
void boss_draw_phase2(float bx, float by, float H, float t);
void boss_draw_phase3(float bx, float by, float H, float t);
void boss_draw_bell(float bx, float by, float H, float t, float fade);  /* 巨钟: by = 钟口(底) */
int  boss_alive(void);
/* BOSS 弹幕/震屏的自检接口(只在 --mech 里用, 游戏逻辑本身不依赖它们) */
int  boss_proj_count(void);
int  boss_proj_type_count(int type);
int  boss_proj_bounced(void);
int  boss_force_summon(int kind);
float boss_quake(void);
int  boss_contact_dmg(void);
int  boss_proj_info(int idx, float* x, float* y, float* vx, float* vy,
                    float* warnLeft, int* type);

/* ---------- prj1700.cpp 粒子 / 特效 ---------- */
void fx_clear(void);
void fx_burst(float x, float y, int n, unsigned int c, float spd);
void fx_dust(float x, float y, int n);
void fx_damage(float x, float y, int v, unsigned int c);
void fx_ring_burst(float x, float y, int n, unsigned int c);
void fx_step(float dt);
void fx_draw(void);
void fx_shake(float amp);
void fx_hitstop(float t);

/* ---------- prj1120.cpp 相机与背景 ---------- */
void cam_follow(float dt);
void cam_set(float x, float y);
float cam_x(void);
float cam_y(void);
void bg_draw(void);
void fg_draw(void);
void title_bg(void);
float hashf(int i);

/* ---------- prj1100.cpp 游戏主循环 ---------- */
void game_new(int slot);
int  game_step(float dt);       /* 返回本帧推进了几步(0 = 这帧没走逻辑) */
void game_draw(void);
void game_finish(int result);
void game_respawn(void);
void game_enter_next_room(void);
void skill_learn(int sk);         /* 习得技能, 由 prj1050.cpp 的场景互动调用 */
void draw_world(void);

/* ---------- prj1020.cpp 界面 ---------- */
void menu_draw(void);
void menu_key(int vk);
void pause_draw(void);
void pause_key(int vk);
void map_draw(void);
void map_key(int vk);
void help_draw(void);
void help_key(int vk);
void result_draw(void);
void result_key(int vk);

/* ---------- prj1040.cpp 漫画过场(进 BOSS 关之前) ---------- */
int  cutscene_start(void);        /* 开始播放; 返回 1 = 已进入过场, 0 = 图片缺失不播 */
void cutscene_step(float dt);
void cutscene_draw(void);
void cutscene_key(int vk);

/* ---------- prj1050.cpp 场景互动: 书台 / 石碑 → 剧情对话与选择 → 习得技能 ---------- */
#define SK_CHARGE  1                          /* 蓄力斩: 按住 K 蓄力, 松开释放 */
#define SK_DJUMP   2                          /* 二段跳: 空中再按一次空格 */
#define CHARGE_MIN 0.30f                      /* 蓄力不足这么久松开 = 取消, 不斩 */
#define CHARGE_FULL 0.90f                     /* 蓄满的时间 */
void interact_reset(void);                    /* 新开一局: 清掉"已互动"标记 */
int  interact_step(void);                     /* 碰到书台/石碑就进入对话, 返回 1 = 已进入 */
void interact_draw(void);                     /* 画场景里的书台 / 石碑 */
void talk_step(float dt);
void talk_draw(void);
void talk_key(int vk);
void skill_draw_hud(void);                    /* 左上角: 已习得的技能 */

/* ---------- prj1800.cpp 档案系统 (7 项功能) ---------- */
void arc_init(void);
int  arc_open_new(void);
int  arc_open_old(void);
int  arc_add(Record* r);
int  arc_del_logic(int i);
int  arc_restore(int i);
int  arc_del_phys(int i);
int  arc_modify(int i, const char* name);
int  arc_query(const char* key, int* hit, int maxHit);
void arc_draw(void);
void arc_key(int vk);

/* ---------- prj1810.cpp 统计 ---------- */
void stat_overview(int* total, int* sumDeath, int* sumTime,
                   float* avgScore, float* hitRate, int* valid);
void stat_room_rate(float* rate);
void stat_score_seg(int* seg, int* total);
void stats_draw(void);
void stats_key(int vk);

/* ---------- prj1820.cpp 排序与排行榜 ---------- */
void sort_records(Record* arr, int n, int by);
void build_rank(Record* out, int* n, int by);
void rank_draw(void);
void rank_key(int vk);

/* ---------- prj1830.cpp 二进制文件读写 ---------- */
int file_exists(const char* path);
int file_save(const char* path, Archive* a);
int file_load(const char* path, Archive* a);
int file_backup(const char* path);

/* ---------- prj1030.cpp 全局数据与自适应难度 ---------- */
void data_init(void);
void diff_compute(void);

/* ---------- prj1130.cpp 转场演出: 幕帘 / 死亡演出 / 区域标题 / 界面淡入 ---------- */
void trans_start(int kind, int act);   /* 发起一次转场; kind = TRANS_BLACK / TRANS_WIPE */
void trans_step(float dt);             /* 推进转场; 全遮时执行挂起的动作 */
void trans_draw(void);                 /* 画幕帘(覆盖在所有内容之上) */
int  trans_busy(void);                 /* 转场进行中 = 世界应冻结 */
void death_start(void);                /* 玩家死亡: 开始演出(白闪 + 魂光 + 压暗) */
void death_step(float dt);             /* 推进死亡演出, 结束时自动 game_finish(R_DEAD) */
void death_draw(void);                 /* 死亡演出的全屏压暗与闪白 */
void death_cancel(void);               /* 重开一局时清掉演出状态 */
int  death_active(void);
void banner_show(int roomIdx);         /* 显示区域标题横幅(空洞骑士式) */
void banner_step(float dt);
void banner_draw(void);
const wchar_t* room_sub_w(int idx);    /* 区域副标题(宽字符), 地图界面也在用 */
void ui_fade_frame(float dt);          /* 主循环每帧调用: 检测界面切换并衰减淡入 */
void ui_fade_draw(void);               /* 主循环绘制后调用: 画界面切换的黑幕 */

#endif /* End of head file "prj1b.h" */






