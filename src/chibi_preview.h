#pragma once
#include "pet_motion.h"
#include "moonvale_stage.h"

namespace drift {
// The preview is pure local playback. It owns no HWND, hooks, input
// registration, or timer. Its only inputs are the preview window's messages.
struct ChibiPreview {
    PetMotion motion;
    unsigned actions=0;
    int theme=0;
    float gazeX=0,gazeY=0;
    void reset(double t) {
        motion.begin(t); gazeX=gazeY=0;
    }
    int frameLimit(double t,int cap) const {
        const double idleAge=t-motion.idle;
        if(idleAge>=19.4) return std::min(cap,6);
        if(idleAge>=1.65) return std::min(cap,12);
        return cap;
    }
    void type(double t) { motion.type(t); ++actions; }
    void press(double t,bool greet) {
        if(greet) motion.greet(t); else motion.pointer(t,true);
        ++actions;
    }
    void move(double t,float u,float v) {
        gazeX=std::clamp((u-.5f)*2.75f,-1.f,1.f);
        gazeY=std::clamp((v-.62f)*2.65f,-1.f,1.f);
        motion.pointer(t,false);
    }
    struct Placement { int scale,x,y; };
    static Placement position(int w,int h) {
        int factor=std::clamp((w+240)/480,1,3);
        return {factor,w/2-68*factor,h*9/10-116*factor};
    }
    static bool onHero(int w,int h,float u,float v) {
        auto pos=position(w,h);
        const float x=((u*w-pos.x)/pos.scale-68)/30;
        const float y=((v*h-pos.y)/pos.scale-46)/38;
        return x*x+y*y<1;
    }
    static Color over(Color dst,Color px) {
        const unsigned alpha=px>>24;
        if(alpha==255) return px&0xffffff;
        const unsigned inv=255-alpha;
        const unsigned rb=(((dst&0xff00ff)*inv)>>8)&0xff00ff;
        const unsigned g=(((dst&0x00ff00)*inv)>>8)&0x00ff00;
        return (px&0xffffff)+rb+g;
    }
    static void composite(Color* frame,int w,int h,const PetPose& pose) {
        Color sprite[160*120];
        drawPixelPet(sprite,160,120,pose);
        const auto pos=position(w,h);
        const int firstY=std::max(0,-pos.y/pos.scale);
        const int endY=std::min(120,(h-pos.y+pos.scale-1)/pos.scale);
        const int firstX=std::max(0,-pos.x/pos.scale);
        const int endX=std::min(160,(w-pos.x+pos.scale-1)/pos.scale);
        if(pos.scale==1 && firstX<endX) {
            for(int j=firstY;j<endY;++j) {
                auto* dst=frame+(j+pos.y)*w+(firstX+pos.x);
                auto* src=sprite+j*160+firstX;
                for(int i=firstX;i<endX;++i,++dst,++src)
                    if(*src>>24) *dst=over(*dst,*src);
            }
            return;
        }
        for(int j=firstY;j<endY;++j) for(int i=firstX;i<endX;++i) {
            const Color px=sprite[j*160+i];
            const unsigned alpha=px>>24;
            if(!alpha) continue;
            const int x=pos.x+i*pos.scale,y=pos.y+j*pos.scale;
            for(int r=y;r<y+pos.scale;++r) for(int k=x;k<x+pos.scale;++k) {
                if(unsigned(k)>=unsigned(w) || unsigned(r)>=unsigned(h)) continue;
                auto& d=frame[r*w+k];
                d=over(d,px);
            }
        }
    }
    void draw(Color* frame,int w,int h,double t,bool quiet,bool moonvaleScene=false) {
        const auto pose=motion.pose(t,gazeX,gazeY,quiet,theme);
        if(moonvaleScene && w==W && h==H) moonvale::stage({frame},pose);
        composite(frame,w,h,pose);
    }
};
} // namespace drift
