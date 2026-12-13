#pragma once
#include "pet_art.h"
#include <algorithm>
#include <cmath>

namespace drift {
// Geometry shared by the two painters. Direction is from the tip up to the hilt.
struct SwordPose {
    float x,y,dx,dy,impact;
    int column;
};
inline SwordPose swordPose(const PetPose& p,bool right) {
    float sign=right?1.f:-1.f;
    float clock=p.time*2.15f+(right?1.2f:0.f);
    float bob=std::sin(clock),sway=std::cos(clock*.79f);
    float tap=p.quiet?0.f:(right?p.right:p.left);
    float press=right && !p.quiet?p.click:0.f;
    float reach=right && !p.quiet?std::max(p.mouse,press):0.f;
    if(press>0) tap=0;
    int key=right?p.rightKey:p.leftKey;
    float x0=(right?202.f:69.f)+sway*2.5f+sign*p.aura*3.f;
    float y0=157+3*bob+9*p.sleep-3*p.aura;
    float land=32.f+16.f*key;
    float x=x0+(land-x0)*tap;
    float y=y0+(192-y0)*tap;
    float tilt=sign*(.226f+.025f*sway+.034f*p.aura);
    tilt+=(sign*(right?.26f:.13f)-tilt)*tap;
    if(right && reach>0) {
        x+=(272.f+(1-press)*p.gazeX*5-x)*reach;
        float hover=163.f+2*bob+p.gazeY*3.f;
        y+=(hover+(190-hover)*press-y)*reach;
        tilt+=(-.245f-tilt)*reach;
    }
    float hit=std::clamp((std::max(tap,press)-.78f)/.22f,0.f,1.f);
    return {x,y,tilt,-std::sqrt(1-tilt*tilt),hit,reach>.5f?-1:key};
}
} // namespace drift
