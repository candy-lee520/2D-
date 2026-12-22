/* prj1: source file "prj1600.cpp"
   contains gfx_clear(), gfx_rect(), gfx_circle(), gfx_poly(), gfx_text() ...
   软件光栅层: 所有图形都是把像素写进内存位图, 支持 32 位 alpha 混合。
   EasyX 没有 alpha 混合, 这里自己实现 —— 这是本工程"使用技术"的要点之一。
*/
#include "prj1a.h"
#include "prj1b.h"

extern HDC g_memdc;

#define SCR_PIXELS (SCR_W * SCR_H)

/* 字体缓存: 按 (字号, 粗体) 复用 HFONT, 避免每帧创建 GDI 对象 */
#define FONT_CACHE 40
static HFONT g_fonts[FONT_CACHE];
static int   g_fontSize[FONT_CACHE];
static int   g_fontBold[FONT_CACHE];
static int   g_fontCount = 0;

static unsigned int* buf(void) { return plat_screen(); }

void gfx_px(int x, int y, unsigned int c)
{
    unsigned int* p;
    if (x < 0 || y < 0 || x >= SCR_W || y >= SCR_H) return;
    p = buf() + y * SCR_W + x;
    *p = c;
}

/* 单像素 alpha 混合: a 取 0~255 */
static void blend_px(int x, int y, unsigned int c, int a)
{
    unsigned int* p;
    unsigned int d;
    int r, g, b;
    if (a <= 0) return;
    if (x < 0 || y < 0 || x >= SCR_W || y >= SCR_H) return;
    if (a >= 255) { buf()[y * SCR_W + x] = c; return; }
    p = buf() + y * SCR_W + x;
    d = *p;
    r = (int)((c >> 16) & 0xFF); g = (int)((c >> 8) & 0xFF); b = (int)(c & 0xFF);
    r = (r * a + (int)((d >> 16) & 0xFF) * (255 - a)) >> 8;
    g = (g * a + (int)((d >> 8) & 0xFF) * (255 - a)) >> 8;
    b = (b * a + (int)(d & 0xFF) * (255 - a)) >> 8;
    *p = ((unsigned int)r << 16) | ((unsigned int)g << 8) | (unsigned int)b;
}

void gfx_clear(unsigned int c)
{
    unsigned int* p = buf();
    int i;
    for (i = 0; i < SCR_PIXELS; i++) p[i] = c;
}

void gfx_rect(float x, float y, float w, float h, unsigned int c)
{
    gfx_rect_a(x, y, w, h, c, 255);
}

/* 椭圆(地面光斑/冲击环用): 按行填充, ry 很小的时候就是一条压扁的光带 */
void gfx_ellipse(float cx, float cy, float rx, float ry, unsigned int c, int a)
{
    int y0, y1, j;
    if (rx <= 0.0f || ry <= 0.0f || a <= 0) return;
    y0 = (int)(cy - ry);
    y1 = (int)(cy + ry) + 1;
    if (y0 < 0) y0 = 0;
    if (y1 > SCR_H) y1 = SCR_H;
    for (j = y0; j < y1; j++) {
        float dy = ((float)j + 0.5f - cy) / ry;
        float k = 1.0f - dy * dy;
        float half;
        int x0, x1, i;
        if (k <= 0.0f) continue;
        half = rx * (float)sqrt((double)k);
        x0 = (int)(cx - half);
        x1 = (int)(cx + half) + 1;
        if (x0 < 0) x0 = 0;
        if (x1 > SCR_W) x1 = SCR_W;
        for (i = x0; i < x1; i++) blend_px(i, j, c, a);
    }
}

void gfx_rect_a(float x, float y, float w, float h, unsigned int c, int a)
{
    int x0, y0, x1, y1, i, j;
    if (a <= 0) return;
    x0 = (int)x; y0 = (int)y;
    x1 = (int)(x + w); y1 = (int)(y + h);
    if (x1 < x0) { i = x0; x0 = x1; x1 = i; }
    if (y1 < y0) { i = y0; y0 = y1; y1 = i; }
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > SCR_W) x1 = SCR_W;
    if (y1 > SCR_H) y1 = SCR_H;
    if (a >= 255) {
        for (j = y0; j < y1; j++) {
            unsigned int* p = buf() + j * SCR_W;
            for (i = x0; i < x1; i++) p[i] = c;
        }
    } else {
        for (j = y0; j < y1; j++)
            for (i = x0; i < x1; i++) blend_px(i, j, c, a);
    }
}

void gfx_vgrad(float x, float y, float w, float h, unsigned int c0, unsigned int c1)
{
    int y0 = (int)y, y1 = (int)(y + h), j;
    int r0 = (c0 >> 16) & 0xFF, g0 = (c0 >> 8) & 0xFF, b0 = c0 & 0xFF;
    int r1 = (c1 >> 16) & 0xFF, g1 = (c1 >> 8) & 0xFF, b1 = c1 & 0xFF;
    if (y0 < 0) y0 = 0;
    if (y1 > SCR_H) y1 = SCR_H;
    for (j = y0; j < y1; j++) {
        float t = (h > 1.0f) ? ((float)j - y) / (h - 1.0f) : 0.0f;
        int r, g, b;
        unsigned int* p;
        int i, x0i, x1i;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        r = (int)(r0 + (r1 - r0) * t);
        g = (int)(g0 + (g1 - g0) * t);
        b = (int)(b0 + (b1 - b0) * t);
        x0i = (int)x; x1i = (int)(x + w);
        if (x0i < 0) x0i = 0;
        if (x1i > SCR_W) x1i = SCR_W;
        p = buf() + j * SCR_W;
        for (i = x0i; i < x1i; i++)
            p[i] = ((unsigned int)r << 16) | ((unsigned int)g << 8) | (unsigned int)b;
    }
}

void gfx_circle(float cx, float cy, float r, unsigned int c, int a)
{
    int x0, y0, x1, y1, i, j;
    float r2;
    if (r <= 0.0f || a <= 0) return;
    r2 = r * r;
    x0 = (int)(cx - r); y0 = (int)(cy - r);
    x1 = (int)(cx + r) + 1; y1 = (int)(cy + r) + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > SCR_W) x1 = SCR_W;
    if (y1 > SCR_H) y1 = SCR_H;
    for (j = y0; j < y1; j++) {
        float dy = (float)j + 0.5f - cy;
        for (i = x0; i < x1; i++) {
            float dx = (float)i + 0.5f - cx;
            if (dx * dx + dy * dy <= r2) blend_px(i, j, c, a);
        }
    }
}

void gfx_ring(float cx, float cy, float r0, float r1, unsigned int c, int a)
{
    int x0, y0, x1, y1, i, j;
    float i0, i1;
    if (r1 <= r0 || a <= 0) return;
    i0 = r0 * r0; i1 = r1 * r1;
    x0 = (int)(cx - r1); y0 = (int)(cy - r1);
    x1 = (int)(cx + r1) + 1; y1 = (int)(cy + r1) + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > SCR_W) x1 = SCR_W;
    if (y1 > SCR_H) y1 = SCR_H;
    for (j = y0; j < y1; j++) {
        float dy = (float)j + 0.5f - cy;
        for (i = x0; i < x1; i++) {
            float dx = (float)i + 0.5f - cx;
            float d2 = dx * dx + dy * dy;
            if (d2 >= i0 && d2 <= i1) blend_px(i, j, c, a);
        }
    }
}

void gfx_line(float x0, float y0, float x1, float y1, float w, unsigned int c, int a)
{
    float dx = x1 - x0, dy = y1 - y0;
    float len = (float)sqrt((double)(dx * dx + dy * dy));
    int i, j, bx0, by0, bx1, by1;
    float hw = w * 0.5f;
    if (len < 0.001f) { gfx_circle(x0, y0, hw, c, a); return; }
    bx0 = (int)((x0 < x1 ? x0 : x1) - hw - 1);
    by0 = (int)((y0 < y1 ? y0 : y1) - hw - 1);
    bx1 = (int)((x0 > x1 ? x0 : x1) + hw + 2);
    by1 = (int)((y0 > y1 ? y0 : y1) + hw + 2);
    for (j = by0; j <= by1; j++) {
        for (i = bx0; i <= bx1; i++) {
            float px = (float)i + 0.5f - x0, py = (float)j + 0.5f - y0;
            float t = (px * dx + py * dy) / (len * len);
            float ex, ey, dd;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            ex = px - dx * t; ey = py - dy * t;
            dd = (float)sqrt((double)(ex * ex + ey * ey));
            if (dd <= hw) blend_px(i, j, c, a);
        }
    }
}

/* 扫描线多边形填充, pts = {x0,y0,x1,y1,...} */
void gfx_poly(float* pts, int n, unsigned int c, int a)
{
    int i, j, k;
    float minY = 1e9f, maxY = -1e9f;
    int y0, y1;
    if (n < 3 || a <= 0) return;
    for (i = 0; i < n; i++) {
        if (pts[i * 2 + 1] < minY) minY = pts[i * 2 + 1];
        if (pts[i * 2 + 1] > maxY) maxY = pts[i * 2 + 1];
    }
    y0 = (int)minY; y1 = (int)maxY + 1;
    if (y0 < 0) y0 = 0;
    if (y1 > SCR_H) y1 = SCR_H;
    for (k = y0; k < y1; k++) {
        float sy = (float)k + 0.5f;
        float xs[64];
        int cnt = 0;
        for (i = 0; i < n; i++) {
            int ni = (i + 1) % n;
            float ay = pts[i * 2 + 1], by = pts[ni * 2 + 1];
            if ((ay <= sy && by > sy) || (by <= sy && ay > sy)) {
                float ax = pts[i * 2], bx = pts[ni * 2];
                float t = (sy - ay) / (by - ay);
                if (cnt < 64) xs[cnt++] = ax + (bx - ax) * t;
            }
        }
        for (i = 1; i < cnt; i++) {
            float v = xs[i];
            j = i - 1;
            while (j >= 0 && xs[j] > v) { xs[j + 1] = xs[j]; j--; }
            xs[j + 1] = v;
        }
        for (i = 0; i + 1 < cnt; i += 2) {
            int xa = (int)xs[i], xb = (int)xs[i + 1];
            int m;
            if (xa < 0) xa = 0;
            if (xb > SCR_W) xb = SCR_W;
            for (m = xa; m < xb; m++) blend_px(m, k, c, a);
        }
    }
}

/* 径向发光: 中心亮, 边缘透明 */
void gfx_glow(float cx, float cy, float r, unsigned int c, int a)
{
    int x0, y0, x1, y1, i, j;
    float r2;
    if (r <= 0.0f || a <= 0) return;
    x0 = (int)(cx - r); y0 = (int)(cy - r);
    x1 = (int)(cx + r) + 1; y1 = (int)(cy + r) + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > SCR_W) x1 = SCR_W;
    if (y1 > SCR_H) y1 = SCR_H;
    r2 = r * r;
    for (j = y0; j < y1; j++) {
        float dy = (float)j + 0.5f - cy;
        float dy2 = dy * dy;
        for (i = x0; i < x1; i++) {
            float dx = (float)i + 0.5f - cx;
            float d2 = dx * dx + dy2;
            float t;
            if (d2 >= r2) continue;
            /* 用平方距离代替开方: 光晕形状几乎看不出差别, 但每个像素省一次 sqrt,
               一屏几十个弹幕的 BOSS 轮次里, 这正好是帧时间最紧的地方。 */
            t = 1.0f - d2 / r2;
            blend_px(i, j, c, (int)(a * t * t));
        }
    }
}

void gfx_diamond(float cx, float cy, float r, unsigned int c, int a)
{
    float p[8];
    p[0] = cx;     p[1] = cy - r;
    p[2] = cx + r; p[3] = cy;
    p[4] = cx;     p[5] = cy + r;
    p[6] = cx - r; p[7] = cy;
    gfx_poly(p, 4, c, a);
}

/* ---------- 文字: 交给 GDI, 其余全部自己画 ---------- */
static HFONT get_font(int size, int bold)
{
    int i;
    for (i = 0; i < g_fontCount; i++)
        if (g_fontSize[i] == size && g_fontBold[i] == bold) return g_fonts[i];
    if (g_fontCount >= FONT_CACHE) return g_fonts[0];
    {
        LOGFONTW lf;
        ZeroMemory(&lf, sizeof(lf));
        lf.lfHeight  = -size;
        lf.lfWeight  = bold ? FW_BOLD : FW_NORMAL;
        lf.lfCharSet = DEFAULT_CHARSET;
        lf.lfQuality = ANTIALIASED_QUALITY;
        wcscpy(lf.lfFaceName, L"Microsoft YaHei");
        g_fonts[g_fontCount] = CreateFontIndirectW(&lf);
        g_fontSize[g_fontCount] = size;
        g_fontBold[g_fontCount] = bold;
        return g_fonts[g_fontCount++];
    }
}

int gfx_text_w(const wchar_t* s, int size, int bold)
{
    SIZE sz;
    HDC dc = g_memdc;
    if (!dc || !s) return 0;
    SelectObject(dc, get_font(size, bold));
    if (!GetTextExtentPoint32W(dc, s, (int)wcslen(s), &sz)) return 0;
    return sz.cx;
}

void gfx_text(int x, int y, const wchar_t* s, int size, unsigned int c, int bold)
{
    HDC dc = g_memdc;
    if (!dc || !s) return;
    SelectObject(dc, get_font(size, bold));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF));
    TextOutW(dc, x, y, s, (int)wcslen(s));
}

void gfx_text_c(int cx, int y, const wchar_t* s, int size, unsigned int c, int bold)
{
    int w = gfx_text_w(s, size, bold);
    gfx_text(cx - w / 2, y, s, size, c, bold);
}

void gfx_text_r(int rx, int y, const wchar_t* s, int size, unsigned int c, int bold)
{
    int w = gfx_text_w(s, size, bold);
    gfx_text(rx - w, y, s, size, c, bold);
}
