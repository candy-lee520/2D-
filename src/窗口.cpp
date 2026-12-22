/* prj1: source file "prj1010.cpp"
   contains plat_init(), plat_pump(), plat_present() ...
   平台层: 窗口创建、32 位 DIB、键盘输入、高精度计时、截图。
   这一层把 Windows API 全部包住, 上面的游戏逻辑不出现任何 Win32 调用。
*/
#include "prj1a.h"
#include "prj1b.h"

HDC  g_memdc = NULL;          /* 离屏 DC, prj1600.cpp 输出文字时使用 */
static HWND   g_hwnd = NULL;
static HBITMAP g_bmp = NULL;
static unsigned int* g_bits = NULL;
static HINSTANCE g_inst = NULL;
static int    g_keyNow[MAX_KEY];
static int    g_keyOld[MAX_KEY];
static int    g_keyHit[MAX_KEY];     /* 两次泵消息之间发生过的按下 */
static int    g_keyHitRepeat[MAX_KEY];/* 上面那条是不是系统自动重复刷出来的 */
static int    g_pressNow[MAX_KEY];   /* 待"逻辑步"消费的按下: 跨帧存留, 由 plat_game_consume 清除 */
static int    g_pressFrame[MAX_KEY]; /* 本帧的按下: 界面/菜单用, 每帧清一次 */
static int    g_charQueue[16];
static int    g_charCount = 0;
static LARGE_INTEGER g_freq, g_t0;
static HDC    g_winDC = NULL;
static int    g_quitFlag = 0;
static int    g_full = 0;
static int    g_forceClear = 1;
static void   backbuffer_drop(void);
static void   vsync_wait(void);
static void   gp_shutdown(void);
static HANDLE g_hWait = NULL;        /* 高精度可等待定时器(plat_wait 用) */

/* 消息处理过程: 只做三件事 —— 记录按键、收集字符、登记退出 */
static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    int i;
    switch (m) {
    case WM_DESTROY:
        g_quitFlag = 1;
        PostQuitMessage(0);
        return 0;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (w < MAX_KEY) {
            g_keyNow[w] = 1;
            g_keyHit[w] = 1;
            /* lParam 第 30 位 = 1 表示这是系统的自动重复(按住不放刷出来的)。
               自动重复只算"还按着", 不算"新按了一次", 否则按住空格会不停刷新跳跃缓冲 */
            g_keyHitRepeat[w] = (int)((l >> 30) & 1);
        }
        return 0;
    case WM_KEYUP:
    case WM_SYSKEYUP:
        if (w < MAX_KEY) g_keyNow[w] = 0;
        return 0;
    case WM_CHAR:
        if (g_charCount < 16) {
            i = (int)w;
            if ((i >= 32 && i < 127) || i == 8)
                g_charQueue[g_charCount++] = i;
        }
        return 0;
    case WM_KILLFOCUS:
        /* 焦点切走(Alt+Tab / 点了别的窗口)时把所有键当成松开:
           否则回来以后角色会一直朝一个方向跑, 玩家会觉得"卡键了" */
        memset(g_keyNow, 0, sizeof(g_keyNow));
        memset(g_keyHit, 0, sizeof(g_keyHit));
        memset(g_keyHitRepeat, 0, sizeof(g_keyHitRepeat));
        memset(g_pressNow, 0, sizeof(g_pressNow));
        memset(g_pressFrame, 0, sizeof(g_pressFrame));
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        /* 窗口被遮挡/恢复后, 下一帧重新铺一次黑边再贴图 */
        g_forceClear = 1;
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

/* 创建窗口与 32 位 DIB 画布 */
int plat_init(HINSTANCE hInst)
{
    WNDCLASSEXW wc;
    RECT rc;
    BITMAPINFO bi;
    HDC sdc;
    void* bits = NULL;
    HINSTANCE k32;
    typedef BOOL (WINAPI *PFN_DPI)(void);

    g_inst = hInst;

    /* 关闭系统 DPI 缩放, 保证 1280x720 不被拉伸 */
    k32 = LoadLibraryA("user32.dll");
    if (k32) {
        PFN_DPI dpi = (PFN_DPI)GetProcAddress(k32, "SetProcessDPIAware");
        if (dpi) dpi();
    }

    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszClassName = L"EndingLandsWnd";
    if (!RegisterClassExW(&wc)) return FALSE;

    rc.left = 0; rc.top = 0; rc.right = SCR_W; rc.bottom = SCR_H;
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

    g_hwnd = CreateWindowExW(0, L"EndingLandsWnd", L"终焉之境  The Ending Lands",
                             WS_OVERLAPPEDWINDOW,
                             CW_USEDEFAULT, CW_USEDEFAULT,
                             rc.right - rc.left, rc.bottom - rc.top,
                             NULL, NULL, hInst, NULL);
    if (!g_hwnd) return FALSE;

    sdc = GetDC(g_hwnd);
    g_memdc = CreateCompatibleDC(sdc);

    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth       = SCR_W;
    bi.bmiHeader.biHeight      = -SCR_H;         /* 负值 = 自上而下 */
    bi.bmiHeader.biPlanes      = 1;
    bi.bmiHeader.biBitCount    = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    g_bmp = CreateDIBSection(sdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!g_bmp || !bits) return FALSE;
    g_bits = (unsigned int*)bits;
    SelectObject(g_memdc, g_bmp);
    g_winDC = sdc;

    ShowWindow(g_hwnd, SW_SHOW);
    UpdateWindow(g_hwnd);

    QueryPerformanceFrequency(&g_freq);
    QueryPerformanceCounter(&g_t0);

    /* 把系统定时器精度提到 1ms: 主循环用 Sleep 限帧时不再"睡过头",
       帧间隔更均匀, 画面抖动更小。退出时在 plat_shutdown 里还原。 */
    timeBeginPeriod(1);

    memset(g_keyNow, 0, sizeof(g_keyNow));
    memset(g_keyOld, 0, sizeof(g_keyOld));
    memset(g_pressNow, 0, sizeof(g_pressNow));
    memset(g_pressFrame, 0, sizeof(g_pressFrame));
    memset(g_keyHit, 0, sizeof(g_keyHit));
    return TRUE;
}

void plat_shutdown(void)
{
    timeEndPeriod(1);
    if (g_hWait) { CloseHandle(g_hWait); g_hWait = NULL; }
    gp_shutdown();               /* 用过 GDI+ 解码图片的话, 在这里收尾 */
    if (g_winDC) ReleaseDC(g_hwnd, g_winDC);
    if (g_bmp)   DeleteObject(g_bmp);
    if (g_memdc) DeleteDC(g_memdc);
    g_winDC = NULL; g_bmp = NULL; g_memdc = NULL;
}

/* 泵消息: 返回 0 表示应退出。
   按键分两套边沿:
     g_pressFrame —— 这一帧的按下(仅本帧有效), 界面/菜单用, 保证一次按下只走一格;
     g_pressNow   —— 挂起等待"逻辑步"消费的按下(可跨帧), 游戏操作用。
   为什么要有第二套: 主循环按 1/75 秒限帧、而世界按 1/60 秒固定步长推进,
   平均每 5 帧就有 1 帧"一步逻辑都没走"。若这一帧的按下当场被清掉,
   那一下按键就彻底丢了 —— 表现就是"走着按跳跃没反应"。 */
int plat_pump(void)
{
    MSG msg;
    int i;
    memcpy(g_keyOld, g_keyNow, sizeof(g_keyNow));
    g_charCount = 0;
    memset(g_pressFrame, 0, sizeof(g_pressFrame));
    while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) return 0;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (g_quitFlag) return 0;
    /* 泵完之后再取: 保证这一帧刚派发下去的 WM_KEYDOWN 也在本帧就生效 */
    for (i = 0; i < MAX_KEY; i++) {
        if (g_keyHit[i]) {
            g_pressFrame[i] = 1;         /* 界面: 自动重复也算, 按住方向键能连续翻 */
            if (!g_keyHitRepeat[i]) g_pressNow[i] = 1;   /* 操作键: 只算真正的新按下 */
        }
    }
    memset(g_keyHit, 0, sizeof(g_keyHit));
    memset(g_keyHitRepeat, 0, sizeof(g_keyHitRepeat));
    return 1;
}

/* 游戏逻辑步消费掉本帧及之前挂起的按下: 一次按下只被一个逻辑步看到 */
void plat_game_consume(void)
{
    memset(g_pressNow, 0, sizeof(g_pressNow));
}

/* 是否还有没被逻辑步消费的按下。
   有的话主循环可以提前补一步 —— 按键不必等"攒够 1/60 秒"才生效。 */
int plat_game_pending(void)
{
    int i;
    for (i = 0; i < MAX_KEY; i++)
        if (g_pressNow[i]) return 1;
    return 0;
}

unsigned int* plat_screen(void) { return g_bits; }
int plat_w(void) { return SCR_W; }
int plat_h(void) { return SCR_H; }

double plat_now(void)
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (double)(t.QuadPart - g_t0.QuadPart) / (double)g_freq.QuadPart;
}

/* ---------- 精确等待 ----------
   Sleep(1) 在默认 15.6ms 定时器粒度下会睡 15.6ms, 限帧 60fps 时一睡就过头,
   帧间隔被拉到 20ms 以上(画面还是流畅的, 但节拍不匀、会有轻微"顿感")。
   这里用 Windows 10 1803+ 的"高精度可等待定时器": 借系统合成器的时钟,
   精度到 0.5ms, 而且不需要 timeBeginPeriod, 也不占 CPU 自旋。 */
#define W_TIMER_HIGH_RES 0x00000002u

void plat_wait(double ms)
{
    LARGE_INTEGER due;
    if (ms <= 0.0) return;
    if (!g_hWait) {
        g_hWait = CreateWaitableTimerExW(NULL, NULL, W_TIMER_HIGH_RES, TIMER_ALL_ACCESS);
        if (!g_hWait) g_hWait = CreateWaitableTimerW(NULL, FALSE, NULL);   /* 老系统退回普通定时器 */
    }
    if (g_hWait) {
        due.QuadPart = -(LONGLONG)(ms * 10000.0);       /* 负数 = 相对时间, 单位 100ns */
        if (due.QuadPart > -10000) due.QuadPart = -10000;
        if (SetWaitableTimer(g_hWait, &due, 0, NULL, NULL, FALSE))
            WaitForSingleObject(g_hWait, INFINITE);
        return;
    }
    Sleep((DWORD)ms);
}

/* 缩放后的刷新: 每帧只做一次 StretchBlt(只写一次屏幕), 黑边只在窗口尺寸变化/重绘时铺一次。
   之前是"先 PatBlt 涂黑、再 StretchBlt 贴图"两次全屏写 —— 两次之间被合成器采到就会闪一下黑屏。 */
static int g_lastW = 0, g_lastH = 0;

/* 垂直同步: 有 DWM 就等下一帧合成 */
typedef int (WINAPI *PFN_DWMFLUSH)(void);
static void vsync_wait(void)
{
    static int tried = 0;
    static PFN_DWMFLUSH fn = NULL;
    if (!tried) {
        HMODULE h = LoadLibraryA("dwmapi.dll");
        tried = 1;
        if (h) fn = (PFN_DWMFLUSH)GetProcAddress(h, "DwmFlush");
    }
    if (fn) fn();
}

/* 垂直同步: 只在全屏时等显示器合成(窗口模式交给主循环里的精确限帧)。
   g_vsyncOk = 0 表示这台机器上 DwmFlush 不可靠(远程桌面/合成器关闭/某次卡太久)。 */
static int g_vsyncOk = 1;
static void vsync_frame(void)
{
    double a;
    if (!g_vsyncOk || !g_hwnd || !g_full) return;
    if (IsIconic(g_hwnd)) return;                /* 最小化时别等, 否则会一直阻塞 */
    a = plat_now();
    vsync_wait();
    if (plat_now() - a > 0.050) g_vsyncOk = 0;   /* 一次卡超过 50ms 就永久退回限帧 */
}

static void win_shake_tick(void);   /* 定义在本文件后面, 贴屏时调用 */

void plat_present(void)
{
    RECT rc;
    int cw, ch, dw, dh, dx, dy;
    if (!g_winDC || !g_memdc) return;
    win_shake_tick();                 /* 窗口抖动放在贴图之前, 一帧内完成 */
    GetClientRect(g_hwnd, &rc);
    cw = rc.right - rc.left;
    ch = rc.bottom - rc.top;
    if (cw <= 0 || ch <= 0) return;

    if (cw == SCR_W && ch == SCR_H) {
        BitBlt(g_winDC, 0, 0, SCR_W, SCR_H, g_memdc, 0, 0, SRCCOPY);
        g_lastW = cw; g_lastH = ch;
        vsync_frame();
        return;
    }
    {
        float sx = (float)cw / (float)SCR_W;
        float sy = (float)ch / (float)SCR_H;
        float s = (sx < sy) ? sx : sy;
        dw = (int)(SCR_W * s + 0.5f);
        dh = (int)(SCR_H * s + 0.5f);
        dx = (cw - dw) / 2;
        dy = (ch - dh) / 2;
    }
    if (g_forceClear || cw != g_lastW || ch != g_lastH) {
        PatBlt(g_winDC, 0, 0, cw, ch, BLACKNESS);
        g_lastW = cw; g_lastH = ch;
        g_forceClear = 0;
    }
    SetStretchBltMode(g_winDC, COLORONCOLOR);   /* 2 倍整数倍缩放, 最近像素, 比 HALFTONE 快十倍 */
    StretchBlt(g_winDC, dx, dy, dw, dh, g_memdc, 0, 0, SCR_W, SCR_H, SRCCOPY);
    vsync_frame();
}

/* 本帧贴屏是否跟随了显示器合成(性能自检里说明节拍来源) */
int plat_vsync_on(void) { return g_vsyncOk; }

int key_down(int vk)
{
    if (vk < 0 || vk >= MAX_KEY) return 0;
    return g_keyNow[vk];
}

/* 本帧刚按下(上升沿) —— 界面/菜单用, 一次按下只在本帧有效 */
int key_press(int vk)
{
    if (vk < 0 || vk >= MAX_KEY) return 0;
    /* g_pressFrame 记住"泵消息之前按下过、哪怕已经松开"的快按 */
    return g_pressFrame[vk] || (g_keyNow[vk] && !g_keyOld[vk]);
}

/* 游戏操作用的按下: 只认"挂起"的那一份, 由逻辑步消费。
   这样即使这一帧没跑逻辑(限帧比逻辑步长还快), 按键也会留到下一帧的逻辑步里生效。 */
int key_press_game(int vk)
{
    if (vk < 0 || vk >= MAX_KEY) return 0;
    return g_pressNow[vk];
}

/* 本帧输入的一个字符, 无输入返回 0 */
int key_char(void)
{
    static int pos = 0;
    if (pos >= g_charCount) { pos = 0; return 0; }
    return g_charQueue[pos++];
}

/* ---------- 窗口抖动: 巨钟砸地时连窗口本身一起震 ----------
   只在窗口模式做(全屏不让动), 抖 14 帧后精确还原到原位; 拖窗口/最小化时不动。 */
static int   g_winShakeFrames = 0;
static float g_winShakeAmp = 0.0f;
static int   g_winBaseX = 0, g_winBaseY = 0;

void plat_shake_window(float amp)
{
    RECT rc;
    if (!g_hwnd || g_full || amp <= 0.0f) return;
    if (IsIconic(g_hwnd) || IsZoomed(g_hwnd)) return;
    if (g_winShakeFrames <= 0) {
        if (!GetWindowRect(g_hwnd, &rc)) return;   /* 只在开始抖的时候记一次原位 */
        g_winBaseX = rc.left;
        g_winBaseY = rc.top;
    }
    if (amp > g_winShakeAmp) g_winShakeAmp = amp;
    g_winShakeFrames = 14;
}

/* 每帧推一次(在 plat_present 里调用) */
static void win_shake_tick(void)
{
    int dx, dy;
    float k;
    if (g_winShakeFrames <= 0) return;
    g_winShakeFrames--;
    if (g_winShakeFrames == 0) {                    /* 收尾: 精确归位 */
        SetWindowPos(g_hwnd, NULL, g_winBaseX, g_winBaseY, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        g_winShakeAmp = 0.0f;
        return;
    }
    k = (float)g_winShakeFrames / 14.0f;
    dx = (int)((rnd01() - 0.5f) * 2.0f * g_winShakeAmp * k);
    dy = (int)((rnd01() - 0.5f) * 2.0f * g_winShakeAmp * k * 0.8f);
    SetWindowPos(g_hwnd, NULL, g_winBaseX + dx, g_winBaseY + dy, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

/* 供自动化验收脚本注入按键 (程序内部使用, 玩家用键盘) */
void plat_set_key(int vk, int down)
{
    if (vk < 0 || vk >= MAX_KEY) return;
    if (down && !g_keyNow[vk]) g_pressNow[vk] = 1;   /* 模拟按下: 记一次边沿 */
    g_keyNow[vk] = down;
}

/* 模拟输入时也要推进"上一帧按键", 否则 key_press 会一直为真 */
void plat_end_frame(void)
{
    memcpy(g_keyOld, g_keyNow, sizeof(g_keyNow));
    memset(g_pressNow, 0, sizeof(g_pressNow));   /* 自动化模式下没有泵消息, 别留脏数据 */
    memset(g_pressFrame, 0, sizeof(g_pressFrame));
}

/* 保存 BMP 截图, 用于报告"试验结果"与自动化验收 */
void plat_shot(const char* path)
{
    BITMAPFILEHEADER fh;
    BITMAPINFOHEADER ih;
    DWORD sz;
    FILE* fp;
    if (!g_bits || !path) return;
    sz = (DWORD)(SCR_W * SCR_H * 4);
    ZeroMemory(&fh, sizeof(fh));
    ZeroMemory(&ih, sizeof(ih));
    fh.bfType    = 0x4D42;
    fh.bfOffBits = (DWORD)(sizeof(fh) + sizeof(ih));
    fh.bfSize    = fh.bfOffBits + sz;
    ih.biSize        = sizeof(ih);
    ih.biWidth       = SCR_W;
    ih.biHeight      = -SCR_H;
    ih.biPlanes      = 1;
    ih.biBitCount    = 32;
    ih.biCompression = BI_RGB;
    ih.biSizeImage   = sz;
    fp = fopen(path, "wb");
    if (!fp) return;
    fwrite(&fh, sizeof(fh), 1, fp);
    fwrite(&ih, sizeof(ih), 1, fp);
    fwrite(g_bits, 1, sz, fp);
    fclose(fp);
}

/* ---------- 全屏: 去掉边框铺满主屏, 再按一次还原 ---------- */
static int g_oldStyle = 0;
static RECT g_oldRect;

static void save_fullscreen_cfg(void);
void plat_toggle_fullscreen(void)
{
    int sw, sh;
    if (!g_hwnd) return;
    if (!g_full) {
        GetWindowRect(g_hwnd, &g_oldRect);
        g_oldStyle = GetWindowLongW(g_hwnd, GWL_STYLE);
        sw = GetSystemMetrics(SM_CXSCREEN);
        sh = GetSystemMetrics(SM_CYSCREEN);
        SetWindowLongW(g_hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(g_hwnd, HWND_TOP, 0, 0, sw, sh, SWP_FRAMECHANGED);
        g_full = 1;
        save_fullscreen_cfg();
    } else {
        SetWindowLongW(g_hwnd, GWL_STYLE, g_oldStyle);
        SetWindowPos(g_hwnd, HWND_TOP, g_oldRect.left, g_oldRect.top,
                     g_oldRect.right - g_oldRect.left, g_oldRect.bottom - g_oldRect.top,
                     SWP_FRAMECHANGED);
        g_full = 0;
        save_fullscreen_cfg();
    }
}

int plat_is_fullscreen(void) { return g_full; }

/* 全屏自检: 切换前后的客户区尺寸, 供 --fstest 使用 */
int plat_fullscreen_test(const char* path)
{
    RECT r0, r1, r2;
    FILE* fp;
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
    int ok;
    fp = fopen(path, "w");
    if (!fp) return 0;
    GetClientRect(g_hwnd, &r0);
    plat_toggle_fullscreen();
    GetClientRect(g_hwnd, &r1);
    plat_toggle_fullscreen();
    GetClientRect(g_hwnd, &r2);
    ok = ((int)(r1.right - r1.left) == sw && (int)(r1.bottom - r1.top) == sh &&
          (int)(r2.right - r2.left) == (int)(r0.right - r0.left) &&
          (int)(r2.bottom - r2.top) == (int)(r0.bottom - r0.top));
    fprintf(fp, "screen %dx%d\n", sw, sh);
    fprintf(fp, "before %dx%d, fullscreen %dx%d, after %dx%d (flag=%d)\n",
            (int)(r0.right - r0.left), (int)(r0.bottom - r0.top),
            (int)(r1.right - r1.left), (int)(r1.bottom - r1.top),
            (int)(r2.right - r2.left), (int)(r2.bottom - r2.top), plat_is_fullscreen());
    fprintf(fp, "result: %s\n", ok ? "OK" : "FAIL");
    /* 配置读回: 写 fullscreen=1, 再应用, 应该进入全屏 */
    {
        FILE* c = fopen("endlands.cfg", "w"); int flag1, flag2;
        if (c) { fprintf(c, "fullscreen=1\n"); fclose(c); }
        plat_apply_saved_fullscreen();
        flag1 = plat_is_fullscreen();
        plat_toggle_fullscreen();
        flag2 = plat_is_fullscreen();
        fprintf(fp, "cfg=1 -> fullscreen=%d, toggle back -> %d %s\n", flag1, flag2, (flag1 == 1 && flag2 == 0) ? "OK" : "FAIL");
        /* 全屏下 present 的耗时: 每帧一次缩放 + 一次整屏贴, 看看会不会卡到闪烁 */
        {
            double t0, t1, t2;
            int q;
            plat_toggle_fullscreen();
            t0 = plat_now();
            for (q = 0; q < 30; q++) plat_present();
            t1 = plat_now();
            plat_toggle_fullscreen();
            t2 = plat_now();
            fprintf(fp, "present 30 frames in fullscreen: %.1f ms (%.2f ms/frame), vsync on/off: %.1f ms\n",
                    (t1 - t0) * 1000.0, (t1 - t0) * 1000.0 / 30.0, (t2 - t1) * 1000.0);
        }
        ok = ok && (flag1 == 1 && flag2 == 0);
    }
    fclose(fp);
    return ok;
}

/* ---------- 全屏偏好落盘 (endlands.cfg) ---------- */
static void save_fullscreen_cfg(void)
{
    FILE* fp = fopen("endlands.cfg", "w");
    if (fp) { fprintf(fp, "fullscreen=%d\n", g_full); fclose(fp); }
}

void plat_apply_saved_fullscreen(void)
{
    FILE* fp = fopen("endlands.cfg", "r");
    int v = 0;
    if (!fp) return;
    if (fscanf(fp, "fullscreen=%d", &v) != 1) v = 0;
    fclose(fp);
    if (v && !g_full) plat_toggle_fullscreen();
}






/* ---------- PNG 解码: 用 Windows 自带的 GDI+ ----------
   VS2010 学习版没有带 GDI+ 的头文件和库, 所以这里只声明用得到的几个"扁平 API",
   运行时用 LoadLibrary / GetProcAddress 取地址: 不需要第三方库, 也不用加链接项。
   取不到 gdiplus.dll 或解码失败, plat_load_png() 一律返回 0, 由调用方决定怎么处理。 */
typedef int   GpStatus;                        /* GDI+ 的 Status 枚举, 0 = Ok */
typedef void* GpImage;
typedef void* GpBitmap;
typedef void* GpGraphics;
typedef struct tagGpStartupInput {              /* 对应 GdiplusStartupInput */
    DWORD Version;                              /* 固定填 1 */
    void* DebugEventCallback;
    int   SuppressBackgroundThread;
    int   SuppressExternalCodecs;               /* 1 = 只用系统自带的解码器 */
} GpStartupInput;

#define GP_FMT_32ARGB       0x0026200A          /* PixelFormat32bppARGB: 内存里就是 B G R A 四个字节 */
#define GP_UNIT_PIXEL       2                   /* UnitPixel */
#define GP_PIXEL_HQ         2                   /* PixelOffsetModeHighQuality */
#define GP_INTERP_HQBICUBIC 7                   /* InterpolationModeHighQualityBicubic */

typedef GpStatus (WINAPI *PFN_GPSTART)     (ULONG_PTR*, const GpStartupInput*, void*);
typedef void     (WINAPI *PFN_GPSHUTDOWN)  (ULONG_PTR);
typedef GpStatus (WINAPI *PFN_GPLOADFILE)  (const WCHAR*, GpImage**);
typedef GpStatus (WINAPI *PFN_GPSIZE)      (GpImage*, UINT*);
typedef GpStatus (WINAPI *PFN_GPFROMSCAN0) (int, int, int, int, BYTE*, GpBitmap**);
typedef GpStatus (WINAPI *PFN_GPGETGFX)    (GpImage*, GpGraphics**);
typedef GpStatus (WINAPI *PFN_GPSETMODE)   (GpGraphics*, int);
typedef GpStatus (WINAPI *PFN_GPDRAW)      (GpGraphics*, GpImage*, int, int, int, int,
                                            int, int, int, int, int, void*, void*, void*);
typedef GpStatus (WINAPI *PFN_GPDISPOSE)   (GpImage*);
typedef GpStatus (WINAPI *PFN_GPDELGFX)    (GpGraphics*);

static HMODULE   g_gpLib = NULL;
static ULONG_PTR g_gpToken = 0;
static PFN_GPSTART     gpStartup;
static PFN_GPSHUTDOWN  gpShutdown;
static PFN_GPLOADFILE  gpLoadFile;
static PFN_GPSIZE      gpGetWidth, gpGetHeight;
static PFN_GPFROMSCAN0 gpFromScan0;
static PFN_GPGETGFX    gpGetGraphics;
static PFN_GPSETMODE   gpSetInterp, gpSetOffset;
static PFN_GPDRAW      gpDraw;
static PFN_GPDISPOSE   gpDisposeImage;
static PFN_GPDELGFX    gpDeleteGraphics;

/* 第一次用到时才启动 GDI+; 成功返回 1 */
static int gp_ready(void)
{
    GpStartupInput in;
    if (g_gpToken) return 1;
    if (!g_gpLib) {
        g_gpLib = LoadLibraryA("gdiplus.dll");
        if (!g_gpLib) return 0;
        gpStartup       = (PFN_GPSTART)GetProcAddress(g_gpLib, "GdiplusStartup");
        gpShutdown      = (PFN_GPSHUTDOWN)GetProcAddress(g_gpLib, "GdiplusShutdown");
        gpLoadFile      = (PFN_GPLOADFILE)GetProcAddress(g_gpLib, "GdipLoadImageFromFile");
        gpGetWidth      = (PFN_GPSIZE)GetProcAddress(g_gpLib, "GdipGetImageWidth");
        gpGetHeight     = (PFN_GPSIZE)GetProcAddress(g_gpLib, "GdipGetImageHeight");
        gpFromScan0     = (PFN_GPFROMSCAN0)GetProcAddress(g_gpLib, "GdipCreateBitmapFromScan0");
        gpGetGraphics   = (PFN_GPGETGFX)GetProcAddress(g_gpLib, "GdipGetImageGraphicsContext");
        gpSetInterp     = (PFN_GPSETMODE)GetProcAddress(g_gpLib, "GdipSetInterpolationMode");
        gpSetOffset     = (PFN_GPSETMODE)GetProcAddress(g_gpLib, "GdipSetPixelOffsetMode");
        gpDraw          = (PFN_GPDRAW)GetProcAddress(g_gpLib, "GdipDrawImageRectRectI");
        gpDisposeImage  = (PFN_GPDISPOSE)GetProcAddress(g_gpLib, "GdipDisposeImage");
        gpDeleteGraphics = (PFN_GPDELGFX)GetProcAddress(g_gpLib, "GdipDeleteGraphics");
    }
    if (!gpStartup || !gpShutdown || !gpLoadFile || !gpGetWidth || !gpGetHeight ||
        !gpFromScan0 || !gpGetGraphics || !gpDraw || !gpDisposeImage || !gpDeleteGraphics) return 0;
    ZeroMemory(&in, sizeof(in));
    in.Version = 1;
    in.SuppressExternalCodecs = 1;
    if (gpStartup(&g_gpToken, &in, NULL) != 0 || !g_gpToken) return 0;
    return 1;
}

static void gp_shutdown(void)
{
    if (g_gpToken && gpShutdown) gpShutdown(g_gpToken);
    g_gpToken = 0;
    if (g_gpLib) FreeLibrary(g_gpLib);
    g_gpLib = NULL;
}

/* 宽字符路径的文件是否存在 */
static int wide_file_there(const WCHAR* path)
{
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}

/* 找素材文件: 依次试 当前目录 → exe 所在目录 → exe 的上一级目录。
   这样从 IDE 里按 F5(工作目录是工程目录)和直接双击 build\endlands.exe 都能找到。 */
static int find_asset(const char* rel, WCHAR* out, int cap)
{
    WCHAR exe[MAX_PATH], base[MAX_PATH], relw[80];
    WCHAR* cut;

    if (MultiByteToWideChar(CP_ACP, 0, rel, -1, relw, 80) <= 0) return 0;

    if (wide_file_there(relw)) {                       /* 1. 当前目录 */
        swprintf(out, cap, L"%ls", relw);
        return 1;
    }
    if (!GetModuleFileNameW(NULL, exe, MAX_PATH)) return 0;
    wcscpy(base, exe);                                /* 2. exe 所在目录 */
    cut = wcsrchr(base, L'\\');
    if (!cut) return 0;
    *(cut + 1) = L'\0';
    swprintf(out, cap, L"%ls%ls", base, relw);
    if (wide_file_there(out)) return 1;
    swprintf(out, cap, L"%ls..\\%ls", base, relw);    /* 3. exe 的上一级目录 */
    return wide_file_there(out);
}

/* 把 PNG 解码并缩放成 w×h 的 32 位像素, 写进 dst(自上而下, 每行 w 个像素, 格式同帧缓冲)。
   成功返回 1。 */
int plat_load_png(const char* rel, int w, int h, unsigned int* dst)
{
    WCHAR path[MAX_PATH];
    GpImage* img = NULL;
    GpBitmap* bmp = NULL;
    GpGraphics* gfx = NULL;
    UINT iw = 0, ih = 0;
    int ok = 0;

    if (!rel || !dst || w <= 0 || h <= 0) return 0;
    if (!gp_ready()) return 0;
    if (!find_asset(rel, path, MAX_PATH)) return 0;
    if (gpLoadFile(path, &img) != 0 || !img) return 0;
    gpGetWidth(img, &iw);
    gpGetHeight(img, &ih);
    /* 让 GDI+ 直接画进调用方的缓冲, 省一次拷贝 */
    if (iw > 0 && ih > 0 &&
        gpFromScan0(w, h, w * 4, GP_FMT_32ARGB, (BYTE*)dst, &bmp) == 0 && bmp) {
        if (gpGetGraphics(bmp, &gfx) == 0 && gfx) {
            if (gpSetInterp) gpSetInterp(gfx, GP_INTERP_HQBICUBIC);
            if (gpSetOffset) gpSetOffset(gfx, GP_PIXEL_HQ);
            /* 源矩形用像素单位写死, 不受图片自带 DPI 的影响 */
            ok = (gpDraw(gfx, img, 0, 0, w, h, 0, 0, (int)iw, (int)ih,
                         GP_UNIT_PIXEL, NULL, NULL, NULL) == 0);
            gpDeleteGraphics(gfx);
        }
        gpDisposeImage(bmp);
    }
    gpDisposeImage(img);
    return ok;
}
