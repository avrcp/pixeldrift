#include "pet_window.h"
#include "chibi_preview.h"
#include "sword_pose.h"
#include "art.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
namespace mock {
RAWINPUT data{};
int reads=0;
POINT cursor{140,130};
bool held=true;
int saved=0;
UINT read(HRAWINPUT,UINT cmd,LPVOID dest,PUINT bytes,UINT) {
    if(cmd!=RID_INPUT || *bytes<sizeof data) return UINT(-1);
    ++reads; *static_cast<RAWINPUT*>(dest)=data; return sizeof data;
}
BOOL position(LPPOINT p) { *p=cursor; return TRUE; }
SHORT pressed(int) {return held?SHORT(-32768):0;}
BOOL moveWindow(HWND,HWND,int,int,int,int,UINT) { return TRUE; }
LRESULT send(HWND,UINT msg,WPARAM wp,LPARAM) {
    if(msg==drift::applyMsg && wp==drift::PetMoved) ++saved;
    return 0;
}
}
#define GetRawInputData mock::read
#define GetCursorPos mock::position
#define GetAsyncKeyState mock::pressed
#define SetWindowPos mock::moveWindow
#define SendMessageW mock::send
#include "../src/pet_window.cpp"
#undef GetRawInputData
#undef GetCursorPos
#undef GetAsyncKeyState
#undef SetWindowPos
#undef SendMessageW

namespace drift {
void requirePet(bool ok,const char* msg) {
    if(!ok) { std::fprintf(stderr,"FAIL pet: %s\n",msg); std::exit(1); }
}
struct PetProbe {
    static void run() {
        PetWindow pet;
        auto& m=pet.motion;
        m.begin(secondsNow()-5.);
        mock::data.header.dwType=RIM_TYPEKEYBOARD;
        pet.input(nullptr);
        requirePet(mock::reads==0,"inactive reads no input");
        pet.interactive=pet.listening=true;
        mock::data.data.keyboard.Flags=RI_KEY_BREAK;
        pet.input(nullptr);
        requirePet(!m.nextRight,"release cannot strike");
        mock::data.data.keyboard.Flags=0;
        pet.input(nullptr);
        requirePet(m.nextRight && m.stroke[0]>m.stroke[1],"left sword key down");
        m.stroke[0]-=.3;
        pet.input(nullptr);
        requirePet(!m.nextRight && m.stroke[1]>m.stroke[0],"alternate right sword");
        mock::data={};
        mock::data.header.dwType=RIM_TYPEMOUSE;
        mock::data.data.mouse.usButtonFlags=RI_MOUSE_LEFT_BUTTON_DOWN;
        pet.input(nullptr);
        auto pose=m.pose(secondsNow()+.11,-.5f,.4f,false,1);
        requirePet(pose.click>.99f && pose.mouse==1 && pose.gazeX<0,"mouse down reaches contact");
        double last=m.idle;
        mock::data.data.mouse.usButtonFlags=RI_MOUSE_LEFT_BUTTON_UP;
        pet.input(nullptr);
        requirePet(m.idle==last,"button release ignored");
        mock::data.data.mouse.usButtonFlags=0;
        mock::data.data.mouse.usFlags=MOUSE_MOVE_ABSOLUTE;
        pet.input(nullptr);
        requirePet(pet.pointerKnown,"absolute pointer motion");
        pet.nextPointer=0;
        last=m.idle;
        pet.input(nullptr);
        requirePet(m.idle==last,"duplicate pointer reports allow sleep");
        auto frames=pet.frames;
        auto left=m.stroke[0],right=m.stroke[1];
        pet.interactive=false;
        mock::data.header.dwType=RIM_TYPEKEYBOARD;
        mock::data.data.keyboard.Flags=0;
        int reads=mock::reads;
        pet.input(nullptr);
        mock::data.header.dwType=RIM_TYPEMOUSE;
        mock::data.data.mouse.usButtonFlags=RI_MOUSE_RIGHT_BUTTON_DOWN;
        pet.input(nullptr);
        requirePet(mock::reads==reads && m.idle==last && m.stroke[0]==left && m.stroke[1]==right,
                   "disabled input ignores keyboard and mouse");
        requirePet(pet.frames==frames,"input does not present unbudgeted frames");
        // Simulate losing delivery outside the non-activating window, including
        // a release while paused. No physical inputs or real windows are used.
        pet.hwnd=reinterpret_cast<HWND>(1); pet.shown=true;
        pet.listening=pet.interactive=false;
        pet.width=160;pet.height=120;pet.lastSize=pet.lastStyle=pet.lastTheme=0;
        pet.layout=false;pet.drag=true;pet.anchor={70,80};pet.start={100,100};
        PetSettings cfg; cfg.enabled=true;cfg.size=0;
        Policy policy;policy.manual=true;
        double t=secondsNow();
        double next=pet.tick(nullptr,nullptr,cfg,policy,t);
        requirePet(next<t+.02 && pet.position.x==170 && pet.position.y==150,"capture fallback");
        mock::held=false;
        pet.tick(nullptr,nullptr,cfg,policy,t+.02);
        requirePet(!pet.drag && mock::saved==1,"outside release commits once");
        // A drag reports its own travel to the motion; a release drops it.
        pet.width=160; pet.height=120;
        pet.position={100,100}; pet.anchor={100,100}; pet.start={100,100};
        pet.drag=pet.moved=true; pet.draggedAt=secondsNow()-.04;
        pet.move({190,100},false);
        requirePet(m.dragX==1 && m.dragY==0 && pet.position.x==190,"drag travel reaches the motion");
        pet.travelX=40; pet.travelY=-25;
        pet.move({190,100},true);
        requirePet(!pet.drag && pet.travelX==0 && pet.travelY==0,"release drops pending travel");
    }
};
void motionTests() {
    PetMotion m;
    m.begin(100);
    auto pose=m.pose(120,0,0,false,0);
    requirePet(pose.sleep==1 && m.interval(120,false)==.5,"idle sleep");
    m.type(120.5);m.type(120.51);
    requirePet(m.nextRight && m.stroke[0]==120.5,"burst coalesces one left strike");
    pose=m.pose(120.585,1,0,false,0);
    requirePet(pose.left>.99f && pose.right==0 && pose.sleep==0,"left contact and wake");
    pose=m.pose(120.77,0,0,false,0);
    requirePet(pose.left==0 && pose.right==0,"left sword returns before next stroke");
    m.type(120.84);
    pose=m.pose(120.925,0,0,false,0);
    requirePet(pose.left==0 && pose.right>.99f && !m.nextRight,"right sword alternates");
    for(double offset:{.07,.085,.105}) {
        PetMotion strike;strike.begin(200);strike.type(201);
        auto contact=strike.pose(201+offset,0,0,false,0);
        requirePet(contact.left>.99f && !contact.right,"keyboard contact timing window");
    }
    for(double offset:{.10,.115,.135}) {
        PetMotion click;click.begin(200);click.pointer(201,true);
        auto contact=click.pose(201+offset,0,0,false,0);
        requirePet(contact.click>.99f && contact.mouse==1 && !contact.left && !contact.right,
                   "mouse contact uses only right sword");
        contact=click.pose(201.30,0,0,false,0);
        requirePet(contact.click==0,"mouse button rebounds within 300ms");
    }
    m.pointer(121,true);m.greet(121);
    requirePet(m.pose(121,0,0,false,1).aura==0,"aura begins at zero");
    float peak=0;
    for(int i=1;i<=200;++i) peak=std::max(peak,m.pose(121+i*.01,0,0,false,1).aura);
    requirePet(peak>.99f,"greeting aura reaches full strength");
    pose=m.pose(123.1,1,-1,true,1);
    requirePet(!pose.mouse && !pose.click && pose.gazeX==0 && !pose.left && !pose.right && pose.quiet,
               "quiet disables sword and pointer response");
    pose=m.pose(124,0,0,false,2);
    requirePet(pose.aura==0 && pose.click==0 && !pose.left && !pose.right,"transients expire");
    requirePet(m.interval(124,false)>m.interval(121,false),"idle throttling");
    m.begin(400);
    requirePet(!m.pose(400,0,0,false,0).aura && !m.nextRight,"clean resume");
    requirePet(m.interval(400,true)>=1./12 && m.interval(403,false)>=.125 && m.interval(420,false)==.5,
               "active saver and idle frame budgets");
}
bool closeEnough(float a,float b) { return std::abs(a-b)<.001f; }
void swordTests() {
    PetPose rest;rest.time=1.83f;
    auto left=swordPose(rest,false);
    for(int column:{0,2,5,6,10,11}) {
        bool right=column>=6;
        PetPose p=rest;
        if(right) { p.right=1;p.rightKey=column; }
        else { p.left=1;p.leftKey=column; }
        auto sword=swordPose(p,right);
        requirePet(closeEnough(sword.x,32+16.f*column) && closeEnough(sword.y,192) && sword.impact>.99f,
                   "keyboard sword tip lands on chosen key");
        requirePet(sword.column==column && std::abs(sword.dx*sword.dx+sword.dy*sword.dy-1)<.001f,
                   "contact column and normalized blade direction");
    }
    PetPose mouse=rest;mouse.mouse=mouse.click=1;
    auto right=swordPose(mouse,true),unchanged=swordPose(mouse,false);
    requirePet(closeEnough(right.x,272) && closeEnough(right.y,190) && right.column==-1 && right.impact>.99f,
               "right sword alone contacts mouse button");
    requirePet(closeEnough(left.x,unchanged.x) && closeEnough(left.y,unchanged.y) &&
               closeEnough(left.dx,unchanged.dx) && left.impact==unchanged.impact,
               "mouse operation does not displace left sword");
    mouse.left=1;mouse.leftKey=3;
    auto concurrent=swordPose(mouse,false);
    PetPose keyboard=mouse;keyboard.mouse=keyboard.click=0;
    auto expected=swordPose(keyboard,false);
    requirePet(closeEnough(concurrent.x,expected.x) && closeEnough(concurrent.y,expected.y),
               "mouse operation preserves simultaneous left keyboard strike");
    mouse.quiet=true;
    auto quiet=swordPose(mouse,true);
    auto neutral=swordPose(rest,true);
    requirePet(closeEnough(quiet.x,neutral.x) && closeEnough(quiet.y,neutral.y) && quiet.impact==0,
               "quiet geometry ignores active input controls");
}
void frames() {
    const auto* pixel=chibi();
    requirePet(pixel && pixel==chibi() && !pixel[0] &&
               (pixel[ChibiSize*(ChibiSize/2)+ChibiSize/2]>>24)>240,"independent Q sprite asset");
    const auto* original=portrait();
    requirePet(original && original==portrait(),"portrait resource loaded once");
    requirePet(!original[0] && (original[PortraitSize*(PortraitSize/2)+PortraitSize/2]>>24)>240,
               "portrait has transparent corners and an opaque center");
    for(int i=0;i<PortraitSize*PortraitSize;++i) {
        unsigned v=original[i],a=v>>24;
        requirePet((v&255)<=a && ((v>>8)&255)<=a && ((v>>16)&255)<=a,"premultiplied portrait");
    }
    int count=0;
    constexpr unsigned guard=0xabcd4721;
    for(int w:{120,160,224,320,448,640}) {
        int h=w*3/4,n=w*h;
        std::vector<unsigned> dst(n+2,guard),work(n*4+2,guard),base(n+2);
        for(int style:{0,1}) for(int theme=0;theme<3;++theme) for(int action=0;action<9;++action) {
            PetPose p; p.theme=theme; p.time=1.83f;
            if(action==1) p.left=1;
            if(action==2) p.right=1;
            if(action==3) p.mouse=p.click=1;
            if(action==4) p.aura=.66f;
            if(action==5) {p.gazeX=-1;p.gazeY=1;}
            if(action==6) p.sleep=1;
            if(action==7) p.mouse=1;
            if(action==8) {p.sleep=1;p.time=.714f;p.gazeY=1;}
            if(style) drawPixelPet(dst.data()+1,w,h,p);
            else drawSmoothPet(dst.data()+1,w,h,p,work.data()+1);
            requirePet(dst.front()==guard && dst.back()==guard && work.front()==guard && work.back()==guard,
                       "canvas boundary");
            if(!action) base=dst;
            else if(base==dst) {
                std::fprintf(stderr,"Duplicate pose: width=%d style=%d theme=%d action=%d\n",w,style,theme,action);
                requirePet(false,"pose must change rendered pixels");
            }
            int visible=0;
            for(int i=0;i<n;++i) {
                unsigned c=dst[i+1],a=c>>24;
                requirePet((c&255)<=a && ((c>>8)&255)<=a && ((c>>16)&255)<=a,"premultiplied alpha");
                if(a) {
                    ++visible;
                    requirePet(i>=w && i<n-w && i%w && i%w!=w-1,"transparent margin");
                }
            }
            requirePet(visible>n/4 && visible<4*n/5,"visible silhouette");
            ++count;
        }
    }
    requirePet(count==324,"all frame size, style, theme and pose combinations exercised");
    std::printf("PASS: %d cultivator frames, transparency, sword contacts, input flags, idle and external drag release.\n",count);
}
void renderedContacts() {
    constexpr int w=640,h=480;
    std::vector<unsigned> rest(w*h),pressed(w*h),hover(w*h),work(w*h*4);
    auto changes=[&](const std::vector<unsigned>& a,const std::vector<unsigned>& b,
                     int x0,int y0,int x1,int y1) {
        int changed=0;
        for(int y=y0*2;y<y1*2;++y) for(int x=x0*2;x<x1*2;++x)
            changed+=a[y*w+x]!=b[y*w+x];
        return changed;
    };
    for(int style:{0,1}) {
        auto draw=[&](std::vector<unsigned>& pixels,const PetPose& p) {
            if(style) drawPixelPet(pixels.data(),w,h,p);
            else drawSmoothPet(pixels.data(),w,h,p,work.data());
        };
        PetPose p;p.time=1.83f;
        draw(rest,p);
        p.left=1;p.leftKey=2;
        draw(pressed,p);
        requirePet(changes(rest,pressed,52,181,77,204)>0,"left key contact changes rendered landing pixels");
        p.left=0;p.right=1;p.rightKey=10;
        draw(pressed,p);
        requirePet(changes(rest,pressed,180,181,205,204)>0,"right key contact changes rendered landing pixels");
        p.right=0;p.mouse=1;
        draw(hover,p);
        p.click=1;
        draw(pressed,p);
        requirePet(changes(hover,pressed,258,179,288,205)>0,"mouse press changes rendered button contact pixels");
        requirePet(changes(rest,pressed,30,90,104,179)==0,"mouse press leaves rendered left sword unchanged");
    }
}
bool pixelRegionEqual(const std::vector<unsigned>& a,const std::vector<unsigned>& b,
                      int w,int x0,int y0,int x1,int y1) {
    for(int y=y0;y<y1;++y) for(int x=x0;x<x1;++x)
        if(a[size_t(y*w+x)]!=b[size_t(y*w+x)]) return false;
    return true;
}
void sampledPixelContacts() {
    constexpr int w=160,h=120;
    std::vector<unsigned> actual(w*h),landed(w*h),neutral(w*h);
    // Move the event through a complete frame interval, rather than assuming
    // that input happens immediately before a timer callback.
    for(int hz:{12,24}) for(int phase=0;phase<24;++phase)
        for(int theme=0;theme<3;++theme) for(int action=0;action<3;++action) {
            PetMotion m;m.begin(90);
            if(action==1) m.type(99);
            constexpr double event=100;
            if(action==2) m.pointer(event,true); else m.type(event);
            bool visible=false;
            for(int frame=0;frame<7;++frame) {
                const double t=event+(frame+phase/24.)/hz;
                PetPose p=m.pose(t,0,0,false,theme);
                const int column=action==0?p.leftKey:p.rightKey;
                const int echo=action==2?6:(action==0?column-1:column-6);
                if(p.echoes[size_t(echo)]<0 || p.echoes[size_t(echo)]>=.086f) continue;
                PetPose full=p,rest=p;
                if(action==0) full.left=1;
                else if(action==1) {full.right=1;full.mouse=full.click=0;}
                else {full.right=0;full.mouse=full.click=1;}
                rest.left=rest.right=rest.mouse=rest.click=0;
                rest.echoes.fill(-1);
                drawPixelPet(actual.data(),w,h,p);
                drawPixelPet(landed.data(),w,h,full);
                drawPixelPet(neutral.data(),w,h,rest);
                const int x=action==2?132:13+column*8;
                constexpr int y=95;
                // Compare the landing area with a full contact at the same
                // animation time. No palette constants or whole-frame hashes.
                visible=visible || (pixelRegionEqual(actual,landed,w,x,y,x+6,y+4) &&
                                    !pixelRegionEqual(actual,neutral,w,x,y,x+6,y+4));
            }
            requirePet(visible,"single pixel contact survives all 12/24Hz sampling phases");
        }
}
void pixelActivityTests() {
    PetMotion scroll;scroll.begin(100);
    int contacts=0;
    for(int report=0;report<180;++report) {
        const double t=101+report*.005;
        scroll.pointer(t,true);
        const auto p=scroll.pose(t,0,0,false,0);
        if(p.echoes[6]>=0 && p.echoes[6]<.086f) ++contacts;
    }
    requirePet(contacts>20,"rapid wheel reports allow repeated contact instead of resetting forever");
    auto expired=scroll.pose(103,0,0,false,0);
    requirePet(expired.echoes[6]<0 && expired.click==0 && expired.mouse<.001f,
               "wheel contact and reach expire after reports stop");
    PetMotion typing;typing.begin(100);
    typing.type(101);
    requirePet(typing.pose(101.12,0,0,false,0).rhythm==0,"single key has no sustained typing rhythm");
    for(int i=1;i<24;++i) typing.type(101+i*.10);
    auto active=typing.pose(103.42,.7f,-.6f,false,1);
    requirePet(active.rhythm>.8f && active.attention>.8f,"long typing run builds rhythm and attention");
    auto quiet=typing.pose(103.45,1,1,true,2);
    requirePet(quiet.quiet && quiet.attention==0 && quiet.rhythm==0 && quiet.gazeX==0 && quiet.gazeY==0 &&
               quiet.left==0 && quiet.right==0 && quiet.click==0 && quiet.mouse==0,
               "quiet pose suppresses new activity controls");
    for(float echo:quiet.echoes) requirePet(echo<0,"quiet suppresses ripples");
    auto fading=typing.pose(103.9,0,0,false,1);
    auto stopped=typing.pose(105.5,0,0,false,1);
    requirePet(fading.rhythm<active.rhythm && stopped.rhythm==0 && stopped.attention==0,
               "typing rhythm and attention decay after activity");
    for(float echo:stopped.echoes) requirePet(echo<0,"old key ripples expire");
    typing.begin(106);
    auto reset=typing.pose(106,0,0,false,0);
    requirePet(reset.rhythm==0 && reset.attention==0 && reset.left==0 && reset.right==0 &&
               reset.click==0 && reset.mouse==0,"resume reset clears accumulated response");
    for(float echo:reset.echoes) requirePet(echo<0,"resume reset clears ripples");
    typing.type(106.1);
    requirePet(typing.pose(106.2,0,0,false,0).attention>.8f,"activity responds again after reset");
}
void pixelExpressionFrames() {
    constexpr unsigned guard=0xabcd4721;
    for(int w:{120,160,224,644}) {
        const int h=w*3/4,n=w*h;
        std::vector<unsigned> dst(size_t(n)+2,guard),base(size_t(n)+2,guard);
        for(int theme=0;theme<3;++theme) for(int clock=0;clock<3;++clock) {
            PetPose rest;rest.theme=theme;rest.time=.8f+static_cast<float>(clock)*.43f;
            drawPixelPet(base.data()+1,w,h,rest);
            for(int action=0;action<7;++action) {
                PetPose p=rest;
                if(action==0) p.attention=1;
                if(action==1) {p.attention=1;p.gazeX=-1;p.gazeY=-1;}
                if(action==2) p.rhythm=1;
                if(action==3) p.aura=.8f;
                if(action==4) p.sleep=1;
                if(action==5) {p.attention=.45f;p.rhythm=.7f;p.echoes[1]=.12f;p.left=.7f;}
                if(action==6) {p.attention=1;p.echoes[6]=.04f;p.mouse=p.click=1;}
                drawPixelPet(dst.data()+1,w,h,p);
                requirePet(dst.front()==guard && dst.back()==guard,"new pixel actions preserve canvas guards");
                const int faceX0=55*w/160,faceX1=83*w/160;
                const int faceY0=42*h/120,faceY1=61*h/120;
                // The first five states change the face over several clocks;
                // other actions also exercise blended ripples and contact.
                if(action<5) requirePet(!pixelRegionEqual(dst,base,w,faceX0,faceY0,faceX1,faceY1),
                                       "activity and emotion change the rendered face");
                for(int i=0;i<n;++i) {
                    const unsigned c=dst[size_t(i)+1],a=c>>24;
                    requirePet((c&255)<=a && ((c>>8)&255)<=a && ((c>>16)&255)<=a,
                               "new pixel effects preserve premultiplied alpha");
                    if(a) requirePet(i>=w && i<n-w && i%w && i%w!=w-1,
                                     "new pixel effects keep transparent margins");
                }
            }
        }
    }
}
void flightMotionTests() {
    PetMotion move;move.begin(100);
    requirePet(move.pose(140,0,0,false,0).sleep==1,"flight fixture starts after a long sleep");
    move.pointer(150,false);
    auto start=move.pose(150,0,0,false,0);
    auto midway=move.pose(150.10,0,0,false,0);
    auto arrived=move.pose(150.201,0,0,false,0);
    requirePet(start.flight>=0 && start.flight<.001f && midway.flight>0 && midway.flight<1 &&
               arrived.flight>.999f,"first movement after long sleep follows a 200ms flight");
    requirePet(move.pose(150.75,0,0,false,0).flight>.999f,"mouse flight waits before returning");
    auto returning=move.pose(150.92,0,0,false,0);
    requirePet(returning.flight>0 && returning.flight<1 && move.pose(151.09,0,0,false,0).flight<.001f,
               "mouse flight returns over 320ms after the hold");
    PetMotion click;click.begin(100);click.pointer(101,true);
    requirePet(click.pose(101,0,0,false,0).flight<.001f &&
               click.pose(101.093,0,0,false,0).flight>.999f,
               "click flight reaches mouse within 92ms");
    for(int i=1;i<80;++i) {
        const double t=101+i*.005;
        click.pointer(t,true);
    }
    requirePet(click.pose(101.40,0,0,false,0).flight>.999f,
               "rapid repeated clicks do not restart an arrived flight");
    requirePet(click.pose(102.50,0,0,false,0).flight<.001f,"click burst eventually returns home");
    PetMotion interrupted;interrupted.begin(100);interrupted.pointer(101,false);
    const float before=interrupted.pose(101.12,0,0,false,0).flight;
    interrupted.type(101.12);
    const float initialReturn=interrupted.pose(101.12,0,0,false,0).flight;
    const float partialReturn=interrupted.pose(101.20,0,0,false,0).flight;
    requirePet(before>0 && closeEnough(before,initialReturn) && partialReturn>0 && partialReturn<before,
               "keyboard interruption returns continuously from the current flight position");
    requirePet(interrupted.pose(101.28,0,0,false,0).flight<.001f,
               "keyboard interruption reaches home within 155ms");
    PetMotion reentry;reentry.begin(100);reentry.pointer(101,false);
    reentry.pose(101.10,0,0,false,0);reentry.type(101.10);
    const float turn=reentry.pose(101.18,0,0,false,0).flight;
    reentry.pointer(101.18,true);
    requirePet(closeEnough(reentry.pose(101.18,0,0,false,0).flight,turn) &&
               reentry.pose(101.28,0,0,false,0).flight>.999f,
               "mouse reentry reverses a keyboard return without a jump");
    reentry.begin(200);
    auto reset=reentry.pose(200,0,0,false,0);
    requirePet(reset.flight<=0 && reset.bloomAge<0 && reset.perch==0,"begin clears all 1.6 motion state");
}
void flightSamplingTests() {
    // Identical events with extra rendering calls must produce the same path.
    for(int hz:{12,24,60}) for(int phase=0;phase<7;++phase) for(int scenario=0;scenario<3;++scenario) {
        PetMotion sparse,dense;sparse.begin(100);dense.begin(100);
        sparse.pointer(101,scenario==1);dense.pointer(101,scenario==1);
        double sampled=101;
        for(double offset:{.04,.10,.14,.22,.28,.60,.80,.94,1.10}) {
            const double target=101+offset;
            if(scenario==2 && sampled<101.12 && target>=101.12) {
                sparse.type(101.12);dense.type(101.12);
            }
            for(int frame=0;frame<90;++frame) {
                const double t=101+(frame+phase/7.)/hz;
                if(t>sampled && t<target && (scenario!=2 || t>=101.12 || target<101.12))
                    dense.pose(t,0,0,false,0);
            }
            const auto a=sparse.pose(target,0,0,false,0),b=dense.pose(target,0,0,false,0);
            requirePet(closeEnough(a.flight,b.flight),"flight path is independent of render frequency and phase");
            requirePet(a.flight>=0 && a.flight<=1,"event flight stays normalized");
            sampled=target;
        }
    }
}
void bloomAndPerchTests() {
    PetMotion keys;keys.begin(100);
    for(int i=0;i<5;++i) {
        const double t=101+i*.10;keys.type(t);
        requirePet(keys.pose(t+.01,0,0,false,0).bloomAge<0,"first five keys do not bloom");
    }
    keys.type(101.5);
    auto bloom=keys.pose(101.60,0,0,false,0);
    requirePet(bloom.bloomAge>=.09f && bloom.bloomAge<=.11f,"sixth consecutive key starts timed petals");
    auto quiet=keys.pose(101.61,0,0,true,0);
    requirePet(quiet.bloomAge<0 && quiet.perch==0,"quiet mode suppresses petals and perch");
    requirePet(keys.pose(102.46,0,0,false,0).bloomAge<0,"petals expire after about 950ms");
    for(int i=0;i<6;++i) keys.type(103+i*.10);
    requirePet(keys.pose(103.60,0,0,false,0).bloomAge>=0,"a new typing run can bloom again");
    PetMotion sustained;sustained.begin(100);
    for(int i=0;i<27;++i) sustained.type(101+i*.10);
    auto repeated=sustained.pose(103.65,0,0,false,0);
    requirePet(repeated.bloomAge>.3f && repeated.bloomAge<.95f,
               "long typing run blooms again after cooldown without restarting on every key");
    keys.begin(110);
    requirePet(keys.pose(110,0,0,false,0).bloomAge<0,"reset clears an active bloom");
    PetMotion idle;idle.begin(200);
    requirePet(idle.pose(203.49,0,0,false,0).perch==0,"perch waits for 3.5 seconds of idle");
    auto approach=idle.pose(204.50,0,0,false,0);
    requirePet(approach.perch>0 && approach.perch<1,"idle butterfly approaches the perch");
    for(double t:{205.76,206.3,207.39})
        requirePet(idle.pose(t,0,0,false,0).perch>.999f,"butterfly holds its perch between 5.75 and 7.4 seconds");
    requirePet(idle.pose(210.51,0,0,false,0).perch==0,"butterfly leaves perch after 10.5 seconds");
    idle.begin(220);idle.pose(226,0,0,false,0);
    idle.pointer(226,false);
    requirePet(idle.pose(226.53,0,0,false,0).perch==0,"mouse movement releases idle perch within 520ms");
    requirePet(idle.pose(232,0,0,true,0).perch==0,"quiet mode prevents later idle perch");
    idle.type(233);
    requirePet(idle.pose(233.53,0,0,false,0).perch==0,"keyboard activity releases perch and restarts idle timer");
    requirePet(idle.pose(239,0,0,false,0).perch>.999f,"perch can reenter after interrupted activity");
}
void previewAndHandoff() {
    PetMotion m;
    m.begin(0); m.pointer(1,true); m.type(1.112); m.pointer(1.15,true);
    auto p=m.pose(1.16,0,0,false,0);
    requirePet(p.flight>.5f && p.flight<1 && p.echoes[6]<0,
               "a cancelled mouse contact cannot pin a new flight to the mouse");
    std::vector<unsigned> actual(160*120),landed(160*120);
    drawPixelPet(actual.data(),160,120,p);
    p.flight=p.mouse=p.click=1;
    drawPixelPet(landed.data(),160,120,p);
    requirePet(!pixelRegionEqual(actual,landed,160,130,90,142,99),
               "click-key-click draws an airborne frame before pressing again");
    p=m.pose(1.255,0,0,false,0);
    requirePet(p.echoes[6]>=0 && p.click>.99f,"the new click gets a full contact");
    drawPixelPet(actual.data(),160,120,p);
    auto expected=p; expected.click=expected.mouse=expected.flight=1;
    drawPixelPet(landed.data(),160,120,expected);
    requirePet(actual==landed,"second click lands on the mouse");
    for(int w:{480,960,1280}) {
        const int h=w*5/8;
        auto pos=ChibiPreview::position(w,h);
        float cy=float(pos.y+46*pos.scale)/h;
        requirePet(ChibiPreview::onHero(w,h,.5f,cy) && !ChibiPreview::onHero(w,h,.75f,.9f),
                   "greeting hits the character, not the keyboard or background");
        constexpr Color guard=0xdeadc0de, sky=0x192433;
        std::vector<Color> frame(size_t(w)*h+2,sky);
        frame.front()=frame.back()=guard;
        ChibiPreview demo;
        demo.reset(5);
        demo.move(5.1,.2f,.3f); demo.press(5.2,true); demo.draw(frame.data()+1,w,h,5.5,false);
        requirePet(frame.front()==guard && frame.back()==guard && frame[1]==sky &&
                   frame[1+(pos.y+46*pos.scale)*w+w/2]!=sky,"preview composites over the scene in bounds");
        requirePet(demo.actions==1 && demo.motion.pose(5.51,0,0,false,0).aura>.99f,
                   "greeting is an action distinct from pointer movement");
    }
}
void lotusStageTests() {
    ChibiPreview demo;
    demo.reset(10);
    requirePet(demo.frameLimit(10,20)==20 && demo.frameLimit(12,20)==12 &&
               demo.frameLimit(30,20)==6 && demo.frameLimit(30,0)==0,
               "preview lowers its cap during meditation and sleep");
    demo.type(30.1);
    requirePet(demo.frameLimit(30.11,20)==20 && demo.frameLimit(30.11,6)==6,
               "input restores preview cap without overriding saver policy");

    constexpr Color water=0x234457, guard=0xdeadbeef;
    std::vector<Color> base(W*H+2,water),active(base);
    base.front()=base.back()=active.front()=active.back()=guard;
    PetPose idle;
    moonvale::stage({base.data()+1},idle);
    for(int theme=0;theme<3;++theme) {
        auto charged=idle;
        charged.theme=theme; charged.bloomAge=.46f; charged.rhythm=1;
        charged.echoes[1]=.12f;
        std::fill(active.begin()+1,active.end()-1,water);
        moonvale::stage({active.data()+1},charged);
        requirePet(active.front()==guard && active.back()==guard &&
                   std::equal(base.begin()+1,base.begin()+1+W*230,active.begin()+1),
                   "stage effects stay inside the lake");
        const int x=moonvale::centerX+11,y=moonvale::centerY+10;
        requirePet(active[1+y*W+x]!=base[1+y*W+x],"charged lotus lights the engraved runes");
        auto quiet=charged; quiet.quiet=true; quiet.theme=0;
        std::fill(active.begin()+1,active.end()-1,water);
        moonvale::stage({active.data()+1},quiet);
        requirePet(active==base,"stage quiet suppresses the current input effects");
    }

    std::vector<unsigned> atRest(160*120),bowed(atRest);
    PetPose greet=idle; greet.aura=1;
    drawPixelPet(atRest.data(),160,120,idle);
    drawPixelPet(bowed.data(),160,120,greet);
    requirePet(!pixelRegionEqual(atRest,bowed,160,14,47,48,78) &&
               !pixelRegionEqual(atRest,bowed,160,90,47,120,78),
               "both swords respond to a greeting");
}
void motion16Frames() {
    constexpr unsigned guard=0xabcd4721;
    for(int w:{120,160,320,644}) {
        const int h=w*3/4,n=w*h;
        std::vector<unsigned> pixels(size_t(n)+2,guard),base(size_t(n)+2,guard);
        for(int theme=0;theme<3;++theme) for(int clock=0;clock<3;++clock) {
            PetPose rest;rest.theme=theme;rest.time=.8f+static_cast<float>(clock)*.43f;
            rest.flight=0;
            drawPixelPet(base.data()+1,w,h,rest);
            for(int action=0;action<6;++action) {
                PetPose p=rest;
                if(action==0) p.flight=.35f;
                if(action==1) p.flight=1;
                if(action==2) p.bloomAge=.10f;
                if(action==3) p.bloomAge=.40f;
                if(action==4) p.bloomAge=.80f;
                if(action==5) p.perch=1;
                drawPixelPet(pixels.data()+1,w,h,p);
                requirePet(pixels.front()==guard && pixels.back()==guard,"1.6 actions preserve canvas guards");
                requirePet(pixels!=base,"1.6 flight, petals and perch affect rendered pixels");
                for(int i=0;i<n;++i) {
                    const unsigned c=pixels[size_t(i)+1],a=c>>24;
                    requirePet((c&255)<=a && ((c>>8)&255)<=a && ((c>>16)&255)<=a,
                               "1.6 effects preserve premultiplied alpha");
                    if(a) requirePet(i>=w && i<n-w && i%w && i%w!=w-1,
                                     "1.6 effects preserve transparent margins");
                }
            }
        }
    }
}
// 1.8 idle life keeps to its windows and yields to input, quiet and sleep.
void motion18Tests() {
    PetMotion idle;idle.begin(100);
    requirePet(idle.pose(102.9,0,0,false,0).flourish<0,"swords rest before the first idle twirl");
    const auto twirl=idle.pose(103.5,0,0,false,0);
    requirePet(twirl.flourish>0 && twirl.flourish<1,"first idle twirl follows three seconds of rest");
    requirePet(idle.pose(104.2,0,0,false,0).flourish<0,"idle twirl ends");
    requirePet(idle.pose(107.9,0,0,false,0).flourish>0 && idle.pose(112.8,0,0,false,0).flourish>0,"later idle twirls follow");
    requirePet(idle.pose(116.9,0,0,false,0).flourish<0,"swords settle before sleep");
    requirePet(idle.pose(110.8,0,0,false,0).hum<0 && idle.pose(111.2,0,0,false,0).hum>=0,"humming begins once the butterfly has flown");
    requirePet(idle.pose(116.5,0,0,false,0).hum>5 && idle.pose(117,0,0,false,0).hum<0,"humming phrase ends");
    const auto asleep=idle.pose(119.4,0,0,false,0);
    requirePet(asleep.sleep==1 && asleep.flourish<0 && asleep.hum<0,"sleep suspends idle life");
    idle.type(113.3);
    const auto fresh=idle.pose(113.4,0,0,false,0);
    requirePet(fresh.hum<0 && fresh.flourish<0 && fresh.sleep==0,"input clears idle twirl and humming");
    requirePet(idle.pose(116.5,0,0,false,0).flourish>0 && idle.pose(117.5,0,0,false,0).flourish<0,"idle schedule restarts from the new rest");
    const auto hush=idle.pose(116.5,0,0,true,0);
    requirePet(hush.flourish<0 && hush.hum<0 && hush.auraAge<0 && hush.windX==0 && hush.windY==0,"quiet withholds all 1.8 choreography");
    // The greeting has its own clock, which ends with the aura.
    PetMotion greet;greet.begin(200);greet.greet(201);
    requirePet(greet.pose(201,0,0,false,0).auraAge==0,"greeting age starts at zero");
    const float aged=greet.pose(201.62,0,0,false,0).auraAge;
    requirePet(aged>.61f && aged<.63f,"greeting age follows the clock");
    const auto done=greet.pose(202.75,0,0,false,0);
    requirePet(done.auraAge<0 && done.aura==0,"greeting age ends with the aura");
    // Wind is the window's own travel, eased in and snapped back to rest.
    PetMotion blown;blown.begin(300);
    requirePet(blown.pose(300.5,0,0,false,0).windX==0,"no wind before a drag");
    blown.drag(2.f,-4.f,300.6);
    auto windy=blown.pose(300.6,0,0,false,0);
    requirePet(windy.windX>0 && windy.windX<=1 && windy.windY<0 && windy.windY>=-1,"drag report is clamped and eased in");
    requirePet(windy.windX==-windy.windY,"drag report keeps its proportions");
    for(int i=1;i<=70;++i) windy=blown.pose(300.6+i*.01,0,0,false,0);
    requirePet(windy.windX==0 && windy.windY==0,"wind dies once the drag report stops");
    blown.drag(1,0,301.5); blown.drag(-1,0,301.6);
    requirePet(blown.pose(301.6,0,0,false,0).windX<0,"wind follows a reversed drag");
    blown.drag(1,0,302.5);
    requirePet(blown.pose(302.5,0,0,true,0).windX==0 && blown.windX==0,"quiet clears the wind");
    blown.drag(1,0,303.5); blown.begin(304);
    requirePet(blown.pose(304,0,0,false,0).windX==0 && blown.draggedAt<0,"begin clears drag state");
}
// Equal within a few levels. The sitter is a hair translucent, so an effect
// drawn behind her shifts covered pixels by one or two levels at most.
bool pixelRegionClose(const std::vector<unsigned>& a,const std::vector<unsigned>& b,
                      int w,int x0,int y0,int x1,int y1) {
    for(int y=y0;y<y1;++y) for(int x=x0;x<x1;++x) {
        const unsigned p=a[size_t(y)*w+x+1],q=b[size_t(y)*w+x+1];
        for(int shift:{0,8,16}) if(std::abs(int((p>>shift)&255)-int((q>>shift)&255))>6) return false;
    }
    return true;
}
// Every 1.8 pixel control over four sizes and three themes and clocks.
void pixel18Frames() {
    constexpr unsigned guard=0xabcd4721;
    for(int w:{120,160,224,644}) {
        const int h=w*3/4,n=w*h;
        std::vector<unsigned> dst(size_t(n)+2,guard),base(size_t(n)+2,guard),ref(size_t(n)+2,guard);
        for(int theme=0;theme<3;++theme) for(int clock=0;clock<3;++clock) {
            PetPose rest;rest.theme=theme;rest.time=.8f+static_cast<float>(clock)*.43f;
            drawPixelPet(base.data()+1,w,h,rest);
            for(int action=0;action<12;++action) {
                PetPose p=rest;
                // The reference carries the same bow and rhythm, so only the
                // new effect differs between the two frames.
                PetPose same=rest;
                if(action==0) p.flourish=.3f;
                if(action==1) p.hum=1.3f;
                if(action==2) {p.windX=1;p.windY=0;}
                if(action==3) {p.windX=-.8f;p.windY=.6f;}
                if(action==4) {p.auraAge=.25f;p.aura=1;}
                if(action==5) {p.auraAge=1;p.aura=1;}
                if(action==6) p.rhythm=1;
                if(action==7) p.echoes[2]=.2f;
                if(action==8) {p.echoes[5]=.46f;p.rhythm=1;}
                if(action==9) p.auraAge=1.7f;
                if(action==10) {p.hum=9;p.flourish=2;}
                if(action==11) {p.flourish=.6f;p.hum=.4f;p.windX=-.6f;p.windY=-.5f;p.auraAge=.9f;p.aura=1;p.rhythm=1;}
                if(action==4 || action==5) same.aura=1;
                if(action==6 || action==8) same.rhythm=1;
                if(action==11) {same.aura=1;same.rhythm=1;}
                drawPixelPet(dst.data()+1,w,h,p);
                requirePet(dst.front()==guard && dst.back()==guard,"1.8 effects preserve canvas guards");
                for(int i=0;i<n;++i) {
                    const unsigned c=dst[size_t(i)+1],a=c>>24;
                    requirePet((c&255)<=a && ((c>>8)&255)<=a && ((c>>16)&255)<=a,"1.8 effects preserve premultiplied alpha");
                    if(a) requirePet(i>=w && i<n-w && i%w && i%w!=w-1,"1.8 effects preserve transparent margins");
                }
                if(action==9 || action==10) {
                    requirePet(dst==base,"expired 1.8 controls leave the resting frame");
                    continue;
                }
                requirePet(dst!=base,"1.8 effects change rendered pixels");
                const int eyeX0=58*w/160,eyeY0=40*h/120,eyeX1=79*w/160,eyeY1=48*h/120;
                // Nothing is painted over her eyes.
                if(same.aura || same.rhythm) {
                    drawPixelPet(ref.data()+1,w,h,same);
                    requirePet(pixelRegionClose(dst,ref,w,eyeX0,eyeY0,eyeX1,eyeY1),"greeting array and orbit keep the eyes clear");
                } else requirePet(pixelRegionEqual(dst,base,w,eyeX0,eyeY0,eyeX1,eyeY1),"1.8 effects keep the eyes clear");
                // Twirl, notes, streaks and sparks leave the whole face alone.
                if(action<4 || action==7)
                    requirePet(pixelRegionEqual(dst,base,w,55*w/160,42*h/120,83*w/160,61*h/120),"1.8 effects stay outside the face");
                if(w==160 && action==7) requirePet(!pixelRegionEqual(dst,base,w,50,70,58,78),"key spark flies toward the lotus");
                if(w==160 && action==8) {
                    drawPixelPet(ref.data()+1,w,h,same);
                    requirePet(pixelRegionClose(dst,ref,w,20,20,44,40) && !pixelRegionClose(dst,ref,w,60,58,77,76),"arriving spark flares the lotus only");
                }
            }
        }
    }
    // The petals circle close to her for a full turn, but the front arc
    // never crosses the face above the collar, where the lotus glow reaches.
    std::vector<unsigned> orbit(size_t(160*120)+2),still(size_t(160*120)+2);
    for(int step=0;step<40;++step) {
        PetPose p;p.time=.8f+static_cast<float>(step)*.075f;p.rhythm=.5f;
        PetPose calm=p;calm.rhythm=0;
        drawPixelPet(still.data()+1,160,120,calm);
        drawPixelPet(orbit.data()+1,160,120,p);
        requirePet(pixelRegionClose(orbit,still,160,55,42,83,57),"orbiting petals never cross the face");
    }
}
}
int main() {
    drift::PetProbe::run(); drift::motionTests(); drift::swordTests(); drift::renderedContacts(); drift::frames();
    drift::sampledPixelContacts(); drift::pixelActivityTests(); drift::pixelExpressionFrames();
    drift::flightMotionTests(); drift::flightSamplingTests(); drift::bloomAndPerchTests(); drift::motion16Frames(); drift::previewAndHandoff();
    drift::lotusStageTests(); drift::motion18Tests(); drift::pixel18Frames();
    std::puts("PASS: lotus stage, greeting pose and adaptive preview limits.");
    std::puts("PASS: 216 pixel effect frames, flight timing, reentry, bloom, butterfly and preview composition.");
    std::puts("PASS: pixel animation, 432 action/phase cases, 252 expression frames, wheel burst, reset and fading.");
    std::puts("PASS: 432 frames of idle twirl, humming, greeting array, key sparks, orbiting petals and drag streaks.");
}
