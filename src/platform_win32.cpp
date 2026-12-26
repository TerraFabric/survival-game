#include "platform_win32.h"
#include "gl_api.h"
#include <cstdio>
#include <cstring>

namespace {
HWND g_hwnd;
HDC g_dc;
Input g_input;
bool g_closed = false;

LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (wp < 256) {
            if (!(lp & (1 << 30))) g_input.pressed[wp] = true; // ignore auto-repeat
            g_input.down[wp] = true;
        }
        if (msg == WM_SYSKEYDOWN) break; // keep Alt+F4 working
        return 0;
    case WM_KEYUP:
        if (wp < 256) g_input.down[wp] = false;
        return 0;
    case WM_KILLFOCUS:
        std::memset(g_input.down, 0, sizeof g_input.down);
        return 0;
    case WM_CLOSE:
        g_closed = true;
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

PIXELFORMATDESCRIPTOR pixelFormat() {
    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof pfd;
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    return pfd;
}

HWND createWindow(const char* title, int w, int h) {
    RECT r = {0, 0, w, h};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    return CreateWindowA("painterly_demo", title, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                         r.right - r.left, r.bottom - r.top, nullptr, nullptr,
                         GetModuleHandleA(nullptr), nullptr);
}

HGLRC legacyContext(HDC dc) {
    PIXELFORMATDESCRIPTOR pfd = pixelFormat();
    SetPixelFormat(dc, ChoosePixelFormat(dc, &pfd), &pfd);
    HGLRC rc = wglCreateContext(dc);
    wglMakeCurrent(dc, rc);
    return rc;
}
} // namespace

bool Window::open(const char* title, int width, int height, bool visible) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    WNDCLASSA wc = {};
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = windowProc;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = "painterly_demo";
    RegisterClassA(&wc);

    // Asking for a core profile needs an extension, which itself needs a context.
    // So make a throwaway window and context first.
    using CreateContextAttribs = HGLRC(WINAPI*)(HDC, HGLRC, const int*);
    HWND tempWindow = createWindow("", 16, 16);
    HDC tempDc = GetDC(tempWindow);
    HGLRC tempRc = legacyContext(tempDc);
    auto createContextAttribs =
        reinterpret_cast<CreateContextAttribs>(wglGetProcAddress("wglCreateContextAttribsARB"));
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(tempRc);
    ReleaseDC(tempWindow, tempDc);
    DestroyWindow(tempWindow);
    if (!createContextAttribs) {
        std::fprintf(stderr, "OpenGL 3.3 is not available\n");
        return false;
    }

    g_hwnd = createWindow(title, width, height);
    g_dc = GetDC(g_hwnd);
    PIXELFORMATDESCRIPTOR pfd = pixelFormat();
    SetPixelFormat(g_dc, ChoosePixelFormat(g_dc, &pfd), &pfd);
    const int attribs[] = {0x2091, 3, 0x2092, 3, 0x9126, 1, 0}; // major 3, minor 3, core profile
    HGLRC rc = createContextAttribs(g_dc, nullptr, attribs);
    if (!rc || !wglMakeCurrent(g_dc, rc) || !loadGL()) {
        std::fprintf(stderr, "could not create an OpenGL 3.3 core context\n");
        return false;
    }
    using SwapInterval = BOOL(WINAPI*)(int);
    if (auto swapInterval = reinterpret_cast<SwapInterval>(wglGetProcAddress("wglSwapIntervalEXT")))
        swapInterval(1);

    if (visible) ShowWindow(g_hwnd, SW_SHOW);
    width_ = width;
    height_ = height;
    return true;
}

bool Window::pump(Input& input) {
    std::memset(g_input.pressed, 0, sizeof g_input.pressed);
    MSG msg;
    while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    RECT r;
    GetClientRect(g_hwnd, &r);
    width_ = r.right;
    height_ = r.bottom;
    input = g_input;
    return !g_closed;
}

void Window::swap() { SwapBuffers(g_dc); }
void Window::setTitle(const char* title) { SetWindowTextA(g_hwnd, title); }

void Window::toggleFullscreen() {
    static WINDOWPLACEMENT saved = {sizeof saved};
    LONG style = GetWindowLongA(g_hwnd, GWL_STYLE);
    if (style & WS_OVERLAPPEDWINDOW) {
        MONITORINFO mi = {sizeof mi};
        GetWindowPlacement(g_hwnd, &saved);
        GetMonitorInfoA(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi);
        SetWindowLongA(g_hwnd, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
        const RECT& m = mi.rcMonitor;
        SetWindowPos(g_hwnd, HWND_TOP, m.left, m.top, m.right - m.left, m.bottom - m.top,
                     SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    } else {
        SetWindowLongA(g_hwnd, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(g_hwnd, &saved);
        SetWindowPos(g_hwnd, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
}

double Window::seconds() {
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}
