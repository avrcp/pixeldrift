#include "smooth.h"
#include <array>

namespace drift {
namespace {
constexpr double turn=6.283185307179586;
float sine(double x){return float(std::sin(x));}
float sat(float v){return std::clamp(v,0.f,1.f);}
float square(float v){return v*v;}
float phase(double seconds,double rate) { return float(std::remainder(seconds*rate,turn)); }

// A folded web of filaments: the two projected edges cross as the cloth
// twists. Their separation determines the local distance between threads.
struct Fold { float a,b,braid,light; };
struct Curve {
    float phase1,phase2,phase3;
    bool high;
    Fold sample(float x) const {
        float p=x/SW;
        if(high) {
            float a=236+99*sine(6.12*p+phase1)+40*sine(12.6*p+phase2+.8)-56*p;
            float b=255-72*sine(6.55*p+phase3)+68*sine(7.8*p+phase2+1.7)-54*p;
            return {a,b,26*sine(9.6*p+phase2),.62f+.38f*sine(8.68*p+phase1+2.)};
        }
        float a=338+83*sine(7.7*p+phase1+1.9)-91*p;
        float b=353+97*sine(7.3*p-phase3+1.12)+22*sine(13.4*p+phase2-.7)-132*p;
        return {a,b,29*sine(10.9*p-phase2),.62f+.38f*sine(8.3*p+phase3+3.7)};
    }
};
float strand(Fold f,float t) {
    return f.a+(f.b-f.a)*t+4.f*t*(1.f-t)*f.braid;
}
// The ribbon uses pre-bounded 0..256 weights in its inner loops.
inline Color combine(Color a,Color b,int amount){
    unsigned k=unsigned(amount);
    Color rb=(a&0xff00ffu)*(256-k)+(b&0xff00ffu)*k;
    Color g=(a&0xff00u)*(256-k)+(b&0xff00u)*k;
    return ((rb&0xff00ff00u)|(g&0x00ff0000u))>>8;
}
inline void filament(Color* column,float y,Color col,float light){
    if(y<0 || y>=SH-1) return;
    int j=int(y);
    float u=(y-j)*light;
    Color* p=column+j*SW;
    *p=combine(*p,col,int(light-u+.5f));
    p[SW]=combine(p[SW],col,int(u+.5f));
}
inline void bloom(Color* column,int y,Color shade,float strength) {
    static constexpr auto profile=[]{
        std::array<float,41> a{};
        for(int j=0;j<=40;++j) {
            float f=1.f-j*.025f;
            a[j]=256.f*f*f*f;
        }
        return a;
    }();
    if(unsigned(y)<SH) column[y*SW]=combine(column[y*SW],shade,int(256*strength+.5f));
    for(int j=1;j<40;++j) {
        int weight=int(profile[j]*strength+.5f);
        if(!weight) break;
        if(unsigned(y-j)<SH) column[(y-j)*SW]=combine(column[(y-j)*SW],shade,weight);
        if(unsigned(y+j)<SH) column[(y+j)*SW]=combine(column[(y+j)*SW],shade,weight);
    }
}

void ribbon(Smooth c,const Curve& curve,int density) {
    constexpr int Max=116;
    const int n=std::min(Max,26+density/2);
    struct Thread { float t,bend,opacity; int tint; };
    Thread threads[Max]{};
    for(int i=0;i<n;++i) {
        float t=float(i)/(n-1);
        float luminosity=.14f+.29f*square(sine(t*11.2+curve.phase2));
        if(i==0 || i==n-1) luminosity=.84f;
        t=t*t*(3-2*t);
        threads[i]={t,4.f*t*(1.f-t),luminosity*256.f,int(t*256+.5f)};
    }
    for(int x=0;x<SW;++x) {
        Fold f=curve.sample(float(x));
        float u=float(x)/SW;
        float colorShift=sat(.48f+.54f*sine(5.5*u+curve.phase3-1.8));
        Color edge=curve.high?mix(0xff704f,0xffb2ac,colorShift):mix(0x683af8,0x23e2ef,colorShift);
        Color inner=curve.high?mix(0x9b217f,0xcf55e1,u):mix(0x16a0e4,0x6242f2,u);
        Color core=mix(edge,0xfff7ed,.62f);
        float strength=.36f+.6f*f.light;
        // Soft light blooms only close to the boundaries. No full-screen blur.
        Color* column=c.pixels+x;
        bloom(column,int(f.a),edge,strength*.53f);
        bloom(column,int(f.b),inner,.27f);
        float spacing=std::abs(f.b-f.a);
        float fade=.63f+f.light*.65f;
        float fromFold=spacing<14.f?fade*(.32f+.04f*spacing):fade;
        for(int i=n-1;i>=0;--i) {
            auto& t=threads[i];
            float y=f.a+(f.b-f.a)*t.t+f.braid*t.bend;
            float emission=std::min(256.f,t.opacity*(i>2?fromFold:fade));
            Color shade=i<2?core:combine(edge,inner,t.tint);
            filament(column,y,shade,emission);
        }
    }
}
} // namespace

void silkBase(Smooth c) {
    Rng r{38914253};
    for(int j=0;j<SH;++j) for(int i=0;i<SW;++i) {
        float x=float(i)/SW,y=float(j)/SH;
        float a=sat(1.f-square((x-.39f)/.66f)-square((y-.46f)/.53f));
        float b=sat(1.f-square((x-.8f)/.67f)-square((y-.72f)/.49f));
        Color col=mix(0x070717,0x411338,a*a);
        col=mix(col,0x142362,b*b);
        c.dot(i,j,mix(col,0x6e726a,.014f*r.unit()));
    }
}
void silkFrame(Smooth c,double seconds,int density) {
    Curve silk{phase(seconds,.24),phase(seconds,-.152),phase(seconds,.124),true};
    Curve blue{phase(seconds,.146),phase(seconds,.21),phase(seconds,-.165),false};
    ribbon(c,blue,density);
    ribbon(c,silk,density);
    Rng dust{0x572f43a1u};
    for(int i=0;i<density*2;++i) {
        float u=dust.unit(),v=dust.unit();
        float x=float(std::fmod(u*(SW+80)+seconds*(8.+v*23),double(SW+80)))-40.f;
        float y=strand((i&1?silk:blue).sample(x),dust.unit());
        y+=(dust.unit()-.5f)*(22.f+v*157.f)+9*sine(seconds*.55+u*turn);
        float light=.32f+.32f*sine(seconds*(.3+u)+double(i)*8.72);
        Color color=(i&1)?0xffddad:0x9fecff;
        if(i%6==0) c.glow(x,y,4.2f,color,.26f*light);
        c.point(x,y,color,light);
    }
}
} // namespace drift
