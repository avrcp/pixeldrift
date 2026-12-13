#include "smooth.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace drift {
namespace {
constexpr double tau=6.283185307179586;
constexpr double hold=7.;
constexpr int center=499, baseline=232;
constexpr int count=13;

constexpr unsigned char upper[26][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
 {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,17,21,27,17},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}
};
constexpr unsigned char digits[10][7]={
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
 {14,17,17,15,1,1,14}
};
unsigned glyphRow(char32_t ch,int y) {
    if(ch>=U'A' && ch<=U'Z') return upper[ch-U'A'][y];
    if(ch>=U'0' && ch<=U'9') return digits[ch-U'0'][y];
    switch(ch) {
    case U'x': { constexpr unsigned m[]{0,0,17,10,4,10,17};return m[y]; }
    case U'y': { constexpr unsigned m[]{0,0,17,17,15,1,14};return m[y]; }
    case U't': { constexpr unsigned m[]{0,8,30,8,8,9,6};return m[y]; }
    case U'f': { constexpr unsigned m[]{6,8,30,8,8,8,8};return m[y]; }
    case U'e': { constexpr unsigned m[]{0,0,14,17,31,16,14};return m[y]; }
    case U'j': { constexpr unsigned m[]{2,0,6,2,2,18,12};return m[y]; }
    case U'd': { constexpr unsigned m[]{1,1,15,17,17,17,15};return m[y]; }
    case U's': { constexpr unsigned m[]{0,0,15,16,14,1,30};return m[y]; }
    case U'z': { constexpr unsigned m[]{0,0,31,2,4,8,31};return m[y]; }
    case U'n': { constexpr unsigned m[]{0,0,22,25,17,17,17};return m[y]; }
    case U'i': { constexpr unsigned m[]{4,0,12,4,4,4,14};return m[y]; }
    case U'c': { constexpr unsigned m[]{0,0,14,17,16,17,14};return m[y]; }
    case U'o': { constexpr unsigned m[]{0,0,14,17,17,17,14};return m[y]; }
    case U'l': { constexpr unsigned m[]{12,4,4,4,4,4,14};return m[y]; }
    case U'g': { constexpr unsigned m[]{0,0,15,17,15,1,14};return m[y]; }
    case U'a': { constexpr unsigned m[]{0,0,14,1,15,17,15};return m[y]; }
    case U'm': { constexpr unsigned m[]{0,0,26,21,21,17,17};return m[y]; }
    case U'u': { constexpr unsigned m[]{0,0,17,17,17,19,13};return m[y]; }
    case U'p': { constexpr unsigned m[]{0,0,30,17,30,16,16};return m[y]; }
    case U'k': { constexpr unsigned m[]{16,16,18,20,24,20,18};return m[y]; }
    case U'ẋ': { constexpr unsigned m[]{4,0,17,10,4,10,17};return m[y]; }
    case U'ω': { constexpr unsigned m[]{0,0,17,17,21,21,10};return m[y]; }
    case U'ζ': { constexpr unsigned m[]{14,8,4,8,16,14,2};return m[y]; }
    case U'φ': { constexpr unsigned m[]{4,14,21,21,14,4,4};return m[y]; }
    case U'|': return 4;
    case U'θ': { constexpr unsigned m[]{14,17,17,31,17,17,14};return m[y]; }
    case U'π': { constexpr unsigned m[]{0,0,31,10,10,10,19};return m[y]; }
    case U'∫': { constexpr unsigned m[]{3,4,4,4,4,4,24};return m[y]; }
    case U'∑': { constexpr unsigned m[]{31,17,8,4,8,17,31};return m[y]; }
    case U'∞': { constexpr unsigned m[]{0,0,10,21,21,10,0};return m[y]; }
    case U'′': return y==0?4u:y==1?8u:0u;
    case U'−': return y==3?31u:0u;
    case U'+': return y==3?31u:y==1||y==2||y==4||y==5?4u:0u;
    case U'=': return y==2||y==4?31u:0u;
    case U'/': { constexpr unsigned m[]{1,2,2,4,8,8,16};return m[y]; }
    case U'(': return y==0||y==6?2u:y==1||y==5?4u:8u;
    case U')': return y==0||y==6?8u:y==1||y==5?4u:2u;
    case U'[': return y==0||y==6?14u:8u;
    case U']': return y==0||y==6?14u:2u;
    case U'>': { constexpr unsigned m[]{16,8,4,2,4,8,16};return m[y]; }
    default: return 0;
    }
}
struct Cell { int x=0,y=0,size=0; };
struct Formula {
    std::array<Cell,1130> dots{};
    std::size_t used=0;
    Color hue=0;
    void add(int x,int y,int size) {
        if(used<dots.size()) dots[used++]={x,y,size};
    }
    int text(int x,int y,std::u32string_view text,int scale=3) {
        for(auto ch:text) {
            for(int row=0;row<7;++row) for(int col=0;col<5;++col)
                if(glyphRow(ch,row)&(1u<<(4-col))) add(x+col*scale,y+row*scale,scale);
            x+=6*scale;
        }
        return x;
    }
    void bracket(int x,int y,int height,bool right) {
        for(int j=0;j<height;j+=3) add(x,y+j,3);
        for(int k=1;k<=2;++k) {
            const int offset=(right?-3:3)*k;
            add(x+offset,y,3);add(x+offset,y+height-3,3);
        }
    }
};
std::array<Formula,count> createFormulas() {
    std::array<Formula,count> f{};
    f[0].hue=0x72ece9;
    f[1].hue=0x9bb6ff;
    f[2].hue=0xd8a5ff;
    for(int i=0;i<3;++i) {
        int x=315,y=baseline;
        auto& m=f[i];
        x=m.text(x,y,i==0?U"X(f) = ":i==1?U"X(s) = ":U"X(z) = ",4);
        m.text(x+1,y-19,U"∞",2);
        m.text(i==2?x-22:x-3,y+32,i==2?U"n=−∞":U"−∞",2);
        x=m.text(x,y,i==2?U"∑":U"∫",4)+13;
        x=m.text(x,y,i==2?U"x[n]z":U"x(t)e",4);
        x=m.text(x-2,y-13,i==0?U"−j2πft":i==1?U"−st":U"−n",2);
        if(i!=2) m.text(x+8,y,U"dt",4);
    }
    auto& rot=f[3];rot.hue=0xffcf91;
    for(int x:{305,371,453,641,665,705}) rot.bracket(x,204,90,x==371||x==641||x==705);
    rot.text(322,216,U"x′",4);rot.text(322,256,U"y′",4);rot.text(397,233,U"=",5);
    rot.text(467,216,U"cosθ",3);rot.text(547,216,U"−sinθ",3);
    rot.text(467,256,U"sinθ",3);rot.text(565,256,U"cosθ",3);
    rot.text(676,216,U"x",4);rot.text(676,256,U"y",4);

    auto& capacity=f[4];capacity.hue=0x9af7b8;
    int x=299; x=capacity.text(x,baseline,U"C = B log",4);
    x=capacity.text(x-1,baseline+17,U"2",2);
    capacity.text(x+2,baseline,U"(1+S/N)",4);
    auto& sampling=f[5];sampling.hue=0xf7d395;
    x=365;x=sampling.text(x,baseline,U"f",5);
    x=sampling.text(x-2,baseline+23,U"s",3);
    x=sampling.text(x+17,baseline,U"> 2f",5);
    sampling.text(x-2,baseline+23,U"max",3);
    // Negative-feedback loop, ideal parallel PID, and normalized second order.
    auto& feedback=f[6];feedback.hue=0x78e8df;
    feedback.text(309,baseline,U"T(s) =",5);
    feedback.text(548,197,U"L(s)",4);
    for(int xx=500;xx<692;xx+=3) feedback.add(xx,245,3);
    feedback.text(500,266,U"1 + L(s)",4);

    auto& pid=f[7];pid.hue=0xffc98f;
    x=259; x=pid.text(x,baseline,U"C(s) = K",4);
    x=pid.text(x-2,baseline+19,U"p",2)+8;
    x=pid.text(x,baseline,U"+ K",4);
    x=pid.text(x-2,baseline+19,U"i",2)+3;
    x=pid.text(x,baseline,U"/s + K",4);
    x=pid.text(x-2,baseline+19,U"d",2)+3;
    pid.text(x,baseline,U"s",4);

    auto& second=f[8];second.hue=0x96c5ff;
    second.text(273,baseline,U"G(s) =",5);
    x=598;x=second.text(x,195,U"ω",5);
    second.text(x-2,214,U"n",2);second.text(x,187,U"2",2);
    for(int xx=462;xx<778;xx+=3) second.add(xx,245,3);
    x=466;x=second.text(x,268,U"s",4);
    x=second.text(x-1,258,U"2",2)+3;
    x=second.text(x,268,U"+ 2ζω",4);
    x=second.text(x-3,288,U"n",2)+3;
    x=second.text(x,268,U"s + ω",4);
    second.text(x-3,288,U"n",2);second.text(x,258,U"2",2);

    auto& states=f[9];states.hue=0xa1efba;
    states.text(334,190,U"ẋ = Ax + Bu",5);
    states.text(334,264,U"y = Cx + Du",5);

    auto& response=f[10];response.hue=0xc3abff;
    x=280;x=response.text(x,baseline,U"G(jω) = |G(jω)|e",4);
    response.text(x-3,baseline-15,U"jφ(ω)",2);

    auto& sampled=f[11];sampled.hue=0x88cfec;
    sampled.text(265,baseline,U"x[k+1] = Ax[k] + Bu[k]",4);

    auto& related=f[12];related.hue=0xf4da9b;
    x=389;x=related.text(x,baseline,U"z = e",6);
    related.text(x-3,baseline-16,U"sT",3);
    return f;
}
unsigned hash(unsigned x) {
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
}
double phase(double t,double period) {
    if(!std::isfinite(t)) return 0.;
    const double x=std::fmod(t,period);
    return x<0 ? x+period : x;
}
float ease(float x) {x=std::clamp(x,0.f,1.f);return x*x*(3.f-2.f*x);}
void block(Smooth c,int x,int y,int n,Color rgb,float a) {
    for(int v=0;v<n;++v) for(int u=0;u<n;++u) c.blend(x+u,y+v,rgb,a);
}
// Two fine beams gather and bend past the formula without touching the background.
void transitFilaments(Smooth c,double local,bool exiting,Color hue,int index) {
    const float t=std::clamp(float(exiting?(local-(hold-1.28))/1.28:local/1.24),0.f,1.f);
    const float envelope=float(std::sin(tau*.5*t));
    if(envelope<.035f) return;
    const float speed=ease(t);
    for(int lane=0;lane<3;++lane) {
        const int span=28+lane*14;
        const int pivot=(exiting ? 442+int(301*speed) : 211+int(477*speed))+lane*19;
        const int axis=lane==0?177 : lane==1?322 : 160;
        const int skew=lane==1?-1:1;
        const Color tip=mix(hue,lane==1?0x83affe:0xc7f8ff,.43f);
        for(int j=0;j<span;++j) {
            const float u=float(j)/span;
            const int x=pivot-span+j;
            if(x<203 || x>784) continue;
            const int y=axis+skew*int((1.f-u)*(1.f-u)*(15+lane*8))+int(3.f*envelope);
            const float intensity=envelope*u*u*(lane==2?.17f:.35f);
            if(lane==2 && (j+index)%7>2) continue;
            c.blend(x,y,tip,intensity);
            if((j+index)%7==0) c.blend(x,y+skew,0x785ec3,intensity*.68f);
        }
    }
}
} // namespace

void signalsBase(Smooth c) {
    for(int y=0;y<SH;++y) for(int x=0;x<SW;++x) {
        const float ax=(x-center)/515.f,ay=(y-248)/286.f;
        const float light=std::max(0.f,1.f-ax*ax-ay*ay);
        c.dot(x,y,mix(0x060d19,0x15233b,light*light));
    }
    for(unsigned i=0;i<400;++i) {
        const auto v=hash(i+1533);
        const int x=68+int(v%720),y=11+int((v>>12)%480);
        if(x<255 && i%4!=0) continue;
        c.blend(x,y,0x7e9cc0,i%7==0?.32f:.14f);
    }
    // Two quiet streams of angled pixels frame the formula, not a card.
    for(int lane=0;lane<7;++lane) for(int i=0;i<100;++i) {
        const auto v=hash(unsigned(lane*100+i)+829);
        if(v%5u>2u) continue;
        const int x=221+i*6;
        const double sweep=std::sin(i*.036+lane*.13);
        const int y=(lane<3 ? 355+lane*15 : 103-(lane-3)*13)+int(23*sweep);
        const auto a=.14f+.10f*float((v>>12)&15u)/15.f;
        c.blend(x,y,lane%2 ? 0x5969a0 : 0x377e93,a);
        if(i%4==0)c.blend(x+1,y+1,0x416b99,a);
    }
}
void signalsFrame(Smooth c,double time,int density) {
    static const auto formulas=createFormulas();
    const double at=phase(time+1.15,hold*count);
    const int index=int(at/hold);
    const double local=at-hold*index;
    const auto& m=formulas[std::size_t(index)];
    const bool exiting=local>hold-1.28;
    const float dustTone=exiting ? ease(float((hold-local)/1.28)) : ease(float(local/1.24));
    const float gleam=std::clamp(float((local-1.28)/4.26),0.f,1.f);
    const float intensity=.86f+.049f*float(std::sin(tau*phase(time,5.4)/5.4));
    const Color core=mix(m.hue,0xe6f2ff,.34f);
    const Color refract=mix(m.hue,0x62d6ff,.54f);
    const Color prism=mix(m.hue,0x9c82e9,.66f);
    transitFilaments(c,local,exiting,m.hue,index);
    for(std::size_t i=0;i<m.used;++i) {
        const auto& d=m.dots[i]; const auto n=hash(unsigned(i)+unsigned(index)*173u);
        const float column=std::clamp((d.x-265)/485.f,0.f,1.f);
        const float delay=.26f*column+.075f*float((n>>17)&7u)/7.f;
        const float linear=exiting ? float((hold-local)-delay)/.92f : float(local-delay)/.92f;
        if(linear<=0.f) continue;
        const float assembled=ease(linear);
        const float away=1.f-assembled;
        const float spread=float(n%19u);
        const float dx=exiting ? 69.f+spread : -54.f-spread;
        const float dy=exiting ? -33.f : 36.f;
        const float bend=float(int((n>>8)%19u)-9)*1.35f+(exiting?-18.f:16.f);
        // A shared curve creates a directional pass instead of radial scatter.
        // Seeded lane offsets keep it organic without moving settled letters.
        const auto xAt=[&](float v){return d.x+int(dx*v+9.f*v*(1.f-v));};
        const auto yAt=[&](float v){return d.y+int(dy*v+bend*4.f*v*(1.f-v));};
        const int x=xAt(away),y=yAt(away);
        const int k=std::max(1,int(.5f+assembled*d.size));
        const float beam=std::max(0.f,1.f-std::abs(column-gleam*1.3f+.15f)*8.f);
        const float alpha=intensity*assembled*(.85f+.15f*float((n>>19)&15u)/15.f);
        if((n&3u)==0u && away>.055f && away<.94f) {
            // A thin cold tip and shifted violet shadow mark depth in motion.
            const float travel=exiting ? -.22f : .22f;
            const float tailLight=alpha*away*.63f;
            for(int sample=1;sample<=4;++sample) {
                const float tail=std::clamp(away+travel*(sample*.25f),0.f,1.f);
                const int tx=xAt(tail),ty=yAt(tail);
                const float weight=1.f-sample*.18f;
                const Color tone=sample<3?refract:prism;
                c.blend(tx,ty,tone,tailLight*weight);
                if(sample==2 && (n&15u)==0u) c.blend(tx+1,ty+1,prism,tailLight*.55f);
            }
            if(k==1)c.blend(x+1,y,refract,alpha*.59f);
        }
        block(c,x+1,y+2,k,prism,alpha*.22f);
        block(c,x,y,k,core,alpha);
        if(k>=3) {
            // Fixed bevels and a small moving highlight; never move settled glyphs.
            c.blend(x,y,refract,alpha*.25f);
            c.blend(x+k-1,y+k-1,0x6a8cac,alpha*.18f);
            if(beam>.14f && n%4u==0u) {
                c.blend(x+1,y,0xf3f8ff,alpha*beam*.63f);
                c.blend(x+2,y,0xf3f8ff,alpha*beam*.31f);
            }
        }
    }
    const int dust=std::clamp(density,25,175)/4;
    for(int i=0;i<dust;++i) {
        const auto n=hash(unsigned(i)+1931u);
        const double p=phase(time*.095+double(n&1023u)/1024.,1.);
        const float a=.28f*float(std::sin(tau*.5*p));
        const int x=238+int(p*520),y=94+int((n>>10)%308u)+int(9*std::sin(p*tau+double(i)));
        if(y<179||y>318) c.blend(x,y,mix(0x7493c0,m.hue,dustTone*.25f),a);
    }
}
} // namespace drift
