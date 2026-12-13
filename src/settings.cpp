#include "settings.h"
#include <cstdio>
#include <cwchar>
#include <iterator>

namespace drift {
namespace {
int indexOf(const wchar_t* text,const wchar_t* const* choices,int count) {
    for(int i=0;i<count;++i) if(!wcscmp(text,choices[i])) return i;
    return -1;
}
template<size_t N> int number(const wchar_t* s,const int (&valid)[N]) {
    for(int v:valid) {
        wchar_t n[16]{};
        swprintf_s(n,L"%d",v);
        if(!wcscmp(s,n)) return v;
    }
    return 0;
}
}
void Settings::load() {
    DWORD n=GetModuleFileNameW(nullptr,ini,MAX_PATH);
    if(!n || n>=MAX_PATH-16) { ini[0]=0; return; }
    auto slash=wcsrchr(ini,L'\\');
    if (!slash) { ini[0]=0; return; }
    wcscpy_s(slash+1,MAX_PATH-size_t(slash+1-ini),L"PixelDrift.ini");
    auto read=[&](const wchar_t* key,int fallback){
        return int(GetPrivateProfileIntW(L"wallpaper",key,fallback,ini));
    };
    int s=read(L"scene",0), b=read(L"backend",0);
    if(validScene(s)) scene=Scene(s);
    if(unsigned(b)<4) backend=Backend(b);
    int hz=read(L"fps",12), d=read(L"density",100), speedValue=read(L"speed",100);
    for(int v:rates) if(hz==v) fps=v;
    for(int v:amounts) if(d==v) density=v;
    for(int v:speeds) if(speedValue==v) speed=v;
    autoPause=read(L"auto_pause",1)!=0;
    freezeBattery=read(L"pause_battery",0)!=0;
    interaction=read(L"interaction",1)!=0;
    auto option=[&](const wchar_t* key,int fallback,int lo=0,int hi=1) {
        int v=int(GetPrivateProfileIntW(L"pet",key,fallback,ini));
        return v<lo || v>hi ? fallback : v;
    };
    pet.enabled=option(L"enabled",0)!=0;
    pet.style=option(L"style",0);
    pet.theme=option(L"theme",option(L"hat",0,0,2),0,2);
    pet.size=option(L"size",1,0,2);
    pet.pass=option(L"pass",0)!=0;
    pet.input=option(L"input",1)!=0;
    pet.x=option(L"x",PetSettings::home,-65535,65535);
    pet.y=option(L"y",PetSettings::home,-65535,65535);
}
bool Settings::savePet(bool standalone) const {
    if(!*ini) return false;
    // Running the pet alone must not turn it on for the next wallpaper start.
    int enabled=standalone ? int(GetPrivateProfileIntW(L"pet",L"enabled",0,ini)==1) : int(pet.enabled);
    wchar_t data[240]{};
    swprintf_s(data,L"enabled=%d\nstyle=%d\ntheme=%d\nsize=%d\npass=%d\ninput=%d\nx=%d\ny=%d\n",
               enabled,pet.style,pet.theme,pet.size,pet.pass,pet.input,pet.x,pet.y);
    for(auto& ch:data) if(ch==L'\n') ch=0;
    return WritePrivateProfileSectionW(L"pet",data,ini)!=FALSE;
}
bool Settings::save() const {
    if(!*ini) return false;
    wchar_t data[260]{};
    swprintf_s(data,L"scene=%d\nfps=%d\ndensity=%d\nauto_pause=%d\npause_battery=%d\nbackend=%d\nspeed=%d\ninteraction=%d\n",
        int(scene),fps,density,autoPause,freezeBattery,int(backend),speed,interaction);
    for(auto& ch:data) if(ch==L'\n') ch=0;
    return WritePrivateProfileSectionW(L"wallpaper",data,ini)!=FALSE;
}
bool Options::parse(int argc,wchar_t** argv,Settings& cfg) {
    if(argc==2 && !wcscmp(argv[1],L"--chibi-preview")) {
        preview=chibiPreview=true;
        cfg.scene=Scene::Moonvale;
        cfg.pet.enabled=false;
        cfg.interaction=true;
        cfg.fps=20;
        cfg.speed=100;
        cfg.backend=Backend::Auto;
        return true;
    }
    constexpr const wchar_t* engines[]{L"auto",L"gdi",L"gpu",L"layer"};
    constexpr const wchar_t* styles[]{L"smooth",L"pixel"};
    constexpr const wchar_t* themeNames[]{L"jade",L"ember",L"moon"};
    constexpr const wchar_t* sizes[]{L"small",L"medium",L"large"};
    for(int i=1;i<argc;++i) {
        auto key=[&](const wchar_t* s){return !wcscmp(argv[i],s);};
        if(key(L"--preview")) preview=true;
        else if(key(L"--pet-only")) petOnly=true;
        else if(key(L"--no-occlusion")) { benchmark=true; cfg.autoPause=false; }
        else if(key(L"--status") && argc==2) action=-1;
        else if(key(L"--pause") && argc==2) action=Pause;
        else if(key(L"--resume") && argc==2) action=Resume;
        else if(key(L"--quit") && argc==2) action=Quit;
        else if(key(L"--reconnect") && argc==2) action=Reconnect;
        else if(i+1>=argc) return false;
        else if(key(L"--pet") || key(L"--pet-lock") || key(L"--pet-input")) {
            bool enable=!wcscmp(argv[i+1],L"on");
            if(!enable && wcscmp(argv[i+1],L"off")) return false;
            if(key(L"--pet")) { cfg.pet.enabled=enable; petRequest=enable?PetShow:PetHide; }
            else if(key(L"--pet-lock")) cfg.pet.pass=enable;
            else cfg.pet.input=enable;
            ++i;
        } else if(key(L"--pet-style")) {
            if((cfg.pet.style=indexOf(argv[++i],styles,2))<0) return false;
            styleRequest=cfg.pet.style;
        } else if(key(L"--pet-theme")) {
            if((cfg.pet.theme=indexOf(argv[++i],themeNames,3))<0) return false;
        } else if(key(L"--pet-size")) {
            if((cfg.pet.size=indexOf(argv[++i],sizes,3))<0) return false;
        } else if(key(L"--scene")) {
            const auto id=argv[++i];
            int n=0;
            while(n<sceneCount && wcscmp(sceneDef(Scene(n)).id,id)) ++n;
            if(!validScene(n)) return false;
            cfg.scene=Scene(n); sceneRequest=n;
        } else if(key(L"--speed")) {
            cfg.speed=number(argv[++i],speeds);
            if(!cfg.speed) return false;
        } else if(key(L"--interaction")) {
            ++i;
            if(key(L"on")) cfg.interaction=true;
            else if(key(L"off")) cfg.interaction=false;
            else return false;
        } else if(key(L"--backend")) {
            int n=indexOf(argv[++i],engines,4);
            if(n<0) return false;
            cfg.backend=Backend(n);
        } else if(key(L"--fps")) {
            cfg.fps=number(argv[++i],rates);
            if(!cfg.fps) return false;
        } else if(key(L"--density")) {
            cfg.density=number(argv[++i],amounts);
            if(!cfg.density) return false;
        } else return false;
    }
    if(petOnly && (preview || petRequest==PetHide || benchmark)) return false;
    if(preview && petRequest==PetShow) return false;
    if(preview) cfg.pet.enabled=false;
    if(petOnly) cfg.pet.enabled=true;
    return true;
}
int remote(HWND target,int command,int style) {
    if(!target) return 2;
    DWORD_PTR reply=0;
    if(command!=-1) {
        if(command==Menu) {
            DWORD pid=0; GetWindowThreadProcessId(target,&pid);
            AllowSetForegroundWindow(pid);
        }
        // Zero keeps the saved style for callers without an explicit override.
        return PostMessageW(target,applyMsg,WPARAM(command),LPARAM(style+1))?0:3;
    }
    constexpr const char* labels[]{"state","frames","fps","backend","scene","density","raised","zorder_ok","pid","speed","width","height","interaction",
        "pet","pet_only","pet_style","pet_theme","pet_size","pet_lock","pet_input","pet_frames","pet_visible","pet_registered"};
    char buf[880]{};
    int pos=0;
    for(size_t i=0;i<std::size(labels);++i) {
        if(!SendMessageTimeoutW(target,queryMsg,i,0,SMTO_ABORTIFHUNG|SMTO_BLOCK,1500,&reply))
            return 3;
        pos+=sprintf_s(buf+pos,sizeof(buf)-pos,"%s=%llu\n",labels[i],static_cast<unsigned long long>(reply));
    }
    DWORD n=0;
    if(!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),buf,DWORD(pos),&n,nullptr)) return 4;
    return 0;
}
} // namespace drift
