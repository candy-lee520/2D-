/* prj1: source file "prj1900.cpp"
   contains functions in common use —— 公用小工具
   (对应任务书附录2 中 task1900.c 的 pause/clrscr/YesOrNo/newline 等公开函数)
*/
#include "prj1a.h"
#include "prj1b.h"

/* 线性同余随机数, 自己实现以保证"同一种子得到同一局" */
static unsigned int g_seed = 20261214u;

int clamp_i(int v, int a, int b)
{
    if (v < a) return a;
    if (v > b) return b;
    return v;
}

float clampf(float v, float a, float b)
{
    if (v < a) return a;
    if (v > b) return b;
    return v;
}

float lerpf(float a, float b, float t)
{
    return a + (b - a) * t;
}

float rnd01(void)
{
    g_seed = g_seed * 1103515245u + 12345u;
    return (float)((g_seed >> 8) & 0xFFFF) / 65535.0f;
}

int rnd_i(int a, int b)
{
    if (b <= a) return a;
    return a + (int)(rnd01() * (float)(b - a + 1));
}

unsigned int mix_color(unsigned int a, unsigned int b, float t)
{
    int r0 = (a >> 16) & 0xFF, g0 = (a >> 8) & 0xFF, bl0 = a & 0xFF;
    int r1 = (b >> 16) & 0xFF, g1 = (b >> 8) & 0xFF, bl1 = b & 0xFF;
    int r = (int)(r0 + (r1 - r0) * t);
    int g = (int)(g0 + (g1 - g0) * t);
    int bb = (int)(bl0 + (bl1 - bl0) * t);
    return ((unsigned int)r << 16) | ((unsigned int)g << 8) | (unsigned int)bb;
}

unsigned int dim_color(unsigned int c, float k)
{
    int r = (int)(((c >> 16) & 0xFF) * k);
    int g = (int)(((c >> 8) & 0xFF) * k);
    int b = (int)((c & 0xFF) * k);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    return ((unsigned int)r << 16) | ((unsigned int)g << 8) | (unsigned int)b;
}

/* 把记录名(UTF-8 或纯 ASCII)转成宽字符供 GDI 输出; 用环形缓冲, 便于一条语句里多次调用 */
const wchar_t* wide_of(const char* s)
{
    static wchar_t ring[8][64];
    static int pos = 0;
    wchar_t* out;
    int n;
    out = ring[pos];
    pos = (pos + 1) % 8;
    if (!s) { out[0] = 0; return out; }
    n = MultiByteToWideChar(CP_UTF8, 0, s, -1, out, 63);
    if (n <= 0) { out[0] = 0; return out; }
    out[63] = 0;
    return out;
}

void set_msg(const wchar_t* s)
{
    int i;
    if (!s) { g_msg[0] = 0; return; }
    for (i = 0; i < 95 && s[i]; i++) g_msg[i] = s[i];
    g_msg[i] = 0;
    g_msgTimer = 180;         /* 提示停留约 3 秒 */
}

/* 任务书附录2 的公开函数, 保留同名同义, 便于与参考程序对照 */
void newline(int n)
{
    (void)n;
}

void clrscr(void)
{
    (void)0;
}

void pause(void)
{
    (void)0;
}

int YesOrNo(void)
{
    return TRUE;
}
