#pragma once
#include "pet_art.h"
#include <algorithm>
#include <cmath>

namespace drift {
// Choreography is generated from anonymous activity, never from key positions.
struct PetMotion {
    double origin=0,idle=0,stroke[2]{-10,-10},mouseAt=-10,clickAt=-10,auraAt=-10;
    double sampled=0;
    float x=0,y=0,reach=0;
    int columns[2]{1,9};
    bool nextRight=false;
    std::array<double,7> lightAt{{-10,-10,-10,-10,-10,-10,-10}};
    double activeAt=-10,wokeAt=-10,lastKey=-10;
    int run=0;
    double bloomAt=-10,departAt=-10,glideStart=-10,glideSpan=.20;
    float glideFrom=0,perchFrom=0;
    bool toMouse=false;
    float dragX=0,dragY=0,windX=0,windY=0;
    double draggedAt=-10;
    // The window reports its own travel in widths per second while dragged.
    void drag(float vx,float vy,double t) { dragX=std::clamp(vx,-1.f,1.f); dragY=std::clamp(vy,-1.f,1.f); draggedAt=t; }
    // Sample the path from event time, even after a long gap between repaints.
    float flightAt(double t) const {
        const float u=ease((t-glideStart)/glideSpan);
        if(!toMouse) return glideFrom*(1-u);
        return (glideFrom+(1-glideFrom)*u)*(1-ease((t-mouseAt-.76)/.32));
    }
    void redirect(double t,bool outward,double duration) {
        glideFrom=flightAt(t);
        glideStart=t; glideSpan=duration; toMouse=outward;
    }
    float perchAt(double t) const {
        const double age=t-idle;
        return perchFrom*(1-ease((t-departAt)/.52))+
               ease((age-3.5)/2.05)*(1-ease((age-7.65)/2.65));
    }
    void wake(double t) {
        if(t-idle>=3.5) { perchFrom=perchAt(t); departAt=t; }
        idle=t;
    }
    void begin(double t) {
        *this=PetMotion{};
        origin=idle=sampled=t;
    }
    void attend(double t) {
        if(t-activeAt>1.88) wokeAt=t;
        activeAt=t;
    }
    void type(double t) {
        if(t-std::max(stroke[0],stroke[1])<.045) return;
        run=t-lastKey<.37?std::min(run+1,7):1;
        attend(t); lastKey=t;
        int k=nextRight?1:0;
        if(run>=6 && t-bloomAt>1.35) bloomAt=t;
        if(toMouse) redirect(t,false,.155);
        wake(t); stroke[k]=t;
        int first=k?9:1;
        columns[k]=first+(columns[k]-first+1)%3;
        lightAt[k*3+columns[k]-first]=t+.066;
        if(lightAt[6]>t) lightAt[6]=-10;
        nextRight=!nextRight;
        mouseAt=clickAt=t-10;
    }
    void pointer(double t,bool button) {
        wake(t); attend(t);
        // A key cancelled the old mouse hold. A new click owns its contact
        // even if the previous ripple is still visible.
        if(button && !toMouse) lightAt[6]=-10;
        if(button || t-std::max(stroke[0],stroke[1])>.26) {
            if(!toMouse || t-mouseAt>.76 || (button && glideStart+glideSpan>t+.092))
                redirect(t,true,button?.092:.20);
            mouseAt=t;
        }
        if(button) {
            clickAt=t;
            stroke[1]=t-10;
            for(int i=3;i<6;++i) if(lightAt[i]>t) lightAt[i]=-10;
            // Coalesce fast wheel reports so they cannot constantly restart
            // the pixel contact before the mouse button has been drawn.
            if(t-lightAt[6]>=.055) lightAt[6]=t+.100;
        }
    }
    void greet(double t) { wake(t); auraAt=t; }
    static float unit(double v) { return float(std::clamp(v,0.,1.)); }
    static float ease(double v) { float a=unit(v);return a*a*(3.f-2.f*a); }
    static float tap(double dt) {
        return ease(dt/.066)*(1.f-ease((dt-.116)/.144));
    }
    PetPose pose(double t,float targetX,float targetY,bool quiet,int theme) {
        float approach=1.f-float(std::exp(-std::max(t-sampled,0.)*16.));
        sampled=t;
        x+=(targetX-x)*approach; y+=(targetY-y)*approach;
        PetPose p;
        p.time=float(std::fmod(t-origin,3600.)); p.theme=theme; p.quiet=quiet;
        p.sleep=ease((t-idle-18.)/1.3);
        p.aura=ease((t-auraAt)/.24)*(1.f-ease((t-auraAt-.48)/1.12));
        if(!quiet) {
            p.flight=flightAt(t);
            p.returning=!toMouse || t-mouseAt>.76;
            p.perch=perchAt(t);
            if(t>=bloomAt && t-bloomAt<.95) p.bloomAge=float(t-bloomAt);
            p.gazeX=x; p.gazeY=y;
            const double age=t-activeAt;
            p.attention=ease((t-wokeAt)/.105)*(1.f-ease((age-1.52)/.38));
            p.rhythm=unit((run-2)/4.)*(1.f-ease((t-lastKey-.28)/.66));
            for(size_t i=0;i<p.echoes.size();++i) {
                double elapsed=t-lightAt[i];
                if(elapsed>=0 && elapsed<.46) p.echoes[i]=float(elapsed);
            }
            p.left=tap(t-stroke[0]);p.right=tap(t-stroke[1]);
            p.leftKey=columns[0];p.rightKey=columns[1];
            // The right sword travels to the mouse before the downward arc.
            double dt=t-clickAt;
            p.click=ease((dt-.052)/.048)*(1.f-ease((dt-.154)/.141));
            float resting=1.f-ease((t-mouseAt-.76)/.32);
            reach+=(resting-reach)*approach;
            if(dt<.3) reach=std::max(reach,ease(dt/.092));
            reach=std::min(reach,1.f-p.right);
            p.mouse=reach;
            // Idle life between the first rest and sleep: the swords twirl
            // three times, and she hums once the butterfly has flown off.
            const double rest=t-idle;
            if(p.sleep<=0.f) {
                const double twirl=std::fmod(rest-3.,4.6);
                if(rest>=3. && rest<14. && twirl<1.15) p.flourish=float(twirl/1.15);
                if(rest>=10.9 && rest<16.6) p.hum=float(rest-10.9);
            }
            const double greeted=t-auraAt;
            p.auraAge=greeted>=0 && greeted<1.7 ? float(greeted) : -1.f;
        }
        // Wind eases in from the latest drag report and dies when it stops.
        if(quiet) windX=windY=0;
        else {
            const bool dragged=t-draggedAt<.09;
            windX+=((dragged?dragX:0.f)-windX)*approach;
            windY+=((dragged?dragY:0.f)-windY)*approach;
            // Snap the exponential tail so a stopped drag really reads as zero.
            if(std::abs(windX)<.002f) windX=0;
            if(std::abs(windY)<.002f) windY=0;
        }
        p.windX=windX; p.windY=windY;
        return p;
    }
    double interval(double t,bool saver) const {
        bool active=t-idle<1.65;
        return active ? (saver?1./12:1./24) : (t-idle>19.4?.5:(saver?.2:.125));
    }
};
} // namespace drift
