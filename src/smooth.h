#pragma once
#include "canvas.h"

namespace drift {
constexpr int SW=800, SH=500;

// Only the currently selected style owns buffers. Continuous coordinates
// place the centre of the top-left sample at (0, 0).
template<int Width,int Height>
struct SmoothSurface {
    Color* pixels;
    static bool inside(int x,int y) { return unsigned(x)<Width && unsigned(y)<Height; }
    Color get(int x,int y) const { return inside(x,y)?pixels[y*Width+x]:0; }
    void dot(int x,int y,Color rgb) const {
        if(inside(x,y)) pixels[y*Width+x]=rgb;
    }
    void blend(int x,int y,Color rgb,float alpha) const {
        if(inside(x,y)) pixels[y*Width+x]=mix(pixels[y*Width+x],rgb,alpha);
    }
    void glow(float x,float y,float radius,Color rgb,float alpha) const {
        if(radius<=0.f || alpha<=0.f) return;
        int left=std::max(0,int(x-radius)),right=std::min(Width-1,int(x+radius));
        int top=std::max(0,int(y-radius)),bottom=std::min(Height-1,int(y+radius));
        float inv=1.f/(radius*radius);
        for(int j=top;j<=bottom;++j) {
            float yWeight=1.f-(j-y)*(j-y)*inv;
            for(int i=left;i<=right;++i) {
                float f=yWeight-(i-x)*(i-x)*inv;
                if(f>0.f) blend(i,j,rgb,alpha*f*f);
            }
        }
    }
    void point(float x,float y,Color rgb,float alpha=1.f) const {
        int ix=int(std::floor(x)), iy=int(std::floor(y));
        float dx=x-ix,dy=y-iy;
        blend(ix,iy,rgb,(1.f-dx)*(1.f-dy)*alpha);
        blend(ix+1,iy,rgb,dx*(1.f-dy)*alpha);
        blend(ix,iy+1,rgb,(1.f-dx)*dy*alpha);
        blend(ix+1,iy+1,rgb,dx*dy*alpha);
    }
};
using Smooth=SmoothSurface<SW,SH>;
void auroraBase(Smooth);
void auroraFrame(Smooth,double,int);
void eclipseBase(Smooth);
void eclipseFrame(Smooth,double,int);
void silkBase(Smooth);
void silkFrame(Smooth,double,int);
void koiBase(Smooth);
void koiFrame(Smooth,double,int);
} // namespace drift
