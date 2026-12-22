/* prj1: head file "prj1a.h"
   《终焉之境》THE ENDING LANDS
   程序设计基础综合实践  ——  所有类型定义、符号常量、全局变量声明
   注意: 本工程使用 .cpp 扩展名编译（结构化的 C 风格代码）。
*/
#ifndef PRJ1A_SOFTW05
#define PRJ1A_SOFTW05

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ---------- 符号常量定义 ---------- */
#define TRUE  1
#define FALSE 0

#define SCR_W        1280          /* 逻辑分辨率宽 */
#define SCR_H        720           /* 逻辑分辨率高 */
#define ROOM_MAX     3             /* 房间总数 */
#define MAX_RECORD   10            /* 档案记录上限 */
#define MAX_PLATFORM 40            /* 单房间平台数上限 */
#define MAX_ENEMY    10            /* 单房间敌人上限 */
#define MAX_PARTICLE 480           /* 粒子池容量 */
#define MAX_DAMAGE   40            /* 伤害数字池容量 */
#define MAX_KEY      256

#define GRAVITY      1900.0f       /* 重力加速度 px/s^2 */
#define JUMP_V       (-700.0f)     /* 跳跃初速度(最高点约 129px, 约 2 个身位) */
#define RUN_SPEED    330.0f        /* 水平最大速度 */
#define RUN_ACCEL    3900.0f       /* 水平加速度(约 0.08s 到满速) */
#define DASH_SPEED   820.0f        /* 冲刺速度 */
#define DASH_TIME    0.18f         /* 冲刺持续 */
#define DASH_CD      0.45f         /* 冲刺冷却 */
#define DASH_IFRAME  0.10f         /* 冲刺无敌时间 */
#define POGO_V       (-545.0f)     /* 下劈命中后的弹起速度(弹起约 78px) */
#define DIVE_VX      430.0f        /* 下劈突进: 水平分量 */
#define DIVE_VY      640.0f        /* 下劈突进: 垂直分量 */
#define DIVE_TIME    0.90f         /* 下劈突进最长持续(落地/命中即结束) */
#define ATK_BOX_W    56.0f         /* 攻击判定框宽 */
#define ATK_BOX_H    42.0f         /* 攻击判定框高 */
#define ATK_WINDUP   0.05f         /* 前摇 */
#define ATK_ACTIVE   0.08f         /* 命中窗 */
#define ATK_RECOVER  0.10f         /* 后摇 */

/* 上挑(W + J): 一段独立于四段连击的挑空技。
   自身带一小段向上位移, 命中把小怪挑到空中并让它短时间内无法行动; BOSS 不吃击飞。 */
#define UPPER_WINDUP  0.06f        /* 前摇: 微微下蹲蓄力 */
#define UPPER_ACTIVE  0.12f        /* 命中窗 */
#define UPPER_RECOVER 0.22f        /* 后摇: 比普通一段长, 不许无脑连按 */
#define UPPER_DMG     4            /* 伤害: 和第三段持平 */
#define UPPER_LIFT    (-430.0f)    /* 上挑起手时自己的上升速度(平滑收到 0, 约 34px) */
#define UPPER_LAUNCH  (-760.0f)    /* 小怪被挑飞的初速度(约 152px 高) */
#define UPPER_LAUNCH_T 0.85f       /* 击飞/无法行动的时间 */
#define UPPER_TAP     0.16f        /* W 按下后还能和 J 拼成上挑的时间窗 */
#define UPPER_RISE    0.16f        /* 上升段时长: 速度在这段时间里平滑收到 0 */

/* ---------- 界面状态 ---------- */
#define S_MENU    0
#define S_PLAY    1
#define S_PAUSE   2
#define S_MAP     3
#define S_LOG     4
#define S_RESULT  5
#define S_HELP    6
#define S_STATS   7
#define S_RANK    8
#define S_CUT     9               /* 漫画过场: 进 BOSS 关之前 */
#define S_TALK    10              /* 场景互动: 触碰书本/石碑时的剧情对话与选择 */

/* ---------- 游戏结果 ---------- */
#define R_DEAD    0
#define R_WIN     1

/* ---------- 敌人类型(对应"敌人图鉴"里适配本作的几只) ---------- */
#define E_WRAITH  0                /* 巡逻兵: 地面巡逻, 靠近就追 */
#define E_SERVANT 1                /* 钟仆: 钟形, 见人就冲 */
#define E_ARCHER  2                /* 射手: 地面远程, 丢骨刺 */
#define E_FLYER   3                /* 尖刺飞虫: 空中游弋 + 俯冲 */
#define E_CRAWLER 4                /* 爬行者: 贴地高速突进 */
#define E_MAGICFLY 5               /* 魔法飞虫: 空中远程, 双发魔弹 */
#define E_TYPE_N  6

/* ---------- 敌人投射物 ---------- */
#define MAX_EPROJ 24
#define EP_SPIKE  0                /* 骨刺: 直线飞出, 略微下坠 */
#define EP_ORB    1                /* 光球: 缓慢追人 */
#define EP_BOLT   2                /* 魔弹: 直线快弹 */

/* ---------- BOSS 状态机 ---------- */
#define B_IDLE    0
#define B_WINDUP  1
#define B_DASH    2
#define B_RECOVER 3
#define B_THROW   4
#define B_WAVE    5
#define B_DEAD    6
#define B_TRANS   7                /* 阶段切换的过场: 双方都无敌、不出招 */
#define B_BELL    8                /* 巨钟降临: 钟落下+BOSS 飞起融合, 双方都不能攻击 */
#define B_RITE    9                /* 融合后空中大招: BOSS 无敌, 大范围远程轰炸 */
#define B_SUMMON  10               /* 各阶段的"招牌技": 地面预警柱 / 落雷 / 旋涡弹幕 / 地裂 / 召唤 */
#define B_PULL    11               /* 引力拉扯: 把玩家往钟身上拽, 收尾接一记重砸 */
#define BELL_H    230.0f           /* 巨钟高度(像素) */

/* BOSS 弹幕类型(定义在 prj1400.cpp, 自检里要按类型数个数) */
#define BPROJ_BLADE  0             /* 回旋刃: 飞出再加速飞回 */
#define BPROJ_WAVE   1             /* 贴地冲击波: 只能跳起来躲 */
#define BPROJ_RITE   2             /* 虚空弹: 直线放射 */
#define BPROJ_BOUNCE 3             /* 弹跳虚空球: 落地/台阶上弹一次 */
#define BPROJ_PILLAR 4             /* 地面预警柱: 先亮预警, 再炸开 */
#define BPROJ_FALL   5             /* 天降落雷: 从画面上方砸下来 */
#define BPROJ_FISSURE 6            /* 地裂: 沿地面朝玩家方向一路裂开 */

/* BOSS 出招编号(招式权重表用) */
#define BATK_DASH   0
#define BATK_THROW  1
#define BATK_WAVE   2
#define BATK_PILLAR 3
#define BATK_FALL   4
#define BATK_SPIRAL 5
#define BATK_BOUNCE 6              /* 单放一轮弹跳球(大招里的零件, 自检也用它) */
#define BATK_FISSURE 7             /* 地裂: 沿地面朝玩家裂过去 */
#define BATK_PULL   8              /* 引力拉扯: 把玩家拽向钟身, 再一记重砸 */
#define BATK_WAVE3  9              /* 三重冲击波: 两侧各三道, 必须连跳 */
#define BATK_MINION 10             /* 召唤钟仆 / 飞虫 */
#define BATK_MAX    11

/* ---------- 转场演出 (prj1130.cpp) ---------- */
#define TRANS_BLACK 0              /* 黑幕淡出 -> 执行动作 -> 由 g_fade 淡入 */
#define TRANS_WIPE  1              /* 幕帘横扫: 覆盖 -> 执行动作 -> 撤开露出新场景 */
#define ACT_NONE        0
#define ACT_NEXT_ROOM   1          /* 幕帘全遮后执行的动作: 进入下一房间 */

/* ---------- 数据表: 档案记录 ---------- */
typedef struct tagRecord {
    char  name[24];      /* 旅人代号 */
    char  date[16];      /* 记录日期 */
    int   slot;          /* 存档槽 1~3 */
    int   deaths;        /* 本局死亡次数 */
    int   time_s;        /* 用时(秒) */
    int   kill;          /* 击杀数 */
    int   hits;          /* 命中次数 */
    int   hits_taken;    /* 受击次数 */
    int   room_best;     /* 抵达房间 1~3 */
    int   score;         /* 综合得分 */
    int   valid;         /* 逻辑删除标记: 1 有效 / 0 已删 */
} Record;

/* 档案库(顺序表) */
typedef struct tagArchive {
    Record rec[MAX_RECORD];
    int    count;        /* 实际记录数 */
    int    used;         /* 占用槽位 */
    char   path[80];     /* 当前档案库文件名 */
    int    opened;       /* 是否已打开 */
} Archive;

/* ---------- 几何与实体 ---------- */
typedef struct tagPlatform {
    float x, y, w, h;
    int   oneway;        /* 1 = 单向平台(只从上方站立) */
    int   kind;          /* 0 石台 1 钟柱 2 断桥 */
} Platform;

typedef struct tagPlayer {
    float x, y;          /* 脚底中心 */
    float vx, vy;
    float w, h;
    int   face;          /* 1 右 / -1 左 */
    int   onGround;
    int   jumpHold;      /* 是否仍按住跳 */
    float jumpTimer;
    float dashTimer;     /* 剩余冲刺时间 */
    float diveTimer;     /* 下劈突进剩余时间 */
    float dashBuf;       /* 冲刺输入缓冲: 冷却结束前按下也算数 */
    float jumpBuf;       /* 跳跃缓冲: 落地前按下的空格 */
    float dropTimer;     /* 下下穿平台: 这段时间忽略薄平台 */
    float downTap;       /* 记第一次下键的时间窗 */
    float dashCd;        /* 冲刺冷却 */
    float iframe;        /* 无敌时间 */
    float atkTimer;      /* 攻击动画计时 */
    float atkTotal;      /* 本段挥砍的总时长 */
    int   atkPhase;      /* 0 无 1 前摇 2 命中 3 后摇 */
    int   atkDown;       /* 1 = 下劈 */
    int   atkUp;         /* 1 = 上挑(W+J) */
    float upTap;         /* W 按下后的上挑拼接窗口 */
    float upRiseT;       /* 上挑上升段剩余时间(速度平滑收到 0) */
    int   upUsed;        /* 本次腾空是否已经用掉上挑的抬升(落地才恢复) */
    int   atkStage;      /* 当前是第几段(0~3) */
    int   comboStep;     /* 连段进度: 刚打完第几段 */
    float comboTimer;    /* 连段窗口剩余时间 */
    float lungeTimer;    /* 挥砍前冲剩余时间 */
    float lungeVx;       /* 挥砍前冲速度 */
    int   airCombo;      /* 空中连段: 0 未用 1 进行中 2 已用完(落地才恢复) */
    int   hp, hpMax;
    int   soul;          /* 回响(能量) */
    float coyote;        /* 土狼时间 */
    int   skill;         /* 已习得技能: 1 蓄力斩  2 二段跳 (位或) */
    int   airJump;       /* 空中还能再跳几次(二段跳) */
    int   charging;      /* 正在按住 K 蓄力 */
    float chargeT;       /* 已经蓄力多久 */
    float windFx;        /* 二段跳风环特效计时 */
    float waveFx;        /* 蓄力斩冲击环特效计时 */
    float deadTimer;
    float trailX[8], trailY[8];
    int   trailHead;
} Player;

typedef struct tagEnemy {
    float x, y, vx, vy;
    float w, h;
    int   type;
    int   alive;
    int   hp, hpMax;
    int   face;
    float hurt;          /* 受击闪白 */
    float atkCd;
    float homeX;
    int   state;         /* 0 巡逻/游弋 1 蓄力或俯冲 */
    float timer;
    float fireCd;        /* 远程攻击冷却 */
    float launchT;       /* 被上挑击飞的剩余时间(这段时间不行动、不攻击) */
    float launchHomeY;   /* 被挑飞那一刻的高度, 浮空结束回到这里 */
    float baseY;         /* 浮空单位的基准高度 */
    float aimX, aimY;    /* 预瞄方向 */
} Enemy;

typedef struct tagEProj {
    int   active;
    int   type;
    int   dmg;
    float x, y, vx, vy;
    float life;
    float t;
} EProj;

typedef struct tagParticle {
    float x, y, vx, vy;
    float life, lifeMax;
    float size;
    unsigned int color;
    int   kind;          /* 0 火花 1 尘土 2 光点 */
} Particle;

typedef struct tagDamageNum {
    float x, y, vy;
    float life;
    int   value;
    unsigned int color;
} DamageNum;

typedef struct tagRoom {
    char  name[32];
    char  sub[48];
    float width, height;
    int   plCount;
    Platform pl[MAX_PLATFORM];
    int   enCount;
    struct tagSpawn { int type; float x, y; } en[MAX_ENEMY];
    float spawnX, spawnY;      /* 玩家出生点 */
    float exitX;               /* 出口 x, 抵达后进入下一房间 */
    int   next;                /* 下一房间编号, -1 表示终点 */
    unsigned int skyTop, skyBot;   /* 天空渐变 */
    int   hasBoss;
    int   dark;
} Room;

/* ---------- BOSS 守钟人 ---------- */
typedef struct tagBoss {
    float x, y, vx, vy;
    float w, h;
    int   hp, hpMax;
    int   hpMark2, hpMark3;  /* 进入二/三阶段的血量线(三段血量不等长) */
    int   alive;
    int   phase;         /* 1 ~ 3 */
    int   state;         /* B_IDLE ... B_DEAD */
    float timer;
    int   face;
    float hurt;
    float glow;
    int   dashCount;     /* P3 连刺计数 */
    float contactCd;
    int   beaten;
    float flash;         /* 变身后的白光, 用于过场 */
    int   invuln;        /* 1 = BOSS 无敌(巨钟过场 / 空中大招期间) */
    float bellX, bellY;  /* 巨钟中心的世界坐标(过场期间缓缓下降) */
    float bellFade;      /* 落地后巨钟沉入地面的淡出进度 0~1 */
    int   riteWave;      /* 空中大招已放出的波次 */
    float quakeT;        /* 巨钟砸地后的余震剩余时间(震屏) */
    int   lastAtk;       /* 上一次出的招(避免连着放同一招) */
    int   sumKind;       /* B_SUMMON 的招式分支: BATK_PILLAR / BATK_FALL / BATK_SPIRAL */
    int   sumCount;      /* B_SUMMON 已放出的波数 */
    float hoverT;        /* 三阶段悬浮相位 */
    int   rage;          /* 狂化: 三阶段血量 <20% 或二阶段 <15% 时攻速翻上去 */
    float pullT;         /* 引力拉扯剩余时间(把玩家往钟身上拽) */
    int   rite2;         /* 三阶段半血时的第二次空中大招是否已放 */
} Boss;

/* ---------- 全局变量声明 (定义在 prj1030.cpp) ---------- */
extern int    g_state;          /* 当前界面状态 */
extern int    g_running;        /* 主循环开关 */
extern float  g_time;           /* 累计时间(秒) */
extern float  g_fade;           /* 转场黑幕 0~1 */
extern float  g_shake;
extern float  g_quake;          /* 低频震屏幅度(巨钟砸地那种"大地在晃") */
extern float  g_hitstop;
extern int    g_difficulty;     /* 自适应难度: -1 简单 0 普通 1 困难 */
extern int    g_bossHpBonus;    /* BOSS 血量加成(百分比) */
extern int    g_extraHp;        /* 额外血量上限 */
extern int    g_result;         /* R_DEAD / R_WIN */
extern int    g_menuSel;
extern int    g_pauseSel;
extern int    g_logSel;
extern int    g_logMode;        /* 档案界面子模式 */
extern int    g_logCursor;
extern int    g_rankBy;         /* 排行榜排序键 */
extern char   g_input[32];      /* 文本输入缓冲 */
extern int    g_inputLen;
extern int    g_inputOn;        /* 是否正在输入 */
extern int    g_msgTimer;
extern wchar_t g_msg[96];       /* 顶部提示 */
extern Archive g_archive;
extern Room   g_rooms[ROOM_MAX];
extern Room*  g_room;
extern int    g_roomIndex;
extern Player g_player;
extern Enemy  g_enemies[MAX_ENEMY];
extern int    g_enemyCount;
extern Boss   g_boss;
extern int    g_deaths;
extern int    g_kills;
extern int    g_hitsDone;
extern int    g_parry;          /* 本局格挡成功的次数 */
extern int    g_hitsTaken;
extern float  g_runTime;        /* 本局用时 */
extern int    g_runSeed;
extern int    g_justStarted;
extern char   g_playerName[24];
extern int    g_storyOn;         /* 剧情内容开关: 漫画过场 + 场景互动。自动化验收时关掉 */
extern float  g_uiFade;          /* 全局界面淡入: 界面状态切换时从黑幕淡入 0~1 */
extern int    g_uiLastState;     /* 上一帧的界面状态, 供切换检测 */
extern float  g_pauseT0;         /* 进入暂停的时刻: 暂停界面压暗动画用 */
extern float  g_resultT0;        /* 进入结算的时刻: 结算界面逐行揭示动画用 */
extern int    g_transOn;         /* 转场幕帘是否正在播放 */
extern int    g_transKind;       /* TRANS_BLACK / TRANS_WIPE */
extern int    g_transAct;        /* 幕帘全遮后要执行的动作 */
extern float  g_transT;          /* 当前转场已播放时间(秒) */
extern int    g_dying;           /* 死亡演出是否进行中 */
extern float  g_deathT;          /* 死亡演出已播放时间(秒) */
extern float  g_bannerT;         /* 区域标题横幅剩余时间, 0 = 不显示 */
extern int    g_bannerRoom;      /* 横幅显示的房间号 */

#endif /* End of head file "prj1a.h" */

