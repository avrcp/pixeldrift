#pragma once
#include <windows.h>
#include "scenes.h"

namespace drift {
enum class Backend { Auto, Gdi, Gpu, Layer };
constexpr int rates[]{6,12,20,30}, amounts[]{50,100,150};
constexpr int speeds[]{50,100,150,200};
constexpr wchar_t controlClass[]=L"PixelDrift.Controller.6D19";
constexpr UINT menuMsg=WM_APP+1, queryMsg=WM_APP+2, applyMsg=WM_APP+3;
enum Command : int {
    Menu=10, Pause, Resume, Quit, Toggle, ToggleCover, ToggleBattery, Reconnect, ToggleInteraction,
    Scene0=100, Rate0=110, Density0=120, Backend0=130, Speed0=140,
    PetShow=150, PetHide, PetLock, PetReact, PetHome, PetAura, WithWallpaper, PetMoved,
    PetStyle0=160, PetTheme0=170, PetSize0=180,
    LaunchScene0=200, LaunchSolo0=210, LaunchPair0=220
};
// Keep legacy command IDs untouched, including gaps between command groups.
constexpr int legacyScenes=9, extendedSlots=20, extraScene=300, extraLaunch=320;
static_assert(sceneCount>=legacyScenes && sceneCount-legacyScenes<=extendedSlots);
constexpr WPARAM sceneCapacityQuery=23;
enum class SceneLaunch { Keep, Solo, Pair };
constexpr int selectSceneCommand(int index) {
    return index<legacyScenes ? Scene0+index : extraScene+index-legacyScenes;
}
constexpr int launchSceneCommand(int index, SceneLaunch launch) {
    const int mode=int(launch);
    return index<legacyScenes ? LaunchScene0+10*mode+index : extraLaunch+extendedSlots*mode+index-legacyScenes;
}
struct SceneCommand { int index=-1; bool launch=false; SceneLaunch mode=SceneLaunch::Keep; };
constexpr SceneCommand decodeSceneCommand(int id) {
    if(id<Scene0) return {};
    if(id>=Scene0 && id<Scene0+legacyScenes) return {id-Scene0,false,SceneLaunch::Keep};
    if(id>=extraScene && id<extraScene+sceneCount-legacyScenes) return {legacyScenes+id-extraScene,false,SceneLaunch::Keep};
    for(int m=0;m<3;++m) {
        const int v=id-(LaunchScene0+10*m), e=id-(extraLaunch+extendedSlots*m);
        if(v>=0 && v<legacyScenes) return {v,true,SceneLaunch(m)};
        if(e>=0 && e<sceneCount-legacyScenes) return {legacyScenes+e,true,SceneLaunch(m)};
    }
    return {};
}
constexpr int sceneForKey(WPARAM key) {
    return key>='1' && key<='9' ? int(key-'1') : key=='0' && sceneCount>9 ? 9 : -1;
}
struct PetSettings {
    static constexpr int home=-100000;
    int style=0,theme=0,size=1,x=home,y=home;
    bool enabled=false,pass=false,input=true;
};
struct Settings {
    Scene scene=Scene::Harbor;
    int fps=12, density=100, speed=100;
    bool autoPause=true, freezeBattery=false, interaction=true;
    Backend backend=Backend::Auto;
    PetSettings pet;
    wchar_t ini[MAX_PATH]{};
    void load();
    bool save() const;
    bool savePet(bool standalone) const;
};
struct Options {
    bool preview=false, chibiPreview=false, benchmark=false, petOnly=false;
    int petRequest=0,sceneRequest=-1,styleRequest=-1;
    int action=0;
    bool parse(int argc,wchar_t** argv,Settings& cfg);
};
int remote(HWND target,int command,int style=-1);
} // namespace drift
