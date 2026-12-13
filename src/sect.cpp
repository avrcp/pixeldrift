#include "scenes.h"

namespace drift {
namespace {
using Surface=SmoothSurface<SectWidth,SectHeight>;
constexpr float pi=3.14159265f;
float loop(double time,double period) {
    return float(std::fmod(time,period)/period);
}
float ease(float u) { return u*u*(3-2*u); }

// Periodic density field. Only sample small wisps over the valleys; the
// architecture stays sharp. Two layers advect at different speeds.
struct Mist {
    float grid[32][64];
    Mist() {
        Rng rng{0x15980321};
        for(auto& row:grid) for(float& v:row) v=rng.unit();
    }
    float at(float x,float y) const {
        const int a=int(x),b=int(y);
        float u=ease(x-a),v=ease(y-b);
        auto line=[&](int j) {
            const auto& row=grid[j&31];
            float lo=row[a&63];
            return lo+u*(row[(a+1)&63]-lo);
        };
        float p=line(b);
        return p+v*(line(b+1)-p);
    }
};
void wisp(Surface c,double t,float cx,float cy,int rx,int ry,float speed,float weight) {
    static const Mist mist;
    const float drift=64.f*loop(t,64./speed);
    const float drift2=64.f*loop(t,64./(speed*2.7));
    const float bob=2.4f*std::sin(2*pi*loop(t,17.)+cx);
    const float inv=1.f/rx;
    for(int j=-ry;j<=ry;++j){
        const int y=int(cy)+j;
        const float z=(j-bob)/ry,cap=1-z*z;
        if(cap<=0) continue;
        const int run=int(rx*std::sqrt(cap));
        const int l=std::max(0,int(cx)-run),r=std::min(SectWidth,int(cx)+run);
        auto row=c.pixels+y*SectWidth;
        auto sample=[&](int x){
            const float u=x*.021f,v=y*.095f+x*.009f;
            float f=mist.at(64+u-drift,v)*.73f+mist.at(64+u*2.45f-drift2,v*2.9f)*.27f;
            return std::max(0.f,f-.22f);
        };
        float a=sample(l);
        for(int x=l;x<r;x+=4) {
            float b=sample(x+4);
            for(int i=x;i<std::min(x+4,r);++i) {
                const float u=(i-cx)*inv,w=cap-u*u;
                float f=a+(b-a)*((i-x)*.25f);
                row[i]=mix(row[i],0x8badd2,f*weight*w*w);
            }
            a=b;
        }
    }
}

// Four streams in the two falls follow separate curved paths painted into the cliff.
// Individual threads accelerate from the lip and fade into the spray.
void fall(Surface c,double t,float x,float y,float reach,float drop,float width,float phase) {
    Rng rnd{1733u+unsigned(x)};
    for(int lane=0;lane<14;++lane) {
        const float u=rnd.unit()-.5f;
        const float travel=loop(t,2.05+.72*rnd.unit());
        const float offset=travel+rnd.unit()+phase;
        const float brightness=(.15f+.21f*rnd.unit())*(1.f-1.5f*std::abs(u));
        for(int k=0;k<6;++k) {
            float q=offset+k/6.f;
            q-=std::floor(q);
            const float len=4.f+10*q;
            const float fade=std::min(1.f,std::min(7*q,3.f*(1-q)));
            const float alpha=brightness*fade;
            const float dx=reach*(1.f-std::exp(-q*5.f));
            const float px=x-dx+width*u*(.55f+q)+.9f*std::sin(11*q+lane);
            const float py=y+drop*q*q;
            const float slope=-reach*5.f*std::exp(-q*5.f)/(2*drop*q+4);
            for(int n=0;n<int(len);++n) {
                const float r=n/len;
                c.point(px+slope*n,py+n,0xb2dbff,alpha*4*r*(1-r));
            }
        }
    }
}

void crane(Surface c,float x,float y,float s,float phase,float opacity) {
    const float flap=std::sin(phase),curl=std::sin(phase-.74f);
    const float lift=.6f*flap;
    auto mark=[&](float u,float v,Color color,float alpha) {
        c.point(x+u*s,y+(v+lift)*s,color,alpha*opacity);
    };
    // An extended neck, narrow head, trailing legs and two articulated wings.
    for(int side:{-1,1}) {
        for(int i=0;i<21;++i){
            const float a=i*.05f;
            const float u=(side*6-2)*a-2.2f*a*a;
            const float v=-(4.6f*flap*a+3.8f*curl*a*a)+side*2.5f*a;
            float chord=2.4f*(1-a*a)+.4f;
            for(int j=0;j<3;++j)
                mark(u-j*chord*.5f,v+j*.26f,a>.74f?0x6886a6:0xc3daee,side<0?.21f:.31f);
        }
    }
    for(int i=-9;i<=11;++i){
        float v=-.075f*i-.52f*std::sin(i*.4f);
        mark(float(i),v,i>8?0xb29c84:0xb5d1ea,i< -4?.39f:.78f);
        if(std::abs(i)<4) mark(float(i),v+.9f,0xa8bfd4,.78f);
    }
}

void sky(Surface c,double t,int density) {
    Rng rng{314159u};
    for(int i=0;i<80*density/100;++i) {
        int x=rng.range(10,775);
        int y=rng.range(8,std::max(9,228-std::max(0,x-360)/2));
        const float a=2*pi*(loop(t,3.+rng.unit()*7.)+rng.unit());
        float k=.5f+.5f*std::sin(a);
        k=k*k*(.23f+.56f*rng.unit());
        c.point(float(x),float(y),0xbde2ff,k);
        if(i%6==0) c.glow(float(x),float(y),3.1f,0x94bbee,.28f*k);
    }
    // A distant flight only crosses the open sky, disappearing into the pass.
    float path=loop(t+14,56.);
    if(path<.78f) {
        float f=path/.78f;
        float light=.77f*std::min(1.f,std::min(f*9,(1-f)*6));
        for(int i=0;i<3;++i) {
            float x=35+605*f-i*34.f;
            float y=175-98*f+8*std::sin(7*f+i*.32f)+(i==1?13.f:i==2?-8.f:0.f);
            float phase=2*pi*loop(t,2.25+.18*i)+i*1.3f;
            crane(c,x,y,.86f-.09f*i,phase,light);
        }
    }
}

void lamps(Surface c,double t) {
    // Positions in the source painting, converted to the logical canvas once.
    constexpr int lights[][2]={{352,524},{386,538},{414,521},{453,531},{494,526},
        {528,485},{573,485},{611,516},{718,472},{772,470},{884,509},{940,471},
        {1075,470},{1303,463},{1334,471},{1372,411},{1477,294},{1076,407},
        {994,415},{1158,409},{283,443},{853,425},{1084,411},{1189,411}};
    int i=0;
    for(auto& lamp:lights) {
        float x=lamp[0]*(SectWidth/1586.f),y=lamp[1]*(SectHeight/992.f);
        float f=.56f+.24f*std::sin(loop(t,2.3+i*.11)*2*pi+i*2.1f)
                    +.15f*std::sin(loop(t,1.07+i*.038)*2*pi+i);
        bool window=i>=16;
        c.glow(x,y,window?19.f:12.f,0xff9b3e,.16f*f);
        if(!window) {
            c.glow(x,y,4.8f,0xffc775,.44f*f);
            c.point(x,y,0xfff4c7,f);
        }
        ++i;
    }
}
} // namespace

void sectFrame(Color* frame,double seconds,int density) {
    Surface c{frame};
    sky(c,seconds,density);
    lamps(c,seconds);
    fall(c,seconds,680,451,32,194,16,0);
    fall(c,seconds,688,451,30,203,12,.47f);
    fall(c,seconds,702,452,8,171,6,.25f);
    fall(c,seconds,817,445,24,129,14,.53f);
    wisp(c,seconds,162,471,226,43,.149f,.25f);
    wisp(c,seconds,388,520,216,42,.222f,.32f);
    wisp(c,seconds,321,625,388,61,.186f,.32f);
    wisp(c,seconds,650,651,241,40,.353f,.37f);
    wisp(c,seconds,757,566,126,33,.267f,.28f);
    wisp(c,seconds,833,158,182,18,.137f,.17f);
    // Distant fireflies over the terrace. Their population follows density.
    Rng rng{77011u};
    for(int i=0;i<42*density/100;++i){
        float p=loop(seconds+1.28*i,8+7*rng.unit());
        float a=2*pi*p;
        float x=365+851*rng.unit()+21*std::sin(a+i);
        float y=535+212*rng.unit()-41*p+8*std::cos(2*a+i);
        float f=std::sin(pi*p)*(.54f+.4f*std::sin(4*a+i));
        c.glow(x,y,4+rng.unit()*3,0xffab43,.24f*f);
        c.point(x,y,0xffdc91,.94f*f);
    }
}
} // namespace drift
