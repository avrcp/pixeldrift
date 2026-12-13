#include <windows.h>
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
#include "../src/main.cpp"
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
 puts("PASS simulated system input boundary and Win32 key/button handlers, all scenes");
}
