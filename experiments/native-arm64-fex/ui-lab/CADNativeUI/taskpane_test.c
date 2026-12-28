/* Exercise the actual win32u window-position path, no pointer input by default.
 * x86_64-w64-mingw32-gcc -std=c11 -O2 -Wall -Wextra -Werror taskpane_test.c -o taskpane_test.exe -luser32 -lgdi32
 * Run once with CADNATIVEUI_SW_COMPAT=1, then with =0 and argument "off".
 * Add "mouse" as the second argument (on mouse / off mouse) to test real pointer events. */
#define _WIN32_WINNT 0x0a00
#include <windows.h>
#include <stdio.h>
#include <string.h>

static int failures, off;
static HWND pane, mdi;
static const UINT flags = SWP_NOZORDER | SWP_NOACTIVATE;

static void check(const char *label, int x, int y, int width, int height)
{
    RECT r;
    if (!GetWindowRect(pane, &r)) exit(2);
    MapWindowPoints(NULL, mdi, (POINT *)&r, 2);
    int ok = r.left == x && r.top == y && r.right - x == width && r.bottom - y == height;
    printf("%s %s (%ld,%ld %ldx%ld)\n", ok ? "PASS" : "FAIL", label,
           r.left, r.top, r.right - r.left, r.bottom - r.top);
    if (!ok) failures++;
}

static void place(int x, int y, int w, int h, UINT extra)
{
    if (!SetWindowPos(pane, NULL, x, y, w, h, flags | extra)) exit(2);
}

static HWND child(HWND parent, const char *cls, const char *title, int id, int x, int y, int w, int h)
{
    HWND win = CreateWindowA(cls, title, WS_CHILD | WS_VISIBLE, x, y, w, h, parent,
                             (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    if (!win) exit(2);
    return win;
}

/* Only the optional "mouse" run moves the pointer. The test owns the
 * foreground and checks the press target before sending a button event. */
static void pump(void)
{
    DWORD start = GetTickCount();
    do {
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        Sleep(5);
    } while (GetTickCount() - start < 120);
}

static void pointer(POINT p, DWORD flags)
{
    INPUT event = {0};
    event.type = INPUT_MOUSE;
    event.mi.dx = MulDiv(2*p.x+1, 32768, GetSystemMetrics(SM_CXSCREEN));
    event.mi.dy = MulDiv(2*p.y+1, 32768, GetSystemMetrics(SM_CYSCREEN));
    event.mi.dwFlags = MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_MOVE | flags;
    if (SendInput(1, &event, sizeof(event)) != 1) exit(2);
    pump();
}

static void gesture(HWND host, HWND tabs, int end_x)
{
    RECT r;
    if (!GetWindowRect(tabs, &r) || GetForegroundWindow() != host ||
        GetCapture() || (GetAsyncKeyState(VK_LBUTTON) & 0x8000)) exit(2);
    POINT p = {(r.left+r.right)/2, r.top+24};
    pointer(p, 0);
    if (WindowFromPoint(p) != tabs || GetForegroundWindow() != host) exit(2);
    pointer(p, MOUSEEVENTF_LEFTDOWN);
    if (end_x && GetForegroundWindow() == host) {
        POINT edge = {end_x, 0};
        ClientToScreen(mdi, &edge);
        p.x = edge.x;
        pointer(p, 0);
    }
    pointer(p, MOUSEEVENTF_LEFTUP);
}

static LRESULT CALLBACK scrollbar_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (msg == WM_NCHITTEST) return HTVSCROLL;
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static void gestures(HWND host, HWND tabs, int strip)
{
    ShowWindow(host, SW_SHOW);
    SetForegroundWindow(host);
    pump();
    gesture(host, tabs, 1300);
    check("short drag stays open", 900, 0, 600, 800);
    WNDCLASSA wc = {0};
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpfnWndProc = scrollbar_proc;
    wc.lpszClassName = "TestScrollbar";
    if (!RegisterClassA(&wc)) exit(2);
    HWND scroll = child(pane, "TestScrollbar", "", 4, 578, 0, 22, 700);
    SetWindowPos(scroll, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    POINT edge = {1495, 122};
    ClientToScreen(mdi, &edge);
    if (WindowFromPoint(edge) != scroll) exit(2);
    gesture(host, tabs, 1495);
    check("fold over non-client scrollbar", off ? 900 : 1500-strip, 0, 600, 800);
    SetWindowPos(mdi, NULL, 0, 0, 1200, 800, flags | SWP_NOMOVE);
    place(600, 0, 600, 800, 0);
    /* At 1200 px the content starts at 600 + strip, inside the
     * CommandManager row [0,800). The header must clear its bottom at
     * y=145, i.e. 45 below the MDI origin. Folding preserves this inset. */
    int inset = !off && 600 + strip < 800 ? 45 : 0;
    check("fold survives resize", off ? 600 : 1200-strip, inset, 600, 800-inset);
    gesture(host, tabs, 0);
    check("one click reopens", 600, inset, 600, 800-inset);
    SetWindowPos(mdi, NULL, 0, 0, 1500, 800, flags | SWP_NOMOVE);
    place(900, 0, 600, 800, 0);
    check("open survives resize", 900, 0, 600, 800);
}

int main(int argc, char **argv)
{
    WNDCLASSA wc = {0};
    off = argc > 1 && !strcmp(argv[1], "off");
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpfnWndProc = DefWindowProcA;
    wc.lpszClassName = "swMdiClient";
    if (!RegisterClassA(&wc)) return 2;
    int mouse = argc > 2 && !strcmp(argv[2], "mouse");
    HWND host = CreateWindowExA(mouse ? 0 : WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, "STATIC", "", WS_POPUP,
                                100, 100, 1500, 900, NULL, NULL, wc.hInstance, NULL);
    if (!host) return 2;
    mdi = child(host, "swMdiClient", "", 59648, 0, 100, 1500, 800);
    pane = child(mdi, "STATIC", "Auto Hider", 1, 900, 0, 600, 800);
    int dpi = GetDpiForWindow(mdi), minw = MulDiv(165, dpi, 96), strip = MulDiv(27, dpi, 96);
    HWND tabs = child(pane, "swMdiClient", "Task Pane Tabs Wnd", 2, 0, 98, strip, 336);
    child(pane, "STATIC", "EM Frame", 3, strip - 1, 0, 600 - strip + 1, 800);
    ShowWindow(host, SW_SHOWNOACTIVATE);
    printf("DPI %d, minimum %d, tabs %d\n", dpi, minw, strip);
    place(1500, 0, 0, 800, 0);
    check("zero width", off ? 1500 : 1500-minw, 0, off ? 0 : minw, 800);
    place(1490, 7, 10, 760, SWP_NOSENDCHANGING);
    check("partial strip", off ? 1490 : 1500-minw, 7, off ? 10 : minw, 760);
    place(900, 7, 600, 760, 0);
    check("normal content", 900, 7, 600, 760);
    place(1500-strip, 7, 0, 0, SWP_NOSIZE);
    check("auto-hide retains content", 1500-strip, 7, 600, 760);
    place(1600, 7, 0, 0, SWP_NOSIZE);
    check("move beyond right", off ? 1600 : 1500-strip, 7, 600, 760);
    place(900, 7, 0, 0, SWP_NOSIZE);
    check("reopen", 900, 7, 600, 760);
    place(-60, 7, 600, 760, 0);
    check("negative x", off ? -60 : 0, 7, 600, 760);
    place(900, 7, 600, 760, 0);
    place(0, 0, 1, 748, SWP_NOMOVE);
    check("size only preserves y", 900, 7, off ? 1 : minw, 748);
    HDWP batch = BeginDeferWindowPos(1);
    if (!batch || !(batch = DeferWindowPos(batch, pane, NULL, 1500, 0, 0, 800, flags)) ||
        !EndDeferWindowPos(batch)) return 2;
    check("deferred layout", off ? 1500 : 1500-minw, 0, off ? 0 : minw, 800);
    place(1500, 0, 0, 0, 0);
    check("zero height", 1500, 0, 0, 0);
    place(1500, 0, 0, 800, SWP_HIDEWINDOW);
    check("explicit hide", 1500, 0, 0, 800);
    place(1501, 0, 0, 800, 0);
    check("hidden container", 1501, 0, 0, 800);
    place(900, 0, 600, 800, SWP_SHOWWINDOW);
    ShowWindow(tabs, SW_HIDE);
    place(1500, 0, 0, 800, 0);
    check("hidden tabs", 1500, 0, 0, 800);
    ShowWindow(tabs, SW_SHOWNA);
    SetWindowTextA(pane, "Task Pane");
    place(1499, 0, 1, 800, 0);
    check("pinned dock", 1499, 0, 1, 800);
    SetWindowTextA(pane, "Auto Hider");
    SetWindowLongPtrW(mdi, GWLP_ID, 123);
    place(1500, 0, 0, 800, 0);
    check("unrelated parent", 1500, 0, 0, 800);
    SetWindowLongPtrW(mdi, GWLP_ID, 59648);
    HWND bar = child(host, "STATIC", "swCmdMgr", 54355, 0, 0, 1500, 145);
    if (!SetWindowRgn(bar, CreateRectRgn(0, 0, 1500, 145), TRUE)) return 2;
    place(900, 0, 600, 800, 0);
    check("covered header", 900, off ? 0 : 45, 600, off ? 800 : 755);
    HRGN shape = CreateRectRgn(0, 0, 1500, 101), row = CreateRectRgn(0, 101, 800, 145);
    CombineRgn(shape, shape, row, RGN_OR);
    DeleteObject(row);
    if (!SetWindowRgn(bar, shape, TRUE)) return 2;
    place(900, 0, 600, 800, 0);
    check("clear header", 900, 0, 600, 800);
    if (mouse) gestures(host, tabs, strip);
    DestroyWindow(host);
    return failures ? 1 : 0;
}
