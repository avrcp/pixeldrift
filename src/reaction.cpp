#include "reaction.h"
#include <algorithm>
#include <cmath>

namespace drift {
namespace {
constexpr float tau=6.283185307179586f;
float square(float a) { return a*a; }
struct Palette {
    Color core, halo, second;
    float ellipse, tilt;
};
Palette palette(Scene scene) {
    switch(scene) {
    case Scene::Harbor: return {0xfff0b5,0xff9f46,0xffc477,1.f,0.f};
    case Scene::Station: return {0xf2fdff,0x94d9ff,0xbbcaff,1.f,0.f};
    case Scene::Tide: return {0xe0faff,0x81b4ff,0xc2a1ff,.72f,-.15f};
    case Scene::Aurora: return {0xd0ffef,0x49dabb,0x93a5ff,.64f,0.f};
    case Scene::Silk: return {0xffe4ed,0xd69fb9,0xb0a5ea,.83f,-.3f};
    case Scene::Eclipse: return {0xffe7bb,0xe6a15b,0xb1b7d0,.48f,-.34f};
    case Scene::Koi: return {0xfff4cf,0xb9d9bd,0xf0b986,.53f,0.f};
    case Scene::Moonvale: return {0xfff0bd,0xffbc64,0x7ddcd5,.51f,-.07f};
    case Scene::Sect: return {0xffedbe,0xefad64,0x83cffb,.64f,-.08f};
    default: return {0xe0faff,0x75c7e9,0xb7d7ee,1.f,0.f};
    }
}

// One small rasterizer handles all logical canvas sizes. Pixel scenes use
// square samples; smooth scenes preserve fractional mouse coordinates.
struct Ink {
    Color* pixels;
    int width, height;
    bool smooth;
    void blend(int x,int y,Color color,float alpha) const {
        if (static_cast<unsigned>(x)<static_cast<unsigned>(width)
            && static_cast<unsigned>(y)<static_cast<unsigned>(height)) {
            Color& p=pixels[y*width+x];
            p=mix(p,color,alpha);
        }
    }
    void point(float x,float y,Color color,float alpha) const {
        const int ix=static_cast<int>(std::floor(x)), iy=static_cast<int>(std::floor(y));
        if (!smooth) { blend(ix,iy,color,alpha); return; }
        const float fx=x-static_cast<float>(ix), fy=y-static_cast<float>(iy);
        blend(ix,iy,color,alpha*(1.f-fx)*(1.f-fy));
        blend(ix+1,iy,color,alpha*fx*(1.f-fy));
        blend(ix,iy+1,color,alpha*(1.f-fx)*fy);
        blend(ix+1,iy+1,color,alpha*fx*fy);
    }
    void glow(float x,float y,float radius,Color color,float alpha) const {
        const int left=std::max(0,static_cast<int>(x-radius));
        const int right=std::min(width-1,static_cast<int>(x+radius));
        const int top=std::max(0,static_cast<int>(y-radius));
        const int bottom=std::min(height-1,static_cast<int>(y+radius));
        const float inverse=1.f/(radius*radius);
        for (int j=top;j<=bottom;++j) for (int i=left;i<=right;++i) {
            const float dx=static_cast<float>(i)-x, dy=static_cast<float>(j)-y;
            const float weight=1.f-(dx*dx+dy*dy)*inverse;
            if (weight>0.f) blend(i,j,color,alpha*weight*weight);
        }
    }
    void spark(float x,float y,Color color,float alpha,bool large) const {
        point(x,y,color,alpha);
        if (!smooth && large) {
            const int ix=static_cast<int>(x), iy=static_cast<int>(y);
            blend(ix+1,iy,color,alpha*.52f);
            blend(ix,iy+1,color,alpha*.52f);
            blend(ix+1,iy+1,color,alpha*.32f);
        }
    }
};
bool validInput(float x,float y,double time) {
    return std::isfinite(x) && std::isfinite(y) && std::isfinite(time)
        && x>=-1.f && y>=-1.f && x<=static_cast<float>(SectWidth)
        && y<=static_cast<float>(SectHeight);
}
}

void Reaction::clear() { *this=Reaction{}; }

void Reaction::move(float x,float y,double time) {
    if (!validInput(x,y,time)) return;
    if (tracking_ && time<lastTime_) clear();
    const float dx=x-lastX_, dy=y-lastY_;
    if (tracking_ && dx*dx+dy*dy<.04f) return;
    const bool connect=tracking_ && time-lastTime_<.24 && dx*dx+dy*dy<220.f*220.f;
    Trail& trail=trails_[trailHead_];
    trail={x,y,connect?lastX_:x,connect?lastY_:y,time,true};
    trailHead_=(trailHead_+1u)%static_cast<unsigned>(trails_.size());
    lastX_=x; lastY_=y; lastTime_=time; tracking_=true;
}

void Reaction::pulse(float x,float y,double time) {
    if (!validInput(x,y,time)) return;
    Pulse& p=pulses_[pulseHead_];
    p={x,y,time,++serial_,true};
    pulseHead_=(pulseHead_+1u)%static_cast<unsigned>(pulses_.size());
}

void Reaction::draw(World& world,double time) {
    if (!world.frame || !std::isfinite(time)) return;
    const bool smooth=world.smooth();
    const Ink ink{world.frame,world.width(),world.height(),smooth};
    const Palette colors=palette(world.scene);
    const float scale=smooth?float(world.width())/SW:.62f;
    for (unsigned i=0;i<static_cast<unsigned>(trails_.size());++i) {
        Trail& trail=trails_[i];
        if (!trail.active) continue;
        const double elapsed=time-trail.born;
        if (elapsed<0. || elapsed>=.92) { trail.active=false; continue; }
        const float age=static_cast<float>(elapsed);
        const float fade=square(1.f-age/.92f);
        const float dx=trail.x-trail.fromX, dy=trail.y-trail.fromY;
        const float length=std::sqrt(dx*dx+dy*dy);
        const int steps=std::max(1,static_cast<int>(std::ceil(length/(2.1f*scale))));
        for (int j=0;j<=steps;++j) {
            const float t=static_cast<float>(j)/static_cast<float>(steps);
            const float x=trail.fromX+dx*t, y=trail.fromY+dy*t-age*2.4f*scale;
            ink.glow(x,y,4.5f*scale,colors.halo,fade*.065f);
            ink.point(x,y,colors.core,fade*.36f);
        }
        // Match the movement to each pixel landscape.
        if (!smooth || (i%3u)==0u) {
            const float phase=static_cast<float>(i)*2.37f+age*3.f;
            const float x=trail.x+std::sin(phase)*age*(smooth?9.f:15.f)*scale;
            const float y=trail.y+(world.scene==Scene::Station?23.f:-18.f)*age*scale;
            ink.glow(x,y,4.f*scale,colors.halo,fade*.23f);
            ink.spark(x,y,colors.core,fade*.92f,(i%3u)==1u);
        }
    }
    for (Pulse& pulse:pulses_) {
        if (!pulse.active) continue;
        const double elapsed=time-pulse.born;
        if (elapsed<0. || elapsed>=1.45) { pulse.active=false; continue; }
        const float age=static_cast<float>(elapsed);
        const float fade=square(1.f-age/1.45f);
        const float expansion=1.f-std::exp(-age*2.2f);
        const float radius=(5.f+65.f*expansion)*scale;
        const float rotation=colors.tilt;
        const float ca=std::cos(rotation), sa=std::sin(rotation);
        for (int layer=0;layer<2;++layer) {
            const float rr=radius*(layer==0?1.f:.73f);
            const int count=std::max(20,static_cast<int>(rr*5.f));
            for (int j=0;j<count;++j) {
                const float a=tau*static_cast<float>(j)/static_cast<float>(count);
                const float u=rr*std::cos(a), v=rr*colors.ellipse*std::sin(a);
                const float x=pulse.x+ca*u-sa*v, y=pulse.y+sa*u+ca*v;
                const float shimmer=.68f+.32f*std::sin(a*3.f+age*3.f);
                ink.point(x,y,layer==0?colors.halo:colors.second,fade*shimmer*(layer==0?.65f:.35f));
                if (smooth && (j%3)==0) ink.glow(x,y,2.6f,colors.halo,fade*.055f);
            }
        }
        ink.glow(pulse.x,pulse.y,(12.f+age*13.f)*scale,colors.halo,fade*.12f);
        Rng rng{pulse.seed*747796405u+2891336453u};
        for (int j=0;j<(smooth?14:23);++j) {
            const bool spiral=world.scene==Scene::Tide;
            const float a=spiral ? j*2.39996f+age*2.1f : rng.unit()*tau;
            const float velocity=(19.f+35.f*rng.unit())*scale;
            const float distance=age*velocity;
            const float x=pulse.x+std::cos(a)*distance;
            const float drift=world.scene==Scene::Harbor?-21.f:world.scene==Scene::Station?25.f:spiral?0.f:7.f;
            const float y=pulse.y+std::sin(a)*distance*.8f+age*age*drift*scale;
            const float strength=fade*(.45f+.5f*rng.unit());
            ink.glow(x,y,3.8f*scale,colors.halo,strength*(smooth?.18f:.38f));
            ink.spark(x,y,colors.core,strength,j%4==0);
            if(world.scene==Scene::Station && j%5==0) {
                ink.point(x-1,y,colors.core,strength*.83f);
                ink.point(x+1,y,colors.core,strength*.83f);
                ink.point(x,y-1,colors.core,strength*.83f);
                ink.point(x,y+1,colors.core,strength*.83f);
            }
            if(spiral) for(int l=1;l<=4;++l) {
                float theta=a-l*.084f, d=distance*(1-l*.056f);
                ink.point(pulse.x+std::cos(theta)*d,pulse.y+std::sin(theta)*d*.8f,
                    colors.second,strength*(1.f-.18f*l));
            }
            if (smooth) ink.point(x-std::cos(a)*2.f,y-std::sin(a)*1.6f,colors.halo,strength*.32f);
        }
    }
}
} // namespace drift
