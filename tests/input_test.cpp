#include <windows.h>
#include <shellapi.h>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
// Run Engine::interact and the real WM_KEYDOWN handler with deterministic,
// process-local platform answers. No keyboard, desktop, or focus manipulation.
namespace simulated {
HWND root=reinterpret_cast<HWND>(1), wallpaper=reinterpret_cast<HWND>(2);
HWND active=root, hit=root;
POINT pointer{405,296};
DWORD tick=9;
unsigned samples=0;
HWND popup{};
bool popupShown=false;
int menuCalls=0;
bool allowActivation=true;
BOOL quietForeground(HWND) { return allowActivation; }
BOOL quietTray(DWORD,PNOTIFYICONDATAW) { return TRUE; }
HRESULT quietTrayRect(const NOTIFYICONIDENTIFIER*,RECT*) { return E_FAIL; }
BOOL quietShow(HWND w,int cmd) {
    if(w!=popup) return ShowWindow(w,cmd);
    const BOOL old=popupShown;
    popupShown=cmd!=SW_HIDE;
    return old;
}
BOOL quietVisible(HWND w) { return w==popup?popupShown:IsWindowVisible(w); }
BOOL quietPosition(HWND w,HWND after,int x,int y,int cx,int cy,UINT flags) {
    if(flags&SWP_SHOWWINDOW) { popup=w; popupShown=true; flags&=~SWP_SHOWWINDOW; }
    return SetWindowPos(w,after,x,y,cx,cy,flags);
}
BOOL quietMenu(HMENU,UINT,int,int,int,HWND,const RECT*) { ++menuCalls; return FALSE; }
HWND foreground(){ return active; }
HWND ancestor(HWND w,UINT) {return w==wallpaper?root:w;}
HWND windowAt(POINT){return hit;}
BOOL bounds(HWND,LPRECT r) {*r={0,0,1600,1000};return TRUE;}
BOOL position(LPPOINT p){*p=pointer;++samples;return TRUE;}
BOOL latest(PLASTINPUTINFO info){info->dwTime=tick; ++samples; return TRUE;}
}
#define GetForegroundWindow simulated::foreground
#define GetAncestor simulated::ancestor
#define GetWindowRect simulated::bounds
#define WindowFromPoint simulated::windowAt
#define GetCursorPos simulated::position
#define GetLastInputInfo simulated::latest
#define SetForegroundWindow simulated::quietForeground
#define Shell_NotifyIconW simulated::quietTray
#define Shell_NotifyIconGetRect simulated::quietTrayRect
#define ShowWindow simulated::quietShow
#define IsWindowVisible simulated::quietVisible
#define SetWindowPos simulated::quietPosition
#define TrackPopupMenu simulated::quietMenu
#include "../src/main.cpp"
#undef TrackPopupMenu
#undef SetWindowPos
#undef IsWindowVisible
#undef ShowWindow
#undef Shell_NotifyIconGetRect
#undef Shell_NotifyIconW
#undef SetForegroundWindow
#undef GetForegroundWindow
#undef GetAncestor
#undef GetWindowRect
#undef WindowFromPoint
#undef GetCursorPos
#undef GetLastInputInfo
using namespace drift;
using namespace simulated;
void check(bool b,const char* name){ if(!b){printf("FAIL: %s\n",name); std::exit(1);} }
int main(){
 const auto bottom=quickPlacement({0,0,1920,1040},{1740,1052,1760,1070},326,125,8);
 check(bottom.left==1434 && bottom.top==915 && bottom.right==1760 && bottom.bottom==1040,"quick controls above bottom tray");
 const auto top=quickPlacement({-1920,40,0,1080},{-1910,0,-1880,40},326,125,8);
 check(top.left==-1920 && top.top==48 && top.right==-1594 && top.bottom==173,"quick controls below top tray on negative monitor");
 const auto compact=quickPlacement({0,0,200,100},{90,101,110,130},326,125,8);
 check(compact.left==0 && compact.top==0 && compact.right==200 && compact.bottom==100,"quick controls clamp to work area");
 app.surface=wallpaper; app.control=root; app.policy.ready=true;
 app.desktop.prog=root;app.desktop.host=root;app.desktop.icons=root;
 for(int i=0;i<sceneCount;++i) {
    check(world.reset(Scene(i)),"reset");
    app.cfg.scene=Scene(i); world.render(2.6,100);
    std::vector<Color> original(world.frame,world.frame+world.count());
    auto draw=[&](){
       std::copy(original.begin(),original.end(),world.frame);
       app.interact();
       int n=0;
       for(size_t a=0;a<world.count();++a)if(original[a]!=world.frame[a])++n;
       return n;
    };
    app.resetInput(); active=root; hit=root; app.cfg.interaction=true;app.opts.preview=false;
    app.policy.manual=false;
    check(draw()==0,"quiet arming");
    pointer.x+=15; ++tick;
    int trail=draw();check(trail>0,"desktop trail");
    ++tick;
    int ring=draw();check(ring>trail,"desktop key activity");
    active=nullptr;
    auto last=samples; ++tick;
    check(draw()==0 && last==samples,"no sampling while unfocused");
    active=root;check(draw()==0,"no replay on refocus");
    hit=nullptr; ++tick;check(draw()==0,"no reaction on other windows");
    hit=root;check(draw()==0,"arm after occlusion");
    app.cfg.interaction=false;
    last=samples; ++tick;check(draw()==0 && samples==last,"disabled");
    app.cfg.interaction=true;
    app.policy.manual=true;check(draw()==0 && samples==last,"paused");
    app.policy.manual=false;app.policy.locked=true;check(draw()==0 && samples==last,"locked");
    app.policy.locked=false;app.policy.off=true;check(draw()==0 && samples==last,"off");
    app.policy.off=false;
    app.resetInput();app.opts.preview=true;
    app.message(root,WM_KEYDOWN,VK_SHIFT,0);
    int key=draw();check(key>0,"preview shift");
    app.resetInput();
    app.message(root,WM_LBUTTONDOWN,0,0);
    int click=draw();check(click>0,"preview click");
    app.resetInput(); hit=nullptr;
    app.message(root,WM_KEYDOWN,VK_SHIFT,0);
    check(draw()>0 && draw()>0,"preview key with pointer outside stays visible");
    app.resetInput(); hit=root;
    app.message(root,WM_KEYDOWN,VK_SHIFT,1ll<<30);
    check(draw()==0,"suppress key autorepeat");
    printf("scene %d changed pixels: pointer=%d anonymousPulse=%d previewKey=%d click=%d\n",i,trail,ring,key,click);
 }
 for(int i=0;i<sceneCount;++i) {
    const auto pick=decodeSceneCommand(selectSceneCommand(i));
    check(pick.index==i && !pick.launch,"scene picker maps each stable ID");
    for(auto mode:{SceneLaunch::Keep,SceneLaunch::Solo,SceneLaunch::Pair}) {
      const auto launch=decodeSceneCommand(launchSceneCommand(i,mode));
      check(launch.index==i && launch.launch && launch.mode==mode,"launcher round-trips each scene and pet mode");
    }
 }
 check(decodeSceneCommand(INT_MIN).index==-1 && decodeSceneCommand(Rate0).index==-1 && decodeSceneCommand(LaunchScene0+9).index==-1,
       "extra scenes do not consume another command or legacy reserved gap");
 check(sceneForKey('0')==int(Scene::WheatNight) && sceneForKey(':')==-1,"tenth scene uses 0, not punctuation");
 app.opts.preview=true; app.opts.benchmark=true;
 app.message(app.control,WM_KEYDOWN,'0',0);
 check(app.cfg.scene==Scene::WheatNight,"0 enters new pixel scene");
 for(int i=0;i<4;++i) app.message(app.control,WM_KEYDOWN,VK_RIGHT,0);
 check(app.cfg.scene==Scene::NightLaunch,"arrow keys reach night launch");
 app.message(app.control,WM_KEYDOWN,VK_RIGHT,0);
 check(app.cfg.scene==Scene::Signals,"arrow keys reach signal transforms");
 app.message(app.control,WM_KEYDOWN,VK_RIGHT,0);
 check(app.cfg.scene==Scene::SignalsSilk,"arrow keys reach smooth formulas");
 app.message(app.control,WM_KEYDOWN,VK_RIGHT,0);
 check(app.cfg.scene==Scene::Harbor,"scene cycling wraps back to first scene");
 puts("PASS simulated system input boundary and Win32 key/button handlers, all scenes");
 // Real native controls, with foreground, tray, visibility and popup-menu
 // platform calls intercepted so a developer's desktop is not changed.
 app.instance=GetModuleHandleW(nullptr);
 app.control=CreateWindowW(L"STATIC",L"",WS_POPUP,0,0,0,0,nullptr,nullptr,app.instance,nullptr);
 check(app.control!=nullptr,"isolated test owner");
 app.opts.preview=false; app.opts.benchmark=true; app.policy.manual=false;
 app.message(app.control,trayEvent,0,WM_LBUTTONUP);
 check(app.quick && popupShown && menuCalls==0,"left click opens only quick controls");
 const auto prior=app.cfg.scene;
 SendMessageW(app.quick,WM_COMMAND,quickContext,0);
 check(int(app.cfg.scene)==(int(prior)+1)%sceneCount,"quick action selects next scene");
 SendMessageW(app.quick,WM_COMMAND,quickAction,0);
 wchar_t label[50]{};
 GetWindowTextW(app.quickButtons[0],label,int(std::size(label)));
 check(app.policy.manual && !wcscmp(label,L"继续播放"),"pause uses existing command and refreshes label");
 SendMessageW(app.quick,WM_COMMAND,IDCANCEL,0);
 check(!popupShown,"Esc dispatch dismisses quick controls");
 app.message(app.control,trayEvent,0,WM_LBUTTONUP);
 SendMessageW(app.quick,WM_ACTIVATE,WA_INACTIVE,0);
 check(!popupShown,"focus loss dismisses quick controls");
 app.message(app.control,trayEvent,0,WM_LBUTTONUP);
 app.message(app.control,trayEvent,0,WM_RBUTTONUP);
 check(!popupShown && menuCalls==1,"right click retains full menu");
 app.opts.petOnly=true;
 app.message(app.control,trayEvent,0,WM_LBUTTONUP);
 GetWindowTextW(app.quickButtons[1],label,int(std::size(label)));
 check(!wcscmp(label,L"唤起灵阵"),"pet mode has contextual action");
 app.message(app.control,WM_WTSSESSION_CHANGE,WTS_SESSION_LOCK,0);
 check(!popupShown,"screen lock dismisses quick controls");
 app.message(app.control,trayEvent,0,WM_LBUTTONUP);
 check(!popupShown,"cannot open while locked");
 app.message(app.control,WM_WTSSESSION_CHANGE,WTS_SESSION_UNLOCK,0);
 allowActivation=false;
 app.message(app.control,trayEvent,0,WM_LBUTTONUP);
 check(!popupShown && menuCalls==2,"failed activation leaves no topmost control and opens full menu");
 DestroyWindow(app.quick);
 DestroyWindow(app.control);
 puts("PASS isolated quick controls: layout, tray routing, pause, scene, pet, dismissal, lock");
}
