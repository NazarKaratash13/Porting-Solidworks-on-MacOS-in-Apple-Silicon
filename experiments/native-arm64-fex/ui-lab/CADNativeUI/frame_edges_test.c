/* Sizing a frame like the SOLIDWORKS main window (WS_THICKFRAME without WS_CAPTION, own title bar)
 * by all its edges and corners, and everything that must not change: the inside of the window, a drag
 * that began inside, mouse capture, a disabled or maximized frame, fixed and ordinary windows.
 * Also the documents (MDI) inside a window.
 * Moves the real pointer with SendInput: leave the mouse alone while it runs (about 105 s).
 * Exit code: number of failed checks.  Expected with the patched win32u.so: 0 with
 * CADNATIVEUI_FRAME_EDGES=1; with "off" as argument and without the variable also 0 (as before the patch).
 *   x86_64-w64-mingw32-gcc -std=c11 -O2 -Wall -Wextra -Werror frame_edges_test.c -o frame_edges_test.exe -luser32 -lgdi32 */
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define FRAME_STYLE (WS_CLIPSIBLINGS | WS_BORDER | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | 0x8000)
#define MIN_WIDTH  300
#define MIN_HEIGHT 200

static HWND frame, child, dialog, host, mdi, document;
static volatile LONG cursor_hit, frame_down, child_down, child_moves, sizemoves, take_capture, drop_capture;
static int failed, off;
static volatile LONG reset_menu;

/* Each case runs on the window thread while a real SC_SIZE is in progress. */
enum scenario { REPEAT, CHILD_RELEASE, CANCEL_DRAG, OTHER_MENU, FOCUS_CHILD, DISABLE_FRAME, NESTED_MOVE };
static volatile LONG action = -1, observed, exits, child_released, menu_calls, menu_owned;
static HANDLE handled;

static BOOL idle_frame(void)
{
    GUITHREADINFO info = { .cbSize = sizeof(info) };
    return GetGUIThreadInfo( GetWindowThreadProcessId( frame, NULL ), &info ) &&
           !info.hwndCapture && !(info.flags & GUI_INMOVESIZE);
}

static void probe_size( HWND hwnd, LONG which )
{
    BOOL ok = GetCapture() == hwnd && (GetKeyState( VK_LBUTTON ) & 0x8000);
    HMENU menu;
    int i;

    switch (which)
    {
    case REPEAT:
        for (i = 0; i < 3; ++i)
            ok = SetMenu( hwnd, NULL ) && GetCapture() == hwnd && ok;
        break;
    case CHILD_RELEASE:
        SetCapture( child );
        child_released = 0;
        ok = ok && GetCapture() == child && SetMenu( hwnd, NULL ) && GetCapture() == child;
        ok = ReleaseCapture() && !GetCapture() && child_released && ok;
        break;
    case CANCEL_DRAG:
        ok = ok && SetMenu( hwnd, NULL ) && GetCapture() == hwnd;
        break;
    case OTHER_MENU:
        menu = CreateMenu();
        ok = ok && menu && SetMenu( hwnd, menu ) && GetMenu( hwnd ) == menu && !GetCapture();
        if (menu)
        {
            SetMenu( hwnd, NULL );
            DestroyMenu( menu );
        }
        break;
    case FOCUS_CHILD:
        SetFocus( child );
        ok = ok && GetFocus() == child && SetMenu( hwnd, NULL ) && GetCapture() == hwnd;
        SetFocus( hwnd );
        break;
    case DISABLE_FRAME:
        EnableWindow( hwnd, FALSE );
        ok = ok && !IsWindowEnabled( hwnd ) && SetMenu( hwnd, NULL ) && !GetCapture();
        EnableWindow( hwnd, TRUE );
        break;
    case NESTED_MOVE:
        /* ESC ends the inner SC_MOVE while the physical button is still down. */
        PostMessageA( hwnd, WM_KEYDOWN, VK_ESCAPE, 1 );
        SendMessageA( hwnd, WM_SYSCOMMAND, SC_MOVE | HTCAPTION, GetMessagePos() );
        SetCapture( hwnd );
        ok = ok && GetCapture() == hwnd && SetMenu( hwnd, NULL ) && GetCapture() == hwnd;
        break;
    }
    observed = ok;
    SetEvent( handled );
}


static void check( const char *name, int ok )
{
    printf( "%s %s\n", ok ? "PASS" : "FAIL", name );
    fflush( stdout );
    if (!ok) failed++;
}

static LRESULT CALLBACK frame_proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    switch (msg)
    {
    case WM_SETCURSOR:
        if ((HWND)wp == hwnd) cursor_hit = (short)LOWORD( lp );
        break;
    case WM_NCLBUTTONDOWN:
        frame_down = (LONG)wp;
        break;
    case WM_ENTERSIZEMOVE:
        sizemoves++;
        break;
    case WM_EXITSIZEMOVE:
        exits++;
        break;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO *)lp)->ptMinTrackSize.x = MIN_WIDTH;
        ((MINMAXINFO *)lp)->ptMinTrackSize.y = MIN_HEIGHT;
        return 0;
    case WM_SIZE:
        if (hwnd == frame && child) MoveWindow( child, 0, 0, LOWORD( lp ), HIWORD( lp ), TRUE );
        if (hwnd == frame && action >= 0)
            probe_size( hwnd, InterlockedExchange( &action, -1 ) );
        if (drop_capture == 1 || drop_capture == 3) ReleaseCapture();  /* as SOLIDWORKS does */
        if (drop_capture == 3) Sleep( 250 );  /* a slow layout: the pointer goes on without the capture */
        if (drop_capture == 4 || drop_capture == 5)
        {
            BOOL late = drop_capture == 5;
            drop_capture = 0; /* SetMenu can send another WM_SIZE. */
            if (late) Sleep( 250 );
            menu_calls++;
            menu_owned = GetCapture() == hwnd;
            reset_menu = SetMenu( hwnd, NULL );
            menu_owned = menu_owned && GetCapture() == hwnd;
            if (!late) Sleep( 250 );
        }
        if (drop_capture == 2) PostMessageA( hwnd, WM_APP, 0, 0 );
        break;
    case WM_APP + 1:
        SetCapture( hwnd );
        if (GetCapture() == hwnd && SetMenu( hwnd, NULL ) && !GetCapture()) return 1;
        ReleaseCapture();
        return 0;
    case WM_APP:
        ReleaseCapture();
        break;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static LRESULT CALLBACK child_proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    switch (msg)
    {
    case WM_SETCURSOR:
        cursor_hit = HTCLIENT;
        return TRUE;
    case WM_CAPTURECHANGED:
        if (hwnd == child && !lp) child_released = 1;
        break;
    case WM_LBUTTONDOWN:
        child_down++;
        if (take_capture) SetCapture( hwnd );
        break;
    case WM_LBUTTONUP:
        if (GetCapture() == hwnd) ReleaseCapture();
        break;
    case WM_MOUSEMOVE:
        child_moves++;
        break;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

/* A window with a document window like those of SOLIDWORKS. */
static LRESULT CALLBACK host_proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_SIZE && mdi) MoveWindow( mdi, 0, 0, LOWORD( lp ), HIWORD( lp ), TRUE );
    return DefFrameProcA( hwnd, mdi, msg, wp, lp );
}

static void mouse( int x, int y, DWORD flags )
{
    INPUT input = {0};
    int left = GetSystemMetrics( SM_XVIRTUALSCREEN ), top = GetSystemMetrics( SM_YVIRTUALSCREEN );
    int width = GetSystemMetrics( SM_CXVIRTUALSCREEN ), height = GetSystemMetrics( SM_CYVIRTUALSCREEN );

    input.type = INPUT_MOUSE;
    input.mi.dwFlags = flags | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK | MOUSEEVENTF_MOVE;
    input.mi.dx = MulDiv( 2 * (x - left) + 1, 32768, width );
    input.mi.dy = MulDiv( 2 * (y - top) + 1, 32768, height );
    if (SendInput( 1, &input, sizeof(input) ) != 1) ExitProcess( 250 );
    Sleep( 60 );
}

static void drag( POINT from, int dx, int dy )
{
    int i;

    mouse( from.x, from.y, 0 );
    mouse( from.x, from.y, MOUSEEVENTF_LEFTDOWN );
    for (i = 1; i <= 4; i++) mouse( from.x + dx * i / 4, from.y + dy * i / 4, 0 );
    mouse( from.x + dx, from.y + dy, MOUSEEVENTF_LEFTUP );
    Sleep( 100 );
}

static void reset( void )
{
    ShowWindow( frame, SW_RESTORE );
    /* low enough to grow upwards by 80 pixels below the menu bar of macOS */
    SetWindowPos( frame, HWND_TOP, 150, 240, 500, 360, SWP_SHOWWINDOW );
    Sleep( 150 );
    cursor_hit = frame_down = child_down = child_moves = sizemoves = exits = 0;
}

static int same( const RECT *a, const RECT *b ) { return !memcmp( a, b, sizeof(*a) ); }

/* A point `depth` (at 96 DPI) inside the sizing border.  With depth 0 it is the first pixel of the client area,
 * in the band whether the driver shows the border (X11) or leaves it out of its window (the Mac). */
static POINT at_edge( int horizontal, int vertical, int depth )
{
    RECT rect;
    POINT pt;
    HDC hdc = GetDC( 0 );
    int inset = GetSystemMetrics( SM_CXFRAME ) + MulDiv( depth, GetDeviceCaps( hdc, LOGPIXELSX ), 96 );

    ReleaseDC( 0, hdc );
    GetWindowRect( frame, &rect );
    pt.x = horizontal < 0 ? rect.left + inset : horizontal > 0 ? rect.right - 1 - inset : (rect.left + rect.right) / 2;
    pt.y = vertical < 0 ? rect.top + inset : vertical > 0 ? rect.bottom - 1 - inset : (rect.top + rect.bottom) / 2;
    return pt;
}

static DWORD WINAPI run( void *arg )
{
    static const struct { const char *name; int h, v, hit; } edges[] =
    {
        { "left", -1, 0, HTLEFT }, { "right", 1, 0, HTRIGHT }, { "top", 0, -1, HTTOP }, { "bottom", 0, 1, HTBOTTOM },
        { "top left", -1, -1, HTTOPLEFT }, { "top right", 1, -1, HTTOPRIGHT },
        { "bottom left", -1, 1, HTBOTTOMLEFT }, { "bottom right", 1, 1, HTBOTTOMRIGHT },
    };
    RECT before, after, expect;
    char name[128];
    POINT pt;
    unsigned int i;
    int sign;

    (void)arg;
    for (i = 0; i < ARRAYSIZE(edges); i++)
    {
        for (sign = -1; sign <= 1; sign += 2)  /* outwards and inwards */
        {
            int dx = 60 * sign * -edges[i].h, dy = 40 * sign * -edges[i].v;

            reset();
            pt = at_edge( edges[i].h, edges[i].v, 0 );
            mouse( pt.x, pt.y, 0 );
            sprintf( name, "pointer over the %s edge", edges[i].name );
            check( name, cursor_hit == (off ? HTCLIENT : edges[i].hit) );
            GetWindowRect( frame, &before );
            expect = before;
            if (!off)
            {
                if (edges[i].h < 0) expect.left += dx;
                if (edges[i].h > 0) expect.right += dx;
                if (edges[i].v < 0) expect.top += dy;
                if (edges[i].v > 0) expect.bottom += dy;
            }
            drag( pt, dx, dy );
            GetWindowRect( frame, &after );
            sprintf( name, "drag of the %s edge, %s", edges[i].name, sign < 0 ? "larger" : "smaller" );
            check( name, same( &expect, &after ) && sizemoves == !off && idle_frame() );
            if (!same( &expect, &after ))
                printf( "  expected %ld,%ld-%ld,%ld, have %ld,%ld-%ld,%ld\n", expect.left, expect.top, expect.right, expect.bottom,
                        after.left, after.top, after.right, after.bottom );
        }
    }

    for (i = 0; i < 2 * ARRAYSIZE(edges); i++)
    {
        int h = edges[i / 2].h, v = edges[i / 2].v;

        reset();
        GetWindowRect( frame, &before );
        expect = before;
        if (!off)
        {
            if (h < 0) expect.left -= 100;
            if (h > 0) expect.right += 100;
            if (v < 0) expect.top -= 80;
            if (v > 0) expect.bottom += 80;
        }
        drop_capture = 1 + i % 2;
        drag( at_edge( h, v, 0 ), 100 * h, 80 * v );
        drop_capture = 0;
        GetWindowRect( frame, &after );
        sprintf( name, "%s edge outwards, capture released %s", edges[i / 2].name, i % 2 ? "by a later message" : "in WM_SIZE" );
        check( name, same( &expect, &after ) && idle_frame() );
        if (!same( &expect, &after ))
            printf( "  expected %ld,%ld-%ld,%ld, have %ld,%ld-%ld,%ld\n", expect.left, expect.top, expect.right, expect.bottom,
                    after.left, after.top, after.right, after.bottom );
        child_moves = 0;
        pt = at_edge( 0, 0, 0 );
        mouse( pt.x, pt.y, 0 );
        GetWindowRect( frame, &before );
        sprintf( name, "%s edge, the drag has ended", edges[i / 2].name );
        check( name, same( &before, &after ) && child_moves );
    }

    /* The rest of the drag, the button up included, comes while the layout runs without the capture. */
    for (i = 0; i < ARRAYSIZE(edges); i++)
    {
        int h = edges[i].h, v = edges[i].v;

        reset();
        GetWindowRect( frame, &before );
        expect = before;
        if (!off)
        {
            if (h < 0) expect.left -= 100;
            if (h > 0) expect.right += 100;
            if (v < 0) expect.top -= 80;
            if (v > 0) expect.bottom += 80;
        }
        pt = at_edge( h, v, 0 );
        mouse( pt.x, pt.y, 0 );
        mouse( pt.x, pt.y, MOUSEEVENTF_LEFTDOWN );
        drop_capture = 3;
        mouse( pt.x + 20 * h, pt.y + 20 * v, 0 );
        mouse( pt.x + 100 * h, pt.y + 80 * v, 0 );
        mouse( pt.x + 100 * h, pt.y + 80 * v, MOUSEEVENTF_LEFTUP );
        Sleep( 900 );
        drop_capture = 0;
        GetWindowRect( frame, &after );
        sprintf( name, "%s edge outwards, released during a slow layout", edges[i].name );
        check( name, same( &expect, &after ) );
        if (!same( &expect, &after ))
            printf( "  expected %ld,%ld-%ld,%ld, have %ld,%ld-%ld,%ld\n", expect.left, expect.top, expect.right, expect.bottom,
                    after.left, after.top, after.right, after.bottom );
        child_moves = 0;
        pt = at_edge( 0, 0, 0 );
        mouse( pt.x, pt.y, 0 );
        Sleep( 300 );
        GetWindowRect( frame, &before );
        sprintf( name, "%s edge, not sized after the button is up", edges[i].name );
        check( name, same( &before, &after ) && child_moves );
        mouse( pt.x, pt.y, MOUSEEVENTF_LEFTUP );  /* ends a loop that hangs */
    }

    /* SOLIDWORKS calls SetMenu(frame, NULL) during a resize. This goes
     * through set_window_menu, independently of ReleaseCapture. */
    for (i = 0; i < 2 * ARRAYSIZE(edges); i++)
    {
        unsigned int edge = i / 2;
        int h = edges[edge].h, v = edges[edge].v;

        reset();
        GetWindowRect( frame, &before );
        expect = before;
        if (!off)
        {
            if (h < 0) expect.left -= 100;
            if (h > 0) expect.right += 100;
            if (v < 0) expect.top -= 80;
            if (v > 0) expect.bottom += 80;
        }
        reset_menu = menu_calls = menu_owned = 0;
        pt = at_edge( h, v, 0 );
        mouse( pt.x, pt.y, 0 );
        mouse( pt.x, pt.y, MOUSEEVENTF_LEFTDOWN );
        drop_capture = 4 + i % 2;
        mouse( pt.x + 20 * h, pt.y + 20 * v, 0 );
        mouse( pt.x + 100 * h, pt.y + 80 * v, 0 );
        mouse( pt.x + 100 * h, pt.y + 80 * v, MOUSEEVENTF_LEFTUP );
        Sleep( 600 );
        drop_capture = 0;
        GetWindowRect( frame, &after );
        sprintf( name, "%s edge outwards, SetMenu(NULL) %s layout", edges[edge].name, i % 2 ? "after" : "before" );
        check( name, same( &expect, &after ) && (off ? !menu_calls : reset_menu && menu_calls == 1) );
        if (!off)
        {
            sprintf( name, "%s owner and exit, reset %s layout", edges[edge].name, i % 2 ? "after" : "before" );
            check( name, menu_owned && idle_frame() && exits == 1 && sizemoves == 1 );
        }
        mouse( pt.x, pt.y, MOUSEEVENTF_LEFTUP );
    }

    reset();
    check( "SetMenu(NULL) still releases capture outside resize",
           SendMessageA( frame, WM_APP + 1, 0, 0 ) == 1 );

    if (!off)
    {
        static const char *names[] = { "three menu resets", "child releases to NULL", "Escape restores size",
                                      "non-NULL menu releases", "focus moves to child", "modal disable",
                                      "nested move restores outer guard" };
        unsigned int which;
        for (which = 0; which < ARRAYSIZE(names); ++which)
        for (i = 0; i < (which == REPEAT ? 16u : which <= CANCEL_DRAG ? 8u : 1u); ++i)
        {
            unsigned int index = i % ARRAYSIZE(edges);
            int h = edges[index].h, v = edges[index].v, sign = i >= ARRAYSIZE(edges) ? -1 : 1;
            BOOL fired;
            reset();
            GetWindowRect( frame, &before );
            expect = before;
            pt = at_edge( h, v, 0 );
            mouse( pt.x, pt.y, 0 );
            mouse( pt.x, pt.y, MOUSEEVENTF_LEFTDOWN );
            ResetEvent( handled );
            observed = 0;
            InterlockedExchange( &action, which );
            mouse( pt.x + sign * h * 20, pt.y + sign * v * 20, 0 );
            fired = WaitForSingleObject( handled, 1500 ) == WAIT_OBJECT_0;
            InterlockedExchange( &action, -1 );
            if (which == CANCEL_DRAG)
            {
                INPUT keys[2] = {0};
                keys[0].type = keys[1].type = INPUT_KEYBOARD;
                keys[0].ki.wVk = keys[1].ki.wVk = VK_ESCAPE;
                keys[1].ki.dwFlags = KEYEVENTF_KEYUP;
                if (SendInput( 2, keys, sizeof(INPUT) ) != 2) fired = FALSE;
                Sleep( 120 );
            }
            else
            {
                mouse( pt.x + sign * h * 60, pt.y + sign * v * 40, 0 );
                if (h < 0) expect.left -= sign * 60;
                if (h > 0) expect.right += sign * 60;
                if (v < 0) expect.top -= sign * 40;
                if (v > 0) expect.bottom += sign * 40;
            }
            mouse( pt.x + sign * h * 60, pt.y + sign * v * 40, MOUSEEVENTF_LEFTUP );
            Sleep( 150 );
            GetWindowRect( frame, &after );
            sprintf( name, "%s %s %s", names[which], edges[index].name, sign > 0 ? "out" : "in" );
            check( name, fired && observed && idle_frame() && exits == sizemoves && exits >= 1 &&
                   (which > CANCEL_DRAG || same( &expect, &after )) );
            if (!fired || !observed || !idle_frame() || exits != sizemoves)
                printf( "  fired=%d observed=%ld idle=%d enter=%ld exit=%ld\n",
                        fired, observed, idle_frame(), sizemoves, exits );
        }
    }

    reset();
    drag( at_edge( 1, 1, 0 ), -450, -340 );
    GetWindowRect( frame, &after );
    check( "smallest size is kept", off || (after.right - after.left == MIN_WIDTH && after.bottom - after.top == MIN_HEIGHT) );

    reset();
    GetWindowRect( frame, &before );
    pt = at_edge( 1, 0, 0 );
    mouse( pt.x, pt.y, 0 );
    mouse( pt.x, pt.y, MOUSEEVENTF_LEFTDOWN );
    mouse( pt.x, pt.y, MOUSEEVENTF_LEFTUP );
    GetWindowRect( frame, &after );
    pt = at_edge( 0, 0, 0 );
    child_down = 0;
    mouse( pt.x, pt.y, 0 );
    mouse( pt.x, pt.y, MOUSEEVENTF_LEFTDOWN );
    mouse( pt.x, pt.y, MOUSEEVENTF_LEFTUP );
    check( "click on an edge changes nothing, the next click works", same( &before, &after ) && child_down == 1 );

    reset();
    pt = at_edge( 1, 0, 12 );  /* a scroll bar or a tab beside the edge */
    drag( pt, 30, 0 );
    GetWindowRect( frame, &after );
    check( "a click beside the band goes to the control", same( &before, &after ) && child_down == 1 && !frame_down );

    reset();
    pt = at_edge( 0, 0, 0 );
    mouse( pt.x, pt.y, 0 );
    mouse( pt.x, pt.y, MOUSEEVENTF_LEFTDOWN );
    child_moves = 0;
    pt = at_edge( 1, 0, 0 );
    mouse( pt.x, pt.y, 0 );
    check( "a drag from inside stays with its control at the edge", child_moves > 0 && !frame_down );
    mouse( pt.x, pt.y, MOUSEEVENTF_LEFTUP );

    reset();
    take_capture = 1;
    pt = at_edge( 0, 0, 0 );
    mouse( pt.x, pt.y, 0 );
    mouse( pt.x, pt.y, MOUSEEVENTF_LEFTDOWN );
    child_moves = 0;
    pt = at_edge( -1, 1, 0 );
    mouse( pt.x, pt.y, 0 );
    mouse( pt.x, pt.y, MOUSEEVENTF_LEFTUP );
    take_capture = 0;
    check( "mouse capture is respected at the edge", child_moves > 0 && !frame_down );

    reset();
    GetWindowRect( frame, &before );
    EnableWindow( frame, FALSE );
    drag( at_edge( 1, 0, 0 ), 50, 0 );
    EnableWindow( frame, TRUE );
    GetWindowRect( frame, &after );
    check( "a frame behind a modal dialog stays", same( &before, &after ) && !frame_down );

    reset();
    ShowWindow( frame, SW_MAXIMIZE );
    Sleep( 200 );
    GetWindowRect( frame, &before );
    frame_down = 0;
    drag( at_edge( 1, 0, 0 ), -80, 0 );
    GetWindowRect( frame, &after );
    check( "a maximized frame stays", same( &before, &after ) && !frame_down && IsZoomed( frame ) );

    reset();
    GetWindowRect( frame, &before );
    SetWindowPos( dialog, HWND_TOP, 200, 160, 240, 160, SWP_SHOWWINDOW );
    Sleep( 150 );
    GetWindowRect( dialog, &before );
    pt.x = before.right - 8;
    pt.y = (before.top + before.bottom) / 2;
    drag( pt, 50, 0 );
    GetWindowRect( dialog, &after );
    check( "a dialog of fixed size stays", same( &before, &after ) );
    ShowWindow( dialog, SW_HIDE );

    ShowWindow( frame, SW_HIDE );
    SetWindowPos( host, HWND_TOP, 100, 80, 800, 600, SWP_SHOWWINDOW );
    for (i = 0; i < ARRAYSIZE(edges); i++)
    {
        int inset = GetSystemMetrics( SM_CXFRAME ), dx = 40 * edges[i].h, dy = 40 * edges[i].v;

        if (edges[i].v < 0) continue;  /* the title bar is there */
        SetWindowPos( document, 0, 100, 80, 400, 300, SWP_NOZORDER );
        Sleep( 150 );
        GetWindowRect( document, &before );
        pt.x = edges[i].h < 0 ? before.left + inset : edges[i].h > 0 ? before.right - 1 - inset : (before.left + before.right) / 2;
        pt.y = edges[i].v > 0 ? before.bottom - 1 - inset : (before.top + before.bottom) / 2;
        expect = before;
        if (!off)
        {
            if (edges[i].h < 0) expect.left += dx;
            if (edges[i].h > 0) expect.right += dx;
            if (edges[i].v > 0) expect.bottom += dy;
        }
        drag( pt, dx, dy );
        GetWindowRect( document, &after );
        sprintf( name, "document window, first client pixel at the %s edge", edges[i].name );
        check( name, same( &expect, &after ) );
    }
    GetWindowRect( document, &before );
    pt.x = before.right - 1 - GetSystemMetrics( SM_CXFRAME ) / 2;  /* its visible border, as ever */
    pt.y = (before.top + before.bottom) / 2;
    drag( pt, 30, 0 );
    GetWindowRect( document, &after );
    check( "document window, its border", after.right == before.right + 30 && after.left == before.left );
    GetWindowRect( document, &before );
    pt.x = before.right - 1 - 4 * GetSystemMetrics( SM_CXFRAME );
    drag( pt, 30, 0 );
    GetWindowRect( document, &after );
    check( "document window, inside", same( &before, &after ) );

    printf( "%d failed\n", failed );
    fflush( stdout );
    PostMessageA( frame, WM_CLOSE, 0, 0 );
    return 0;
}

int main( int argc, char **argv )
{
    WNDCLASSA wc = { 0, frame_proc, 0, 0, GetModuleHandleA( 0 ), 0, LoadCursorA( 0, (LPCSTR)IDC_ARROW ),
                     (HBRUSH)(COLOR_BTNFACE + 1), 0, "frame_edges" };
    CLIENTCREATESTRUCT ccs = { 0, 100 };
    RECT client;
    HANDLE thread;
    DWORD code;
    MSG msg;

    off = argc > 1 && !strcmp( argv[1], "off" );
    SetProcessDPIAware();
    RegisterClassA( &wc );
    wc.lpfnWndProc = child_proc;
    wc.lpszClassName = "frame_edges_child";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA( &wc );
    frame = CreateWindowA( "frame_edges", "frame edges test", FRAME_STYLE, 150, 120, 500, 360, 0, 0, 0, 0 );
    SetWindowLongA( frame, GWL_STYLE, FRAME_STYLE );  /* CreateWindow adds WS_CAPTION to an overlapped window */
    SetWindowPos( frame, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED );
    GetClientRect( frame, &client );
    child = CreateWindowA( "frame_edges_child", "", WS_CHILD | WS_VISIBLE, 0, 0, client.right, client.bottom, frame, 0, 0, 0 );
    dialog = CreateWindowExA( WS_EX_DLGMODALFRAME, "frame_edges_child", "fixed", WS_POPUP | WS_CAPTION | WS_SYSMENU,
                              200, 160, 240, 160, frame, 0, 0, 0 );
    wc.lpfnWndProc = host_proc;
    wc.lpszClassName = "frame_edges_host";
    RegisterClassA( &wc );
    wc.lpfnWndProc = DefMDIChildProcA;
    wc.lpszClassName = "frame_edges_document";
    RegisterClassA( &wc );
    host = CreateWindowA( "frame_edges_host", "documents", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 100, 80, 800, 600, 0, 0, 0, 0 );
    mdi = CreateWindowA( "mdiclient", 0, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, 780, 560, host, 0, 0, &ccs );
    document = CreateMDIWindowA( "frame_edges_document", "document", 0, 100, 80, 400, 300, mdi, 0, 0 );
    handled = CreateEventA( NULL, TRUE, FALSE, NULL );
    if (!handled) return 251;
    ShowWindow( frame, SW_SHOWNORMAL );
    thread = CreateThread( 0, 0, run, 0, 0, 0 );
    for (;;)
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        if (MsgWaitForMultipleObjects( 1, &thread, FALSE, INFINITE, QS_ALLINPUT ) == WAIT_OBJECT_0) break;
    }
    GetExitCodeThread( thread, &code );
    CloseHandle( handled );
    return failed;
}
