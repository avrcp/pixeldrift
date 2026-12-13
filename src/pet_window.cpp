#include "pet_window.h"

namespace drift {
namespace {
constexpr double sleeping=1e15;
constexpr wchar_t petClass[]=L"PixelDrift.Pet.6D19";
RECT workArea(POINT point) {
    MONITORINFO m{}; m.cbSize=sizeof m;
    if(GetMonitorInfoW(MonitorFromPoint(point,MONITOR_DEFAULTTONEAREST),&m)) return m.rcWork;
    RECT rc{}; SystemParametersInfoW(SPI_GETWORKAREA,0,&rc,0); return rc;
}
POINT bounded(POINT p,RECT area,int w,int h) {
    return {std::clamp(p.x,area.left,std::max(area.left,area.right-w)),
            std::clamp(p.y,area.top,std::max(area.top,area.bottom-h))};
}
}
double secondsNow() {
    static const double hz=[] { LARGE_INTEGER v{}; QueryPerformanceFrequency(&v); return double(v.QuadPart); }();
    LARGE_INTEGER v{}; QueryPerformanceCounter(&v); return double(v.QuadPart)/hz;
}
bool PetWindow::open(HINSTANCE instance,HWND owner,const PetSettings& cfg,double t) {
    WNDCLASSW wc{};
    wc.hInstance=instance; wc.lpfnWndProc=proc; wc.lpszClassName=petClass;
    wc.hCursor=LoadCursorW(nullptr,IDC_HAND);
    if(!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return false;
    control=owner;
    bool home=cfg.x==PetSettings::home || cfg.y==PetSettings::home;
    position=home?POINT{0,0}:POINT{cfg.x,cfg.y};
    pass=cfg.pass;
    hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TOPMOST|
                          (pass?WS_EX_TRANSPARENT:0),petClass,L"浮光 · 双剑修仙",WS_POPUP,
                          position.x,position.y,1,1,nullptr,nullptr,instance,this);
    if(!hwnd) return false;
    motion.begin(t); resetLayout();
    dc=CreateCompatibleDC(nullptr);
    return dc!=nullptr;
}
void PetWindow::releaseFrame() {
    if(original) SelectObject(dc,original);
    if(bitmap) DeleteObject(bitmap);
    bitmap=nullptr; original=nullptr; pixels=nullptr; width=height=0;
    samples.reset();
}
void PetWindow::close() {
    active=false; interactive=false;
    cancel();
    configureInput(false,0);
    if(hwnd) DestroyWindow(hwnd);
    hwnd=nullptr; control=nullptr;
    listening=shown=false;
    releaseFrame();
    if(dc) DeleteDC(dc);
    dc=nullptr; layout=true;
    lastSize=lastStyle=lastTheme=-1; due=nextRegister=0;
}
bool PetWindow::resize(int w) {
    if(w==width && bitmap) return true;
    releaseFrame();
    BITMAPINFO bi{};
    auto& h=bi.bmiHeader;
    h.biSize=sizeof h; h.biWidth=w; h.biHeight=-(w*3/4);
    h.biPlanes=1; h.biBitCount=32; h.biCompression=BI_RGB;
    void* bits=nullptr;
    bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!bitmap) return false;
    original=SelectObject(dc,bitmap);
    if(!original) return false;
    pixels=static_cast<unsigned*>(bits);
    width=w; height=-h.biHeight;
    return true;
}
void PetWindow::configureInput(bool enable,double t) {
    if(enable==listening || (enable && t<nextRegister)) return;
    // Register only while the user has the visible, interactive pet running.
    // Leave Windows' normal keyboard/mouse delivery intact.
    DWORD mode=enable?RIDEV_INPUTSINK:RIDEV_REMOVE;
    HWND target=enable?hwnd:nullptr;
    RAWINPUTDEVICE devices[]{{1,6,mode,target},{1,2,mode,target}};
    if(RegisterRawInputDevices(devices,2,sizeof(RAWINPUTDEVICE))) {
        listening=enable; nextRegister=0;
    } else nextRegister=t+5;
}
void PetWindow::wake(double t) {
    due=std::min(due,std::max(t,lastDraw+minFrame));
}
void PetWindow::input(HRAWINPUT data) {
    if(!interactive || !listening || drag) return;
    RAWINPUT event{};
    UINT bytes=sizeof event;
    if(GetRawInputData(data,RID_INPUT,&event,&bytes,sizeof(RAWINPUTHEADER))==UINT(-1)) return;
    if(event.header.dwType==RIM_TYPEKEYBOARD) {
        // Just the make/break flag. Never map, display or store a key code.
        if(event.data.keyboard.Flags&RI_KEY_BREAK) return;
        double t=secondsNow(); motion.type(t); wake(t);
    } else if(event.header.dwType==RIM_TYPEMOUSE) {
        const auto& mouse=event.data.mouse;
        bool click=(mouse.usButtonFlags&(RI_MOUSE_LEFT_BUTTON_DOWN|RI_MOUSE_RIGHT_BUTTON_DOWN|
            RI_MOUSE_MIDDLE_BUTTON_DOWN|RI_MOUSE_WHEEL|RI_MOUSE_HWHEEL))!=0;
        if(!click && !mouse.lLastX && !mouse.lLastY && !(mouse.usFlags&MOUSE_MOVE_ABSOLUTE)) return;
        double t=secondsNow();
        if(!click) {
            // Coalesce high-rate devices. Absolute pointing devices can report
            // the same position repeatedly even while the pointer is at rest.
            if(t<nextPointer) return;
            nextPointer=t+minFrame;
            POINT pt{};
            if(!GetCursorPos(&pt)) return;
            if(pointerKnown && std::abs(pt.x-lastPointer.x)<2 && std::abs(pt.y-lastPointer.y)<2) return;
            lastPointer=pt; pointerKnown=true;
        }
        motion.pointer(t,click); wake(t);
    }
}
void PetWindow::greet() {
    if(!active) return;
    double t=secondsNow(); motion.greet(t); wake(t);
}
void PetWindow::cancel() {
    drag=moved=false;
    travelX=travelY=0;
    if(hwnd && GetCapture()==hwnd) ReleaseCapture();
}
void PetWindow::move(POINT pt,bool released) {
    if(!drag) return;
    LONG dx=pt.x-anchor.x,dy=pt.y-anchor.y;
    if(std::abs(dx)>3 || std::abs(dy)>3) moved=true;
    if(moved) {
        POINT p{start.x+dx,start.y+dy};
        if(released) p=bounded(p,workArea(pt),width,height);
        if(position.x!=p.x || position.y!=p.y) {
            // Report travel in window sizes per second, at most 32 times a
            // second, so the streaks look alike at every size and poll rate.
            travelX+=p.x-position.x; travelY+=p.y-position.y;
            const double now=secondsNow();
            if(now-draggedAt>=.032) {
                const float span=float(now-draggedAt);
                motion.drag(float(travelX)/(span*float(width))*.55f,float(travelY)/(span*float(height))*.55f,now);
                travelX=travelY=0; draggedAt=now; wake(now);
            }
            position=p;
            SetWindowPos(hwnd,nullptr,p.x,p.y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
        }
    }
    if(released) {
        bool changed=moved;
        cancel();
        if(changed) {
            layout=true;
            SendMessageW(control,applyMsg,PetMoved,0);
        } else greet();
    }
}
LRESULT CALLBACK PetWindow::proc(HWND w,UINT m,WPARAM wp,LPARAM lp) {
    auto self=reinterpret_cast<PetWindow*>(GetWindowLongPtrW(w,GWLP_USERDATA));
    if(m==WM_NCCREATE) {
        self=static_cast<PetWindow*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
        SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
    }
    if(!self) return DefWindowProcW(w,m,wp,lp);
    switch(m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_ERASEBKGND: return 1;
    case WM_INPUT:
        self->input(reinterpret_cast<HRAWINPUT>(lp));
        return DefWindowProcW(w,m,wp,lp);
    case WM_LBUTTONDOWN:
        if(!self->pass && GetCursorPos(&self->anchor)) {
            self->start=self->position;
            self->drag=true; self->moved=false; SetCapture(w);
        }
        return 0;
    case WM_MOUSEMOVE: case WM_LBUTTONUP:
        if(self->drag) {
            POINT pt{};
            if(GetCursorPos(&pt)) self->move(pt,m==WM_LBUTTONUP || !(wp&MK_LBUTTON));
            else self->cancel();
        }
        return 0;
    case WM_CANCELMODE: case WM_CAPTURECHANGED:
        self->drag=false; self->moved=false; break;
    case WM_RBUTTONUP: case WM_CLOSE:
        PostMessageW(self->control,applyMsg,Menu,0); return 0;
    case WM_DPICHANGED: self->resetLayout(); return 0;
    case WM_NCDESTROY:
        SetWindowLongPtrW(w,GWLP_USERDATA,0);
        self->hwnd=nullptr; self->shown=false; break;
    }
    return DefWindowProcW(w,m,wp,lp);
}
bool PetWindow::present(const PetSettings& cfg,double t) {
    if(!drag && (layout || cfg.size!=lastSize)) {
        layout=false;
        constexpr int widths[]{160,224,296};
        int dpi=int(GetDpiForWindow(hwnd));
        int w=std::clamp(MulDiv(widths[cfg.size],dpi?dpi:96,96),120,640)&~3;
        bool home=cfg.x==PetSettings::home || cfg.y==PetSettings::home;
        RECT area=workArea(home?POINT{0,0}:POINT{cfg.x,cfg.y});
        int available=int(std::min(area.right-area.left,(area.bottom-area.top)*4/3));
        if(available>=64) w=std::min(w,available&~3);
        if(!resize(w)) return false;
        POINT target=home ? POINT{area.right-width-width/18,area.bottom-height-height/24}:POINT{cfg.x,cfg.y};
        position=bounded(target,area,width,height);
        lastSize=cfg.size;
    }
    float gx=0,gy=0;
    POINT pt{};
    if(interactive && GetCursorPos(&pt)) {
        gx=std::clamp((pt.x-position.x-width*.45f)/(width*1.35f),-1.f,1.f);
        gy=std::clamp((pt.y-position.y-height*.4f)/(height*1.35f),-1.f,1.f);
    }
    auto pose=motion.pose(t,gx,gy,!interactive,cfg.theme);
    lastTheme=cfg.theme; lastStyle=cfg.style;
    if(cfg.style) {
        samples.reset();
        drawPixelPet(pixels,width,height,pose);
    } else {
        if(!samples) samples.reset(new(std::nothrow) unsigned[4*size_t(width)*height]);
        if(!samples) return false;
        drawSmoothPet(pixels,width,height,pose,samples.get());
    }
    BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    SIZE dims{width,height}; POINT origin{};
    if(!UpdateLayeredWindow(hwnd,nullptr,&position,&dims,dc,&origin,0,&blend,ULW_ALPHA)) return false;
    if(!shown) {
        if(!SetWindowPos(hwnd,HWND_TOPMOST,0,0,0,0,SWP_SHOWWINDOW|SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE))
            return false;
        shown=true;
    }
    ++frames;
    return true;
}
double PetWindow::tick(HINSTANCE instance,HWND owner,const PetSettings& cfg,const Policy& policy,double t) {
    if(!cfg.enabled) {
        if(hwnd || dc) close();
        failed=false; retry=0;
        return sleeping;
    }
    minFrame=(policy.saver || policy.battery)?1./12:1./24;
    bool hidden=policy.locked || policy.off;
    bool run=!hidden && !policy.manual && !(policy.battery && policy.freezeBattery);
    if(hidden) {
        if(hwnd) {
            active=interactive=pointerKnown=false; lastPointer={};
            cancel(); configureInput(false,t);
            if(shown) ShowWindow(hwnd,SW_HIDE);
            shown=false;
        }
        return sleeping;
    }
    if(!hwnd) {
        if(t<retry) return retry;
        if(dc) close();
        if(!open(instance,owner,cfg,t)) { close(); failed=true; return retry=t+4; }
    }
    if(pass!=cfg.pass) {
        cancel(); pass=cfg.pass;
        auto style=GetWindowLongPtrW(hwnd,GWL_EXSTYLE);
        SetWindowLongPtrW(hwnd,GWL_EXSTYLE,pass?style|WS_EX_TRANSPARENT:style&~LONG_PTR(WS_EX_TRANSPARENT));
    }
    if(active!=run || interactive!=(run && cfg.input)) {
        active=run; interactive=run && cfg.input;
        motion.begin(t); due=nextPointer=0; lastPointer={}; pointerKnown=false;
    }
    // A non-activating window can lose mouse delivery when a fast drag
    // crosses another app. Poll only during this explicit left-button drag.
    if(drag) {
        POINT pt{};
        if(GetCursorPos(&pt)) {
            int button=GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON;
            move(pt,(GetAsyncKeyState(button)&0x8000)==0);
        }
        else cancel();
    }
    bool dirty=!drag && (lastSize!=cfg.size || cfg.theme!=lastTheme || cfg.style!=lastStyle || layout);
    if(!shown || dirty || (run && t>=due)) {
        if(!present(cfg,t)) { close(); failed=true; return retry=t+4; }
        failed=false;
        lastDraw=t;
        due=t+motion.interval(t,policy.battery || policy.saver);
    }
    configureInput(interactive,t);
    return std::min(run?due:sleeping,drag?t+1./60.:sleeping);
}
} // namespace drift
