#include "settings.h"
#include "desktop.h"
#include "tiles.h"
#include "layer.h"
#include "composition.h"
#include "reaction.h"
#include "activity.h"
#include "pet_window.h"
#include "chibi_preview.h"
#include <shellapi.h>
#include <dwmapi.h>
#include <wtsapi32.h>
#include <cwchar>
#include <iterator>

namespace drift {
namespace {
constexpr wchar_t surfaceClass[]=L"PixelDrift.Surface.6D19";
constexpr wchar_t previewClass[]=L"PixelDrift.Preview.6D19";
constexpr wchar_t title[]=L"浮光  ·  PixelDrift";
constexpr const wchar_t* stateNames[]={L"播放中",L"已暂停",L"桌面已遮挡",L"已锁屏",
    L"显示器已关闭",L"电池供电已暂停",L"正在重连桌面",L"预览已最小化"};
constexpr const wchar_t* backendNames[]={L"自动选择",L"GDI 局部更新",L"Direct3D 11",L"轻量合成"};
constexpr UINT trayEvent=WM_APP+12;
constexpr wchar_t quickClass[]=L"PixelDrift.QuickControls.6D19";
constexpr int quickAction=501, quickContext=502, quickMore=503;

// Tray rectangles are in screen coordinates, including negative secondary
// monitor positions. Stay within that monitor's work area.
RECT quickPlacement(RECT work, RECT anchor, int width, int height, int gap) {
    const LONG w=std::clamp<LONG>(width,1,work.right-work.left);
    const LONG h=std::clamp<LONG>(height,1,work.bottom-work.top);
    const LONG x=std::clamp(anchor.right-w,work.left,work.right-w);
    const LONG above=anchor.top-h-gap, below=anchor.bottom+gap;
    const LONG y=std::clamp(above>=work.top?above:below,work.top,work.bottom-h);
    return {x,y,x+w,y+h};
}
constexpr double never=1.e15;
double now() { return secondsNow(); }

World world;
struct Engine {
    HINSTANCE instance{};
    HWND control{},surface{},quick{},quickTitle{},quickStatus{};
    HWND quickButtons[3]{};
    HFONT quickFont{},quickHeading{};
    HICON icon{};
    UINT taskbar{};
    Settings cfg;
    Options opts;
    Policy policy;
    Reaction reaction;
    Activity activity;
    PetWindow pet;
    ChibiPreview demo;
    bool pendingPulse=false;
    Layer layer;
    Desktop desktop;
    Composition gpu;
    Tiles gdi;
    Backend actual=Backend::Auto;
    unsigned long long frames=0;
    double elapsed=0, nextCheck=0;
    bool needsAttach=true, needsFrame=false, tray=false, closing=false, menuOpen=false, unsaved=false;
    int failures=0;
    State lastState=State::Retry;
    int lastRate=-1;
    bool petUnsaved=false;
    int rate() const {
        const int cap=opts.petOnly?0:policy.fps(cfg.fps);
        return cap && opts.chibiPreview?demo.frameLimit(now(),cap):cap;
    }
    void closeSurface();
    bool attach();
    bool makeSurface(Backend backend, int width, int height);
    bool paintFrame();
    void resetInput();
    void interact();
    void monitor();
    void updateTray(bool force);
    void showMenu();
    void showQuick();
    void updateQuick();
    void layoutQuick();
    LRESULT quickMessage(HWND w,UINT m,WPARAM wp,LPARAM lp);
    void command(int id,int launchStyle=-1);
    LRESULT message(HWND w,UINT msg,WPARAM wp,LPARAM lp);
    int run();
};
Engine app;

LRESULT CALLBACK surfaceProc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_NCHITTEST: return HTTRANSPARENT;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT p{};
        HDC dc=BeginPaint(w,&p);
        if (w==app.surface && app.actual==Backend::Gdi) app.gdi.repaint(dc);
        EndPaint(w,&p);
        return 0;
    }
    case WM_NCDESTROY:
        if (w==app.surface) {
            app.surface=nullptr;
            app.policy.ready=false;
            app.needsAttach=true;
            app.nextCheck=now()+.5;
        }
        break;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
LRESULT CALLBACK controlProc(HWND w,UINT m,WPARAM wp,LPARAM lp) {
    return app.message(w,m,wp,lp);
}
void Engine::closeSurface() {
    resetInput();
    policy.ready=false;
    layer.close(); gpu.close(); gdi.close();
    actual=Backend::Auto;
    HWND old=surface;
    surface=nullptr;
    if (old && IsWindow(old)) DestroyWindow(old);
}
bool Engine::makeSurface(Backend backend,int width,int height) {
    DWORD extra=WS_EX_NOACTIVATE;
    if(backend==Backend::Gpu || backend==Backend::Layer) extra|=WS_EX_NOREDIRECTIONBITMAP;
    else if(!opts.preview && desktop.raised) extra|=WS_EX_LAYERED;
    HWND parent=opts.preview ? control : desktop.host;
    surface=CreateWindowExW(extra,surfaceClass,L"",WS_CHILD|WS_CLIPSIBLINGS,
                            0,0,width,height,parent,nullptr,instance,nullptr);
    if (!surface) return false;
    if ((extra&WS_EX_LAYERED) && !SetLayeredWindowAttributes(surface,0,255,LWA_ALPHA)) return false;
    actual=backend;
    if (backend==Backend::Gpu) {
        if (FAILED(gpu.open(surface,width,height,world.smooth(),world.width(),world.height()))) return false;
    } else if(backend==Backend::Layer) {
        if(!layer.open(surface,width,height,world.smooth(),world.width(),world.height())) return false;
    } else if (!gdi.open(surface,width,height,world.smooth(),world.width(),world.height())) return false;
    if(opts.preview) ShowWindow(surface,SW_SHOWNOACTIVATE);
    else if(!desktop.place(surface)) return false;
    if(!paintFrame()) return false;
    policy.ready=true;
    return true;
}

bool Engine::attach() {
    closeSurface();
    RECT rc{};
    if(opts.preview) {
        if(!GetClientRect(control,&rc)) return false;
    } else {
        if(!desktop.locate()) return false;
        rc=desktop.screen;
    }
    int width=rc.right-rc.left, height=rc.bottom-rc.top;
    if(width<=0 || height<=0) return false;
    // Try the small DWM visual first. Drivers are delay-loaded, so normal
    // playback never initializes Direct3D. A forced backend stays explicit.
    for(auto backend:{Backend::Layer,Backend::Gdi,Backend::Gpu}) {
        if(cfg.backend!=Backend::Auto && cfg.backend!=backend) continue;
        if(makeSurface(backend,width,height)) return true;
        closeSurface();
    }
    return false;
}

void Engine::resetInput() {
    activity={};
    reaction.clear();
    pendingPulse=false;
    if(opts.chibiPreview) demo.reset(now());
}
void Engine::interact() {
    if(!cfg.interaction || policy.state()!=State::Active || menuOpen) return;
    HWND active=GetForegroundWindow();
    HWND root=opts.preview?control:GetAncestor(desktop.icons,GA_ROOT);
    if(!active || !root || (active!=root && (opts.preview || active!=desktop.prog))) {
        if(opts.chibiPreview) { activity={}; pendingPulse=false; reaction.clear(); }
        else resetInput();
        return;
    }
    RECT r{};
    if(!GetWindowRect(surface,&r) || IsRectEmpty(&r)) { resetInput(); return; }
    POINT p{};
    bool over=GetCursorPos(&p) && PtInRect(&r,p);
    if(over) {
        HWND top=GetAncestor(WindowFromPoint(p),GA_ROOT);
        over=top && (top==root || (!opts.preview && (top==desktop.prog || top==desktop.host)));
    }
    if(!over) {
        if(!opts.preview) { resetInput(); return; }
        activity.armed=false;
        // A focused preview can receive keys with the pointer outside it.
        if(!pendingPulse) { reaction.draw(world,now()); return; }
        p={(r.left+r.right)/2,(r.top+r.bottom)/2};
    }
    LASTINPUTINFO last{sizeof(last),0};
    if(!opts.preview && !GetLastInputInfo(&last)) { resetInput(); return; }
    double t=now();
    auto a=activity.sample(p.x,p.y,last.dwTime,pendingPulse,t);
    pendingPulse=false;
    auto pos=Activity::map(float(p.x-r.left),float(p.y-r.top),r.right-r.left,r.bottom-r.top,
        world.width(),world.height(),actual==Backend::Gdi && !world.smooth());
    if(a.move) reaction.move(pos.x,pos.y,t);
    if(a.pulse) reaction.pulse(pos.x,pos.y,t);
    reaction.draw(world,t);
}
bool Engine::paintFrame() {
    if (!surface) return false;
    world.render(elapsed,cfg.density);
    interact();
    if(opts.chibiPreview)
        demo.draw(world.frame,world.width(),world.height(),now(),!cfg.interaction,world.scene==Scene::Moonvale);
    bool ok=actual==Backend::Layer ? layer.draw(world.frame) :
        actual==Backend::Gdi ? gdi.draw(world.frame) : SUCCEEDED(gpu.draw(world.frame));
    if(ok) { ++frames; needsFrame=false; }
    return ok;
}

void Engine::monitor() {
    SYSTEM_POWER_STATUS p{};
    if(GetSystemPowerStatus(&p)) {
        policy.battery=p.ACLineStatus==0;
        policy.saver=p.SystemStatusFlag==1;
    }
    policy.freezeBattery=cfg.freezeBattery;
    nextCheck=now()+.95;
    if(policy.off || policy.locked || policy.minimized) { nextCheck=now()+15; return; }
    if(opts.petOnly) {
        policy.ready=true; policy.covered=false;
        nextCheck=now()+5;
        return;
    }
    if (needsAttach || !surface || (!opts.preview && !desktop.valid(surface))) {
        needsAttach=false;
        if (!attach()) {
            ++failures;
            needsAttach=true;
            nextCheck=now()+(failures<4?2.:12.);
            return;
        }
        failures=0;
        updateTray(true);
    }
    policy.covered=!opts.preview && cfg.autoPause && !policy.manual &&
                     !(policy.freezeBattery && policy.battery) && desktop.covered();
    if (policy.manual || (policy.freezeBattery && policy.battery)) nextCheck=now()+5;
}

void Engine::updateTray(bool force) {
    State s=policy.state();
    int hz=rate();
    if (!force && s==lastState && lastRate==hz && (opts.preview || tray)) return;
    lastState=s; lastRate=hz;
    wchar_t detail[112]{};
    swprintf_s(detail,L"浮光  ·  %s    %s    %d FPS%s", sceneDef(cfg.scene).name,stateNames[int(s)],hz,
               (unsaved || petUnsaved)?L"  ·  设置未写入":L"");
    if(opts.petOnly) swprintf_s(detail,L"浮光  ·  双剑修仙    %s%s",stateNames[int(s)],
                                  petUnsaved?L"  ·  设置未写入":L"");
    else if(cfg.pet.enabled) wcscat_s(detail,L"  ·  双剑");
    if (opts.preview) {
        wchar_t text[196]{};
        if(opts.chibiPreview)
            swprintf_s(text,L"%s  |  敲键试剑   点青岚互动   Tab 换色   空格暂停   Esc 退出",detail);
        else swprintf_s(text,L"%s    |    ← → 切换    空格 暂停    右键 设置    Esc 退出",detail);
        SetWindowTextW(control,text);
        return;
    }
    updateQuick();
    NOTIFYICONDATAW n{}; n.cbSize=sizeof n; n.hWnd=control; n.uID=1;
    n.hIcon=icon; n.uCallbackMessage=trayEvent; n.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;
    wcscpy_s(n.szTip,detail);
    if(closing) { Shell_NotifyIconW(NIM_DELETE,&n); tray=false; return; }
    tray=Shell_NotifyIconW(tray?NIM_MODIFY:NIM_ADD,&n)!=FALSE;
}

LRESULT CALLBACK quickProc(HWND w,UINT m,WPARAM wp,LPARAM lp) {
    return app.quickMessage(w,m,wp,lp);
}

void Engine::layoutQuick() {
    RECT bounds{};
    if(!quick || !GetClientRect(quick,&bounds)) return;
    UINT dpi=GetDpiForWindow(quick);
    if(!dpi) dpi=USER_DEFAULT_SCREEN_DPI;
    auto px=[&](int n){ return MulDiv(n,int(dpi),USER_DEFAULT_SCREEN_DPI); };
    HFONT ordinary=CreateFontW(-px(14),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");
    HFONT heading=CreateFontW(-px(20),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");
    auto font=[](HWND w,HFONT f) {
        SendMessageW(w,WM_SETFONT,f?WPARAM(f):WPARAM(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
    };
    font(quickTitle,heading);
    font(quickStatus,ordinary);
    for(HWND button:quickButtons) font(button,ordinary);
    if(quickFont) DeleteObject(quickFont);
    if(quickHeading) DeleteObject(quickHeading);
    quickFont=ordinary;
    quickHeading=heading;
    const int inset=px(16), gap=px(8), width=std::max(0,int(bounds.right)-2*inset);
    MoveWindow(quickTitle,inset,px(13),width,px(27),TRUE);
    MoveWindow(quickStatus,inset,px(42),width,px(22),TRUE);
    const int available=std::max(0,width-2*gap);
    for(int i=0;i<3;++i) {
        const int left=i*available/3, right=(i+1)*available/3;
        MoveWindow(quickButtons[i],inset+i*gap+left,px(75),right-left,px(34),TRUE);
    }
}

void Engine::updateQuick() {
    if(!quick || !IsWindowVisible(quick)) return;
    SetWindowTextW(quickTitle,opts.petOnly?L"青岚 · 双剑":sceneDef(cfg.scene).name);
    wchar_t status[100]{};
    if(opts.petOnly) swprintf_s(status,L"%s%s",stateNames[int(policy.state())],
        pet.failed?L" · 悬浮窗重试中":L"");
    else swprintf_s(status,L"%s · %d FPS · 桌宠%s",stateNames[int(policy.state())],rate(),
        cfg.pet.enabled?L"已开启":L"已关闭");
    SetWindowTextW(quickStatus,status);
    SetWindowTextW(quickButtons[0],policy.manual?L"继续播放":L"暂停播放");
    SetWindowTextW(quickButtons[1],opts.petOnly?L"唤起灵阵":L"下一幕");
}

void Engine::showQuick() {
    if(opts.preview || menuOpen || closing || policy.locked || policy.off) return;
    RECT anchor{};
    NOTIFYICONIDENTIFIER id{};
    id.cbSize=sizeof id; id.hWnd=control; id.uID=1;
    if(FAILED(Shell_NotifyIconGetRect(&id,&anchor))) {
        POINT cursor{};
        if(!GetCursorPos(&cursor)) { showMenu(); return; }
        anchor={cursor.x,cursor.y,cursor.x,cursor.y};
    }
    const HMONITOR monitor=MonitorFromRect(&anchor,MONITOR_DEFAULTTONEAREST);
    MONITORINFO info{}; info.cbSize=sizeof info;
    if(!GetMonitorInfoW(monitor,&info)) { showMenu(); return; }
    if(!quick) {
        WNDCLASSW klass{};
        klass.hInstance=instance; klass.lpfnWndProc=quickProc; klass.lpszClassName=quickClass;
        klass.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        klass.hbrBackground=GetSysColorBrush(COLOR_WINDOW);
        if(!RegisterClassW(&klass) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) { showMenu(); return; }
        quick=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_CONTROLPARENT,quickClass,L"浮光快捷控制",
            WS_POPUP|WS_BORDER|WS_CLIPCHILDREN,anchor.left,anchor.top,1,1,control,nullptr,instance,nullptr);
        if(!quick) { showMenu(); return; }
        const DWORD corner=2; // DWMWCP_ROUND, optional on Windows 11.
        DwmSetWindowAttribute(quick,33,&corner,sizeof corner); // DWMWA_WINDOW_CORNER_PREFERENCE
        quickTitle=CreateWindowW(L"STATIC",L"",WS_CHILD|WS_VISIBLE|SS_ENDELLIPSIS,0,0,0,0,quick,nullptr,instance,nullptr);
        quickStatus=CreateWindowW(L"STATIC",L"",WS_CHILD|WS_VISIBLE|SS_ENDELLIPSIS,0,0,0,0,quick,nullptr,instance,nullptr);
        for(int i=0;i<3;++i)
            quickButtons[i]=CreateWindowW(L"BUTTON",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_PUSHBUTTON,
                0,0,0,0,quick,reinterpret_cast<HMENU>(INT_PTR(quickAction+i)),instance,nullptr);
        if(!quickTitle || !quickStatus || !quickButtons[0] || !quickButtons[1] || !quickButtons[2]) {
            DestroyWindow(quick); showMenu(); return;
        }
        SetWindowTextW(quickButtons[2],L"完整设置");
    } else {
        // Move to the target monitor before reading the popup's effective DPI.
        SetWindowPos(quick,nullptr,anchor.left,anchor.top,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
    }
    UINT dpi=GetDpiForWindow(quick);
    if(!dpi) dpi=USER_DEFAULT_SCREEN_DPI;
    auto px=[&](int n){ return MulDiv(n,int(dpi),USER_DEFAULT_SCREEN_DPI); };
    const RECT r=quickPlacement(info.rcWork,anchor,px(326),px(125),px(8));
    SetWindowPos(quick,HWND_TOPMOST,r.left,r.top,r.right-r.left,r.bottom-r.top,
        SWP_NOACTIVATE|SWP_SHOWWINDOW);
    layoutQuick();
    updateQuick();
    if(!SetForegroundWindow(quick) && GetForegroundWindow()!=quick) {
        // A denied activation would otherwise leave a topmost popup that
        // cannot receive Escape or an inactive-window notification.
        ShowWindow(quick,SW_HIDE);
        showMenu();
        return;
    }
    SetFocus(quickButtons[0]);
}

LRESULT Engine::quickMessage(HWND w,UINT m,WPARAM wp,LPARAM lp) {
    switch(m) {
    case WM_ACTIVATE:
        if(LOWORD(wp)==WA_INACTIVE) ShowWindow(w,SW_HIDE);
        return 0;
    case WM_CLOSE:
        ShowWindow(w,SW_HIDE); return 0;
    case WM_DPICHANGED:
        if (const auto* r=reinterpret_cast<const RECT*>(lp)) {
            SetWindowPos(w,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,
                SWP_NOZORDER|SWP_NOACTIVATE);
            layoutQuick();
        }
        return 0;
    case WM_COMMAND:
        if(LOWORD(wp)==IDCANCEL) { ShowWindow(w,SW_HIDE); return 0; }
        if(HIWORD(wp)!=BN_CLICKED) break;
        switch(LOWORD(wp)) {
        case quickAction: command(Toggle); return 0;
        case quickContext:
            command(opts.petOnly?int(PetAura):selectSceneCommand((int(cfg.scene)+1)%sceneCount)); return 0;
        case quickMore: showMenu(); return 0;
        }
        break;
    case WM_NCDESTROY:
        quick=nullptr;
        if(quickFont) DeleteObject(quickFont);
        if(quickHeading) DeleteObject(quickHeading);
        quickFont=quickHeading=nullptr;
        break;
    }
    return DefWindowProcW(w,m,wp,lp);
}

void Engine::showMenu() {
    if (menuOpen || closing) return;
    if(quick) ShowWindow(quick,SW_HIDE);
    menuOpen=true;
    HMENU menu=CreatePopupMenu();
    auto item=[&](int id,const wchar_t* label,bool checked=false) {
        AppendMenuW(menu,MF_STRING|(checked?MF_CHECKED:0),id,label);
    };
    auto split=[&] { AppendMenuW(menu,MF_SEPARATOR,0,nullptr); };
    wchar_t info[112]{};
    swprintf_s(info,L"浮光    %s  ·  %d FPS  ·  %s",stateNames[int(policy.state())],
        rate(),actual==Backend::Auto?L"等待桌面":backendNames[int(actual)]);
    if(opts.petOnly) swprintf_s(info,L"浮光    双剑修仙  ·  %s",stateNames[int(policy.state())]);
    AppendMenuW(menu,MF_DISABLED|MF_GRAYED,0,info);
    if (unsaved || petUnsaved) AppendMenuW(menu,MF_DISABLED|MF_GRAYED,0,L"目录不可写，本次设置仅在内存中生效");
    split();
    auto choices=[&](int base,const wchar_t* label,const wchar_t* const* items,int n,int checked) {
        HMENU sub=CreatePopupMenu();
        for(int i=0;i<n;++i) AppendMenuW(sub,MF_STRING|(checked==i?MF_CHECKED:0),base+i,items[i]);
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(sub),label);
    };
    if(!opts.preview) {
        if(!opts.petOnly) item(cfg.pet.enabled?PetHide:PetShow,L"桌宠    青岚 · 双剑",cfg.pet.enabled);
        if(cfg.pet.enabled) {
            HMENU parent=menu;
            if(!opts.petOnly) menu=CreatePopupMenu();
            const wchar_t* styles[]{L"青岚原画",L"Q 版像素青岚"};
            const wchar_t* themes[]{L"碧玉 · 霜蓝",L"鎏金 · 朱霞",L"紫霄 · 月白"};
            const wchar_t* sizes[]{L"小",L"标准",L"大"};
            if(pet.failed) AppendMenuW(menu,MF_DISABLED|MF_GRAYED,0,L"悬浮窗创建失败，正在重试");
            else if(cfg.pet.input && !pet.listening && !policy.manual && !policy.locked && !policy.off &&
                    !(policy.battery && cfg.freezeBattery))
                AppendMenuW(menu,MF_DISABLED|MF_GRAYED,0,L"键鼠联动暂不可用，正在重试");
            choices(PetStyle0,L"画风",styles,2,cfg.pet.style);
            choices(PetTheme0,L"剑光配色",themes,3,cfg.pet.theme);
            choices(PetSize0,L"桌宠大小",sizes,3,cfg.pet.size);
            item(PetReact,L"桌宠跨应用键鼠联动",cfg.pet.input);
            item(PetLock,L"鼠标穿透（托盘可解除）",cfg.pet.pass);
            item(PetHome,L"回到主屏右下角");
            item(PetAura,L"唤起灵阵");
            if(!opts.petOnly) {
                AppendMenuW(parent,MF_POPUP,reinterpret_cast<UINT_PTR>(menu),L"双剑设置");
                menu=parent;
            } else item(WithWallpaper,L"同时开启动态壁纸");
        }
        split();
    }
    if(!opts.petOnly) {
        for(int i=0;i<sceneCount;++i) {
            auto& def=sceneDef(Scene(i));
            if(i && def.smooth!=sceneDef(Scene(i-1)).smooth) split();
            wchar_t label[60]{};
            if(i<10) swprintf_s(label,L"&%d    %s\t%s",i==9?0:i+1,def.name,def.smooth?L"柔光":L"像素");
            else swprintf_s(label,L"%d    %s\t%s",i+1,def.name,def.smooth?L"柔光":L"像素");
            item(selectSceneCommand(i),label,i==int(cfg.scene));
        }
        split();
        const wchar_t* fpsNames[]{L"6 FPS    省电",L"12 FPS    默认",L"20 FPS",L"30 FPS"};
        const wchar_t* amountNames[]{L"稀疏    50%",L"标准    100%",L"密集    150%"};
        const wchar_t* speedNames[]{L"0.5 倍    舒缓",L"1 倍    默认",L"1.5 倍",L"2 倍"};
        choices(Rate0,L"帧率上限",fpsNames,4,int(std::find(rates,rates+4,cfg.fps)-rates));
        choices(Density0,L"粒子密度",amountNames,3,int(std::find(amounts,amounts+3,cfg.density)-amounts));
        choices(Speed0,L"动画速度",speedNames,4,int(std::find(speeds,speeds+4,cfg.speed)-speeds));
        choices(Backend0,L"渲染方式",backendNames,4,int(cfg.backend));
        item(ToggleInteraction,opts.chibiPreview?L"窗口内键鼠联动":L"壁纸鼠标与键盘联动",cfg.interaction);
        if(!opts.preview) item(ToggleCover,L"桌面被遮挡时暂停",cfg.autoPause);
    }
    item(ToggleBattery,L"电池供电时暂停",cfg.freezeBattery);
    split();
    item(Toggle,policy.manual?L"继续播放":L"暂停播放");
    if(!opts.preview && !opts.petOnly) item(Reconnect,L"重新连接桌面");
    item(Quit,opts.preview?L"关闭预览":opts.petOnly?L"退出桌宠":L"退出并还原桌面");
    POINT pt{}; GetCursorPos(&pt);
    SetForegroundWindow(control);
    int result=TrackPopupMenu(menu,TPM_RIGHTBUTTON|TPM_RETURNCMD|TPM_NONOTIFY,
                              pt.x,pt.y,0,control,nullptr);
    PostMessageW(control,WM_NULL,0,0);
    DestroyMenu(menu);
    menuOpen=false;
    if(result) command(result);
}

void Engine::command(int id,int launchStyle) {
    bool persist=false;
    if(id==Quit) { closing=true; if(menuOpen) EndMenu(); return; }
    if(id==Menu) { showMenu(); return; }
    if(id>=PetShow && id<PetSize0+3) {
        if(opts.preview) return;
        auto& p=cfg.pet;
        if(id==PetShow) p.enabled=true;
        else if(id==PetHide && !opts.petOnly) p.enabled=false;
        else if(id==PetLock) p.pass=!p.pass;
        else if(id==PetReact) p.input=!p.input;
        else if(id==PetHome) { p.x=p.y=PetSettings::home; pet.resetLayout(); }
        else if(id==PetAura) { pet.greet(); return; }
        else if(id==PetMoved) { p.x=pet.position.x; p.y=pet.position.y; }
        else if(id==WithWallpaper) {
            if(opts.petOnly) {
                if(!world.reset(cfg.scene)) return;
                opts.petOnly=false; policy.ready=false; needsAttach=true;
            }
            p.enabled=true;
        }
        else if(id>=PetStyle0 && id<PetStyle0+2) p.style=id-PetStyle0;
        else if(id>=PetTheme0 && id<PetTheme0+3) p.theme=id-PetTheme0;
        else if(id>=PetSize0 && id<PetSize0+3) p.size=id-PetSize0;
        else return;
        if((id==PetShow || id==WithWallpaper) && launchStyle>=0) p.style=launchStyle;
        if(!opts.benchmark && launchStyle<0) petUnsaved=!cfg.savePet(opts.petOnly);
        nextCheck=0; updateTray(true);
        return;
    }
    // A launcher can change an existing desktop or upgrade a standalone pet.
    // Like startup overrides this changes the session, not the saved defaults.
    const auto selection=decodeSceneCommand(id);
    const bool launch=selection.launch;
    if(launch && opts.preview) return;
    if(!launch && opts.petOnly && id!=Toggle && id!=Pause && id!=Resume && id!=ToggleBattery) return;
    if(id==Toggle || id==Pause || id==Resume) policy.manual=(id==Toggle?!policy.manual:id==Pause);
    else if(id==ToggleCover) { cfg.autoPause=!cfg.autoPause; persist=true; }
    else if(id==ToggleBattery) { cfg.freezeBattery=!cfg.freezeBattery; persist=true; }
    else if(id==ToggleInteraction) {
        cfg.interaction=!cfg.interaction; resetInput(); needsFrame=true; persist=true;
    }
    else if(id==Reconnect) { needsAttach=true; failures=0; }
    else if (selection.index>=0) {
        const int oldW=world.width(),oldH=world.height();
        if(!world.reset(Scene(selection.index))) return;
        if(launch) {
            if(opts.petOnly) { opts.petOnly=false; policy.ready=false; needsAttach=true; }
            if(selection.mode!=SceneLaunch::Keep) cfg.pet.enabled=selection.mode==SceneLaunch::Pair;
            if(launchStyle>=0) cfg.pet.style=launchStyle;
        }
        cfg.scene=world.scene;
        resetInput();
        if(oldW!=world.width() || oldH!=world.height()) {
            // No renderer may read the new frame using its previous pitch.
            closeSurface();
            needsAttach=true;
        }
        elapsed=0; needsFrame=true; persist=!launch;
    } else if (id>=Rate0 && id<Rate0+4) { cfg.fps=rates[id-Rate0]; persist=true; }
    else if (id>=Density0 && id<Density0+3) {
        cfg.density=amounts[id-Density0]; needsFrame=true; persist=true;
    } else if (id>=Backend0 && id<Backend0+4) {
        cfg.backend=Backend(id-Backend0); needsAttach=true; persist=true;
    } else if(id>=Speed0 && id<Speed0+4) {
        cfg.speed=speeds[id-Speed0]; persist=true;
    }
    if(persist && !opts.preview && !opts.benchmark) unsaved=!cfg.save();
    nextCheck=0;
    updateTray(true);
}

LRESULT Engine::message(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(taskbar && msg==taskbar && !opts.preview) {
        if(quick) ShowWindow(quick,SW_HIDE);
        tray=false; needsAttach=true; nextCheck=now()+.6; return 0;
    }
    switch(msg) {
    case WM_ERASEBKGND: return 1;
    case WM_CLOSE: command(Quit); return 0;
    case WM_QUERYENDSESSION: return TRUE;
    case WM_ENDSESSION: if(wp) command(Quit); return 0;
    case WM_DISPLAYCHANGE:
        if(quick) ShowWindow(quick,SW_HIDE);
        pet.resetLayout(); needsAttach=true; nextCheck=now()+.5; return 0;
    case WM_SETTINGCHANGE:
        if(wp==SPI_SETWORKAREA || wp==SPI_SETDESKWALLPAPER) {
            if(quick) ShowWindow(quick,SW_HIDE);
            pet.resetLayout(); needsAttach=true; nextCheck=now()+.5;
        }
        break;
    case WM_WTSSESSION_CHANGE:
        if(wp==WTS_SESSION_LOCK || wp==WTS_CONSOLE_DISCONNECT || wp==WTS_REMOTE_DISCONNECT)
            policy.locked=true;
        if(wp==WTS_SESSION_UNLOCK || wp==WTS_CONSOLE_CONNECT || wp==WTS_REMOTE_CONNECT)
            policy.locked=false;
        if(policy.locked && quick) ShowWindow(quick,SW_HIDE);
        nextCheck=0; return 0;
    case WM_POWERBROADCAST:
        if(wp==PBT_POWERSETTINGCHANGE && lp) {
            auto change=reinterpret_cast<POWERBROADCAST_SETTING*>(lp);
            if (change->PowerSetting==GUID_SESSION_DISPLAY_STATUS && change->DataLength==sizeof(DWORD))
                policy.off=change->Data[0]==0;
        }
        if(wp==PBT_APMSUSPEND) policy.off=true;
        if(wp==PBT_APMRESUMEAUTOMATIC || wp==PBT_APMRESUMESUSPEND) policy.off=false;
        if(policy.off && quick) ShowWindow(quick,SW_HIDE);
        nextCheck=0; return TRUE;
    case WM_SIZE:
        if(opts.preview) { policy.minimized=wp==SIZE_MINIMIZED; nextCheck=0; }
        break;
    case WM_KILLFOCUS:
        if(opts.chibiPreview) resetInput();
        break;
    case WM_KEYDOWN:
        if(!opts.preview) break;
        if(lp&(1ll<<30)) return 0;
        if(wp==VK_ESCAPE) command(Quit);
        else if(const int i=sceneForKey(wp);i>=0) command(selectSceneCommand(i));
        else if(wp==VK_LEFT || wp==VK_RIGHT)
            command(selectSceneCommand((int(cfg.scene)+sceneCount+(wp==VK_LEFT?-1:1))%sceneCount));
        else if(wp==VK_SPACE) command(Toggle);
        else if(opts.chibiPreview && wp==VK_TAB) {
            if(policy.state()==State::Active) demo.theme=(demo.theme+1)%3;
        }
        else if(cfg.interaction && policy.state()==State::Active) {
            if(!opts.chibiPreview || world.scene!=Scene::Moonvale) pendingPulse=true;
            if(opts.chibiPreview) demo.type(now());
        }
        return 0;
    case WM_MOUSEMOVE:
    case WM_MOUSEWHEEL:
    case WM_MOUSEHWHEEL:
    case WM_LBUTTONDOWN:
        if(!opts.preview || !cfg.interaction || policy.state()!=State::Active) break;
        if(msg==WM_LBUTTONDOWN) pendingPulse=true;
        if(!opts.chibiPreview) break;
        if(msg==WM_MOUSEWHEEL || msg==WM_MOUSEHWHEEL) {
            demo.press(now(),false);
            pendingPulse=true;
        } else {
            RECT client{};
            if(GetClientRect(w,&client) && client.right>0 && client.bottom>0) {
                const auto at=Activity::map(float(short(LOWORD(lp))),float(short(HIWORD(lp))),
                    client.right,client.bottom,world.width(),world.height(),actual==Backend::Gdi && !world.smooth());
                const float u=at.x/world.width(),v=at.y/world.height();
                if(msg==WM_MOUSEMOVE) demo.move(now(),u,v);
                else demo.press(now(),ChibiPreview::onHero(world.width(),world.height(),u,v));
            }
        }
        return 0;
    case WM_CONTEXTMENU:
        if(opts.preview) showMenu();
        return 0;
    case trayEvent:
        if(lp==WM_RBUTTONUP) showMenu();
        else if(lp==WM_LBUTTONUP) showQuick();
        return 0;
    case applyMsg: command(int(wp),lp==1?0:lp==2?1:-1); return 0;
    case queryMsg:
        if(wp==sceneCapacityQuery) return sceneCount;
        switch(wp) {
        case 0: return int(policy.state());
        case 1: return LRESULT(frames);
        case 2: return rate();
        case 3: return int(actual);
        case 4: return int(cfg.scene);
        case 5: return cfg.density;
        case 6: return desktop.raised;
        case 7: return opts.preview?IsWindow(surface):desktop.valid(surface);
        case 8: return GetCurrentProcessId();
        case 9: return cfg.speed;
        case 10: return world.width();
        case 11: return world.height();
        case 12: return cfg.interaction;
        case 13: return cfg.pet.enabled;
        case 14: return opts.petOnly;
        case 15: return cfg.pet.style;
        case 16: return cfg.pet.theme;
        case 17: return cfg.pet.size;
        case 18: return cfg.pet.pass;
        case 19: return cfg.pet.input;
        case 20: return LRESULT(pet.frames);
        case 21: return pet.shown;
        case 22: return pet.listening;
        case 23: return opts.chibiPreview;
        case 24: return demo.actions;
        case 25: return demo.theme;
        }
        return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
int Engine::run() {
    taskbar=RegisterWindowMessageW(L"TaskbarCreated");
    icon=LoadIconW(instance,MAKEINTRESOURCEW(101));
    WNDCLASSW wc{};
    wc.hInstance=instance; wc.lpfnWndProc=surfaceProc; wc.lpszClassName=surfaceClass;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    if(!RegisterClassW(&wc)) return 5;
    wc.lpfnWndProc=controlProc; wc.hIcon=icon;
    wc.lpszClassName=opts.preview?previewClass:controlClass;
    if(!RegisterClassW(&wc)) return 5;
    DWORD style=opts.preview?WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN:WS_POPUP;
    RECT rc{0,0,960,600};
    if(opts.preview) {
        if(GetSystemMetrics(SM_CXSCREEN)<1000 || GetSystemMetrics(SM_CYSCREEN)<720) { rc.right=W; rc.bottom=H; }
        AdjustWindowRectExForDpi(&rc,style,FALSE,0,GetDpiForSystem());
    }
    control=CreateWindowExW(opts.preview?0:WS_EX_TOOLWINDOW,wc.lpszClassName,title,style,
        opts.preview?CW_USEDEFAULT:0,0,rc.right-rc.left,rc.bottom-rc.top,nullptr,nullptr,instance,nullptr);
    if (!control) return 5;
    bool wts=WTSRegisterSessionNotification(control,NOTIFY_FOR_THIS_SESSION)!=FALSE;
    auto display=RegisterPowerSettingNotification(control,&GUID_SESSION_DISPLAY_STATUS,DEVICE_NOTIFY_WINDOW_HANDLE);
    if(!opts.petOnly && !world.reset(cfg.scene)) {
        if(display) UnregisterPowerSettingNotification(display);
        if(wts) WTSUnRegisterSessionNotification(control);
        DestroyWindow(control);
        return 7;
    }
    if(opts.preview) ShowWindow(control,SW_SHOWNORMAL);
    else {
        SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
        PROCESS_POWER_THROTTLING_STATE eco{PROCESS_POWER_THROTTLING_CURRENT_VERSION,
            PROCESS_POWER_THROTTLING_EXECUTION_SPEED,PROCESS_POWER_THROTTLING_EXECUTION_SPEED};
        SetProcessInformation(GetCurrentProcess(),ProcessPowerThrottling,&eco,sizeof eco);
    }

    int lastFps=0;
    double due=never, previous=0;
    int exitCode=0;
    while(!closing) {
        MSG msg{};
        int budget=128;
        while(!closing && budget-- && PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
            if(msg.message==WM_QUIT) { closing=true; break; }
            if(quick && IsWindowVisible(quick) && IsDialogMessageW(quick,&msg)) continue;
            TranslateMessage(&msg); DispatchMessageW(&msg);
        }
        if(closing) break;
        if(now()>=nextCheck) monitor();
        updateTray(false);
        double t=now();
        double petDue=pet.tick(instance,control,cfg.pet,policy,t);
        int fps=rate();
        if(fps!=lastFps) {
            if(!fps) resetInput();
            if(!fps || !lastFps) previous=t;
            due=fps ? (opts.chibiPreview && fps>lastFps?t:t+1./fps) : never;
            lastFps=fps;
        }
        if(!opts.petOnly && policy.ready && (needsFrame || (fps && t>=due))) {
            if(fps) elapsed+=std::clamp(t-previous,0.,.25)*(.01*cfg.speed);
            previous=t;
            if(!paintFrame()) {
                closeSurface();
                needsAttach=true; nextCheck=now()+2;
                due=never; lastFps=0;
            } else if(fps && t>=due) {
                due+=1./fps;
                if(due<=t) due=t+1./fps;
            }
        }
        double wait=std::min({nextCheck,due,petDue})-now();
        if(wait<=0) continue;
        auto result=MsgWaitForMultipleObjectsEx(0,nullptr,DWORD(std::ceil(wait*1000.)),QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        if(result==WAIT_FAILED) { exitCode=6; break; }
    }
    closing=true;
    pet.close();
    if(quick) DestroyWindow(quick);
    if(!opts.preview) updateTray(true);
    closeSurface();
    if(display) UnregisterPowerSettingNotification(display);
    if(wts) WTSUnRegisterSessionNotification(control);
    DestroyWindow(control);
    return exitCode;
}
} // namespace
} // namespace drift

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int) {
    using namespace drift;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    app.instance=instance;
    app.cfg.load();
    int argc=0;
    auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    if(!argv) return 1;
    bool ok=app.opts.parse(argc,argv,app.cfg);
    LocalFree(argv);
    if (!ok) return 1;
    if(app.opts.action) return remote(FindWindowW(controlClass,nullptr),app.opts.action);
    HANDLE gate=nullptr;
    if(!app.opts.preview) {
        gate=CreateMutexW(nullptr,FALSE,L"Local\\PixelDrift_6D19");
        if(!gate) return 3;
        if(GetLastError()==ERROR_ALREADY_EXISTS) {
            CloseHandle(gate);
            int request=app.opts.petOnly?PetShow:app.opts.petRequest==PetShow?WithWallpaper:
                          app.opts.petRequest==PetHide?PetHide:Menu;
            if(!app.opts.petOnly && app.opts.sceneRequest>=0) {
                request=launchSceneCommand(app.opts.sceneRequest,app.opts.petRequest==PetShow?SceneLaunch::Pair:
                           app.opts.petRequest==PetHide?SceneLaunch::Solo:SceneLaunch::Keep);
            }
            // The first launcher may have acquired the mutex a few milliseconds
            // before it creates its controller. Wait only on duplicate launches.
            HWND target=FindWindowW(controlClass,nullptr);
            for(int retry=0;!target && retry<50;++retry) {
                Sleep(20);
                target=FindWindowW(controlClass,nullptr);
            }
            if(!app.opts.petOnly && app.opts.sceneRequest>=legacyScenes && target) {
                DWORD_PTR capacity=0;
                if(!SendMessageTimeoutW(target,queryMsg,sceneCapacityQuery,0,SMTO_ABORTIFHUNG,1500,&capacity) ||
                   capacity<=static_cast<DWORD_PTR>(app.opts.sceneRequest)) return 5;
            }
            return remote(target,request,app.opts.styleRequest);
        }
    }
    int result=app.run();
    if(gate) CloseHandle(gate);
    return result;
}
