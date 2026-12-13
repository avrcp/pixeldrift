#pragma once
#include "settings.h"
#include "policy.h"
#include "pet_motion.h"

namespace drift {
struct PetWindow {
    HWND hwnd{}, control{};
    bool listening=false,shown=false,failed=false;
    unsigned long long frames=0;
    POINT position{};
    void close();
    void resetLayout() { layout=true; due=0; }
    void greet();
    double tick(HINSTANCE instance,HWND owner,const PetSettings& cfg,const Policy& policy,double t);
private:
    friend struct PetProbe;
    PetMotion motion;
    HDC dc{};
    HBITMAP bitmap{};
    HGDIOBJ original{};
    unsigned* pixels{};
    std::unique_ptr<unsigned[]> samples;
    int width=0,height=0,lastSize=-1,lastStyle=-1,lastTheme=-1;
    bool layout=true,drag=false,moved=false,active=false,pass=false,interactive=false;
    POINT anchor{},start{},lastPointer{};
    LONG travelX=0,travelY=0;
    double draggedAt=-10;
    bool pointerKnown=false;
    double due=0, lastDraw=-1, retry=0, nextRegister=0, nextPointer=0, minFrame=1./24;
    bool open(HINSTANCE instance,HWND owner,const PetSettings& cfg,double t);
    void releaseFrame();
    bool resize(int w);
    void configureInput(bool enable,double t);
    bool present(const PetSettings& cfg,double t);
    void move(POINT pt,bool released);
    void cancel();
    void wake(double t);
    void input(HRAWINPUT data);
    static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp);
};
double secondsNow();
} // namespace drift
