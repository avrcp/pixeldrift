#pragma once
#include <initializer_list>
#include "canvas.h"
#include "pet_art.h"

namespace drift {
namespace moonvale {
inline constexpr int centerX = 248;
inline constexpr int centerY = 263;

struct Light { Color jade, lily; };
inline constexpr Light lights[]{
    {0x79dbbb, 0xffdfa2},
    {0xffa175, 0xffebac},
    {0xbe97ff, 0xd8e4ff}
};

// Unit points on an ellipse at 22.5-degree intervals, scaled by 256.
inline constexpr int rim[][2]{
    {256,0}, {237,98}, {181,181}, {98,237}, {0,256}, {-98,237}, {-181,181}, {-237,98},
    {-256,0}, {-237,-98}, {-181,-181}, {-98,-237}, {0,-256}, {98,-237}, {181,-181}, {237,-98}
};
inline void ring(Canvas c,int cy,int rx,int ry,Color color,float brightness) {
    for(int i=0;i<16;++i) {
        const int j=(i+1)%16;
        const int x=centerX+rim[i][0]*rx/256, y=cy+rim[i][1]*ry/256;
        const int end=centerX+rim[j][0]*rx/256, ey=cy+rim[j][1]*ry/256;
        const int n=std::abs(end-x);
        if(n>1) {
            const int dx=end>x?1:-1;
            for(int k=0;k<n;++k)
                c.blend(x+dx*k,y+(ey-y)*k/n,color,brightness);
        } else {
            for(int z=std::min(y,ey);z<=std::max(y,ey);++z) c.blend(x,z,color,brightness);
        }
    }
}

inline void lotus(Canvas c,int x,int y,Color light,float glow) {
    c.rect(x-7,y+1,13,2,0x203a48);
    c.line(x-6,y+1,x+6,y+1,0x52716a);
    c.line(x+3,y+1,x+7,y-1,0x4f836f);
    c.blend(x-3,y+4,light,glow*.35f);
    c.line(x-5,y-1,x,y+1,0x497e71);
    c.line(x+5,y-1,x,y+1,0x497e71);
    c.line(x-3,y-3,x,y,0xa46c7c);
    c.line(x+3,y-3,x,y,0xa46c7c);
    c.line(x-2,y-2,x+2,y-2,0xda9e9c);
    c.line(x,y-5,x,y,0xf2bcaf);
    c.blend(x,y-3,light,glow);
    c.blend(x,y-4,light,glow*.6f);
    c.blend(x,y+6,light,glow*.3f);
    c.blend(x+2,y+8,light,glow*.18f);
}

inline void stage(Canvas c,const PetPose& p) {
    const auto& light=lights[std::clamp(p.theme,0,2)];
    // Draw the water underneath the stone dais, leaving the figure and keys clear.
    c.rect(centerX-60,centerY+16,120,1,0x39636a);
    c.rect(centerX-46,centerY+19,92,1,0x294e5f);
    c.rect(centerX-34,centerY+22,68,1,0x2a5560);
    if(!p.quiet) {
        const float age=p.bloomAge;
        if(age>=0 && age<.95f) {
            const float u=age/.95f;
            ring(c,centerY+5,66+int(u*68),13+int(u*8),light.jade,.74f*(1-u));
            ring(c,centerY+5,61+int(u*55),11+int(u*7),light.lily,.46f*(1-u));
        }
        const float click=p.echoes[6];
        if(click>=0 && click<.46f) {
            const float u=click/.46f;
            // A tap sends a short wave out from the right half of the dais.
            for(int i=0;i<5;++i) {
                int x=centerX+72+int(32*u)+2*i, y=centerY+6+i/2;
                c.blend(x,y,light.lily,(1-u)*(.65f-.08f*i));
                c.blend(x-4,y+2,light.jade,.43f*(1-u));
            }
        }
    }
    c.rect(centerX-53,centerY+12,106,3,0x162f3c);
    c.rect(centerX-63,centerY+8,126,4,0x244451);
    c.rect(centerX-68,centerY+2,136,7,0x365b65);
    c.rect(centerX-64,centerY-4,128,7,0x456b6c);
    c.rect(centerX-56,centerY-8,112,5,0x41646a);
    c.rect(centerX-49,centerY-9,98,1,0x68827d);
    c.rect(centerX-56,centerY+9,112,1,0x547471);
    c.rect(centerX-48,centerY+12,96,1,0x365561);
    c.line(centerX-67,centerY+3,centerX-60,centerY+7,0x759084);
    c.line(centerX+67,centerY+3,centerX+60,centerY+7,0x759084);
    c.line(centerX-59,centerY+7,centerX+59,centerY+7,0x759084);

    float glow=0, left=0, right=0;
    if(!p.quiet) {
        const float bloom=p.bloomAge>=0 ? std::clamp(1-p.bloomAge/.95f,0.f,1.f) : 0.f;
        glow=std::max(p.aura,bloom);
        for(int k=0;k<6;++k) if(p.echoes[k]>=0)
            (k<3?left:right)=std::max(k<3?left:right,1-p.echoes[k]/.46f);
    }
    const float grain=.11f+.07f*std::sin(p.time*2.4f);
    const float rhythm=p.quiet?0.f:p.rhythm;
    for(int side:{-1,1}) {
        const float tap=side<0?left:right;
        const float strength=std::max(glow,tap);
        lotus(c,centerX+side*78,centerY+3,light.lily,grain+strength*.78f);
        for(int i=0;i<3;++i) {
            const int x=centerX+side*(11+i*18), y=centerY+10;
            const float fade=std::max(glow,std::clamp(3*rhythm-i,0.f,1.f)*.83f);
            c.blend(x,y,light.lily,.18f+.75f*fade);
            c.blend(x-1,y,light.jade,.13f+.46f*std::max(fade,tap));
            c.blend(x+1,y,light.jade,.13f+.46f*std::max(fade,tap));
            c.blend(x,y-1,light.jade,.13f+.46f*std::max(fade,tap));
            c.blend(x,y+1,light.jade,.13f+.46f*std::max(fade,tap));
        }
        if(!p.quiet && p.bloomAge>=0) {
            // A few bright petals follow the outgoing wave above the water.
            for(int i=0;i<4;++i) {
                const float u=std::clamp((p.bloomAge-.045f*i)/.72f,0.f,1.f);
                const float fade=4*u*(1-u);
                if(fade<=0.f) continue;
                const int x=centerX+side*(68+int(u*(33+i*5)));
                const int y=centerY+2-int((20+4*i)*fade);
                const Color tip=i%2?light.lily:light.jade;
                c.blend(x,y,tip,fade*.92f);
                c.blend(x-side,y+1,tip,fade*.56f);
                c.blend(x+side,y-1,0xffc0b3,fade*.72f);
                c.blend(x-side*3,centerY+16+i,tip,fade*.26f);
            }
        }
        if(strength>.02f) {
            c.blend(centerX+side*75,centerY+15,light.jade,strength*.48f);
            c.blend(centerX+side*80,centerY+19,light.jade,strength*.32f);
            c.blend(centerX+side*64,centerY+21,light.lily,strength*.31f);
        }
    }
}
} // namespace moonvale
} // namespace drift
