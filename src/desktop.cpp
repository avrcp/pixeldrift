#include "desktop.h"
#include <dwmapi.h>

namespace drift {
namespace {
bool sameProcess(HWND w,DWORD pid) {
    DWORD actual=0;
    return w && GetWindowThreadProcessId(w,&actual) && actual==pid;
}
bool isClass(HWND w,const wchar_t* expected) {
    wchar_t name[96]{};
    return GetClassNameW(w,name,96) && wcscmp(name,expected)==0;
}
BOOL CALLBACK classicHost(HWND top,LPARAM param) {
    auto& desk=*reinterpret_cast<Desktop*>(param);
    if (!sameProcess(top,desk.pid)) return TRUE;
    HWND view=FindWindowExW(top,nullptr,L"SHELLDLL_DefView",nullptr);
    if (!view) return TRUE;
    HWND w=top;
    while ((w=FindWindowExW(nullptr,w,L"WorkerW",nullptr))) {
        if (!IsWindowVisible(w) || !sameProcess(w,desk.pid)) continue;
        RECT rect{};
        if (!GetWindowRect(w,&rect) || rect.left>desk.screen.left || rect.top>desk.screen.top ||
            rect.right<desk.screen.right || rect.bottom<desk.screen.bottom) continue;
        desk.icons=view; desk.host=desk.worker=w;
        return FALSE;
    }
    return TRUE;
}
struct Survey { const Desktop* d; Coverage grid; };
BOOL CALLBACK accumulate(HWND w,LPARAM p) {
    auto& s=*reinterpret_cast<Survey*>(p);
    if (!IsWindowVisible(w) || IsIconic(w) || w==s.d->prog || w==s.d->host ||
        w==s.d->worker || w==GetAncestor(s.d->icons,GA_ROOT)) return TRUE;
    LONG_PTR flags=GetWindowLongPtrW(w,GWL_EXSTYLE);
    if (flags&WS_EX_TRANSPARENT) return TRUE;
    RECT rect{};
    if (!GetWindowRect(w,&rect) || rect.right<=s.grid.area.l || rect.bottom<=s.grid.area.t ||
        rect.left>=s.grid.area.r || rect.top>=s.grid.area.b) return TRUE;
    if(isClass(w,L"WorkerW") || isClass(w,L"Progman") || isClass(w,L"Shell_TrayWnd") ||
       isClass(w,L"Shell_SecondaryTrayWnd")) return TRUE;
    if (flags&WS_EX_LAYERED) {
        BYTE alpha=255; DWORD how=0; COLORREF key=0;
        if (!GetLayeredWindowAttributes(w,&key,&alpha,&how) ||
            (how&LWA_COLORKEY) || ((how&LWA_ALPHA) && alpha<250)) return TRUE;
    }
    DWORD hidden=0;
    if (SUCCEEDED(DwmGetWindowAttribute(w,DWMWA_CLOAKED,&hidden,sizeof hidden)) && hidden) return TRUE;
    RECT frame{};
    if (SUCCEEDED(DwmGetWindowAttribute(w,DWMWA_EXTENDED_FRAME_BOUNDS,&frame,sizeof frame))) rect=frame;
    return !s.grid.add({rect.left,rect.top,rect.right,rect.bottom});
}
} // namespace

bool Desktop::locate() {
    *this={};
    MONITORINFO m{}; m.cbSize=sizeof m;
    if(!GetMonitorInfoW(MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY),&m)) return false;
    screen=m.rcMonitor; work=m.rcWork;
    prog=FindWindowW(L"Progman",nullptr);
    if(!prog || !GetWindowThreadProcessId(prog,&pid) || !sameProcess(GetShellWindow(),pid)) return false;
    // Ask Explorer to split its wallpaper and icon layers. This message is
    // undocumented, so verify the resulting tree rather than the return code.
    DWORD_PTR result=0;
    SendMessageTimeoutW(prog,0x052c,0xd,1,SMTO_ABORTIFHUNG|SMTO_BLOCK,700,&result);
    raised=(GetWindowLongPtrW(prog,GWL_EXSTYLE)&WS_EX_NOREDIRECTIONBITMAP)!=0;
    if (raised) {
        host=prog;
        icons=FindWindowExW(prog,nullptr,L"SHELLDLL_DefView",nullptr);
        if(icons) worker=FindWindowExW(prog,icons,L"WorkerW",nullptr);
    } else {
        EnumWindows(classicHost,reinterpret_cast<LPARAM>(this));
    }
    return sameProcess(icons,pid) && sameProcess(worker,pid) && IsWindowVisible(host);
}

bool Desktop::place(HWND surface) const {
    POINT origin{screen.left,screen.top};
    if(!ScreenToClient(host,&origin)) return false;
    return SetWindowPos(surface,raised ? icons : HWND_TOP,origin.x,origin.y,
                        screen.right-screen.left,screen.bottom-screen.top,
                        SWP_NOACTIVATE | SWP_SHOWWINDOW) && valid(surface);
}

bool Desktop::valid(HWND surface) const {
    if(!surface || GetParent(surface)!=host || !sameProcess(prog,pid) || !sameProcess(worker,pid)
        || !sameProcess(icons,pid) || !isClass(worker,L"WorkerW") ||
        !isClass(icons,L"SHELLDLL_DefView") || !IsWindowVisible(surface)) return false;
    if(!raised) return host==worker && GetAncestor(icons,GA_ROOT)!=worker;
    if(GetParent(icons)!=prog || GetParent(worker)!=prog) return false;
    // Never move or hide another program's window to fix our own stacking.
    bool found=false;
    HWND w=icons;
    for(int i=0;i<128 && (w=GetWindow(w,GW_HWNDNEXT));++i) {
        if(w==surface) found=true;
        if(w==worker) return found;
    }
    return false;
}
bool Desktop::covered() const {
    Survey s{this,{{work.left,work.top,work.right,work.bottom}}};
    EnumWindows(accumulate,reinterpret_cast<LPARAM>(&s));
    return s.grid.full();
}
} // namespace drift
