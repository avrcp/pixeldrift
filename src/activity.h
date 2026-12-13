#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace drift {
struct LocalPoint { float x,y; };
struct Activity {
    // Match the centred cover transform of the selected renderer.
    static LocalPoint map(float px,float py,int width,int height,int sourceW,int sourceH,bool tiled) {
        float scale=std::max(float(width)/sourceW,float(height)/sourceH);
        if(tiled) scale=std::ceil(scale*8.f)/8.f;
        float x0=(width-sourceW*scale)*.5f,y0=(height-sourceH*scale)*.5f;
        if(tiled) { x0=std::floor(x0); y0=std::floor(y0); }
        return {std::clamp((px+.5f-x0)/scale-.5f,0.f,float(sourceW-1)),
                std::clamp((py+.5f-y0)/scale-.5f,0.f,float(sourceH-1))};
    }
    struct Result { bool move,pulse; };
    bool armed=false;
    int x=0,y=0;
    std::uint32_t stamp=0;
    double lastPulse=-10.;
    // Desktop input is deliberately anonymous. A timestamp change with a
    // stationary pointer can be a key, a button or a wheel event.
    Result sample(int px,int py,std::uint32_t inputTime,bool explicitPulse,double now) {
        bool motion=armed && (px!=x || py!=y);
        bool pulse=(explicitPulse || (armed && !motion && inputTime!=stamp)) &&
                   now-lastPulse>=.20;
        if(pulse) lastPulse=now;
        x=px; y=py; stamp=inputTime; armed=true;
        return {motion,pulse};
    }
};
} // namespace drift
