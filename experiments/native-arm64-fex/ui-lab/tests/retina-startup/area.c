/* Cold-start probe by saudi2001, PR #36, issuecomment-8074458001. */
#define _WIN32_WINNT 0x0a00
#include <windows.h>
#include <stdio.h>
static void sample(int n)
{
    RECT w = {0};
    MONITORINFO m = {0};
    POINT p = {0,0};
    DEVMODEW dm = {0};
    m.cbSize = sizeof m;
    dm.dmSize = sizeof dm;
    if (!GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTOPRIMARY), &m) ||
        !SystemParametersInfoW(SPI_GETWORKAREA, 0, &w, 0) ||
        !EnumDisplaySettingsW(NULL,ENUM_CURRENT_SETTINGS,&dm)) ExitProcess(4);
    printf("sample %d %lu %u %d %d %lu %lu %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld\n",
           n,GetCurrentProcessId(),GetDpiForSystem(),GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),
           dm.dmPelsWidth,dm.dmPelsHeight,m.rcMonitor.left,m.rcMonitor.top,m.rcMonitor.right,m.rcMonitor.bottom,
           m.rcWork.left,m.rcWork.top,m.rcWork.right,m.rcWork.bottom,w.left,w.top,w.right,w.bottom);
    fflush(stdout);
}
int main(void)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    sample(0);
    Sleep(250);
    sample(1);
    return 0;
}
