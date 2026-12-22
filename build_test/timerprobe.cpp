#include <windows.h>
#include <stdio.h>
static double now_ms(void)
{
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
}
int main(void)
{
    double t0, s;
    int i;
    for (i = 0; i < 3; i++) {
        t0 = now_ms();
        Sleep(5);
        s = now_ms() - t0;
        printf("无 timeBeginPeriod: Sleep(5) 实际 %.2f ms\n", s);
    }
    timeBeginPeriod(1);
    for (i = 0; i < 3; i++) {
        t0 = now_ms();
        Sleep(5);
        s = now_ms() - t0;
        printf("有 timeBeginPeriod(1): Sleep(5) 实际 %.2f ms\n", s);
    }
    timeEndPeriod(1);
    return 0;
}
