#include "sword_pose.h"
#include "canvas.h"
#include "art.h"
#include <initializer_list>

namespace drift {
namespace {
using C=unsigned;
constexpr C navy=0x142339,deep=0x0c182c,cream=0xfff7cd,gold=0xe9b055,bronze=0x96502a,ice=0xf4feff;
constexpr float tau=6.2831853f;
struct Gem { C bright,mid,dark,light,cord; };
constexpr Gem gems[][2]{
    {{0xa2fff1,0x1ed6c8,0x075a70,0x66ffdf,0xf45a46},
     {0xe0f6ff,0x72aeff,0x384398,0x9fcfff,0x7875f5}},
    {{0xfff9af,0xffbc32,0xaa451d,0xffdc4b,0x1cc6c4},
     {0xffd8ab,0xff6750,0x9e2044,0xff9160,0xe13240}},
    {{0xf5e7ff,0xc38aff,0x563590,0xe091ff,0x9352ed},
     {0xffffff,0xaff2ff,0x41688e,0xdcfcff,0x47c4cc}}
};
struct V { float x,y; };
struct Path {
    V pts[224];
    int n=1;
    Path(float x,float y) { pts[0]={x,y}; }
    Path(std::initializer_list<V> list) {
        n=0; for(auto v:list) pts[n++]=v;
    }
    Path& l(float x,float y) {pts[n++]={x,y};return *this;}
    Path& c(float ax,float ay,float bx,float by,float x,float y) {
        V a=pts[n-1];
        for(int i=1;i<=9;++i){
            float t=i/9.f,u=1-t,f=u*u*u,g=3*t*u*u,h=3*t*t*u,k=t*t*t;
            l(a.x*f+ax*g+bx*h+x*k,a.y*f+ay*g+by*h+y*k);
        }
        return *this;
    }
};
// Native scanline painter. The same local geometry can be mirrored and rotated.
// Every translucent pixel stays premultiplied, including the soft light fringe.
struct Paint {
    C* dst;
    int w,h;
    float s;
    float ox=0,oy=0,xx=1,xy=0,yx=0,yy=1;
    void basis(float x=0,float y=0,float a=1,float b=0,float c=0,float d=1){
        ox=x;oy=y;xx=a;xy=b;yx=c;yy=d;
    }
    V map(V v) const {return {(ox+v.x*xx+v.y*yx)*s,(oy+v.x*xy+v.y*yy)*s};}
    static void blend(C& dstColor,C src,unsigned a){
        unsigned b=256-a;
        unsigned rb=((dstColor&0xff00ff)*b+(src&0xff00ff)*a)&0xff00ff00;
        unsigned ag=(((dstColor>>8)&0xff00ff)*b+(((src>>8)&0xff)|0xff0000)*a)&0xff00ff00;
        dstColor=(rb>>8)|ag;
    }
    void span(int y,float a,float b,C color,int alpha){
        int x0=std::max(0,int(a+.5f)),x1=std::min(w,int(b+.5f));
        if(x1<=x0) return;
        auto row=dst+y*w;
        if(alpha>=256) std::fill(row+x0,row+x1,color|0xff000000);
        else for(int i=x0;i<x1;++i) blend(row[i],color,unsigned(alpha));
    }
    void fill(const Path& path,C top,C bottom=0,int alpha=256){
        if(alpha<=0) return;
        V pts[224];
        float lo=1.e6f,hi=-1.e6f;
        for(int i=0;i<path.n;++i) {
            V a=pts[i]=map(path.pts[i]);
            lo=std::min(lo,a.y);hi=std::max(hi,a.y);
        }
        int y0=std::max(0,int(lo+.5f)),y1=std::min(h,int(hi+.5f));
        if(y1<=y0) return;
        // At most 960 rows for the largest 640x480 overlay.
        float rows[960][12];
        unsigned char count[960];
        std::fill_n(count,y1-y0,static_cast<unsigned char>(0));
        V a=pts[path.n-1];
        for(int i=0;i<path.n;++i) {
            V b=pts[i],p=a,q=b;
            a=b;
            if(p.y>q.y) std::swap(p,q);
            int start=std::max(y0,int(p.y+.5f)),end=std::min(y1,int(q.y+.5f));
            if(start>=end) continue;
            float slope=(q.x-p.x)/(q.y-p.y);
            float x=p.x+(start+.5f-p.y)*slope;
            for(int y=start-y0;y<end-y0;++y,x+=slope) {
                auto& n=count[y];
                if(n>=12) continue;
                auto row=rows[y];
                int k=n++;
                while(k && row[k-1]>x){row[k]=row[k-1];--k;}
                row[k]=x;
            }
        }
        for(int j=0;j<y1-y0;++j){
            C c=bottom?mix(top,bottom,(j+y0+.5f-lo)/(hi-lo)):top;
            for(int i=1;i<count[j];i+=2) span(j+y0,rows[j][i-1],rows[j][i],c,alpha);
        }
    }
    void oval(float x,float y,float rx,float ry,C top,C bottom=0,int alpha=256){
        if(rx<=0 || ry<=0 || alpha<=0) return;
        V a=map({x,y});rx*=s;ry*=s;
        int end=std::min(h,int(a.y+ry+1));
        for(int j=std::max(0,int(a.y-ry));j<end;++j){
            float k=(j+.5f-a.y)/ry;
            if(std::abs(k)>1) continue;
            float d=rx*std::sqrt(1-k*k);
            span(j,a.x-d,a.x+d,bottom?mix(top,bottom,(k+1)*.5f):top,alpha);
        }
    }
    void glow(float x,float y,float rx,float ry,C c,int strength) {
        if(strength<1 || rx<=0 || ry<=0) return;
        V a=map({x,y});rx*=s;ry*=s;
        int x0=std::max(0,int(a.x-rx)),x1=std::min(w,int(a.x+rx)+1);
        int y1=std::min(h,int(a.y+ry)+1);
        for(int j=std::max(0,int(a.y-ry));j<y1;++j){
            float dy=(j+.5f-a.y)/ry,v=1-dy*dy;
            auto row=dst+j*w;
            for(int i=x0;i<x1;++i) {
                float u=(i+.5f-a.x)/rx,k=v-u*u;
                if(k<=0) continue;
                int opacity=int(strength*k*k*k);
                if(opacity>5) blend(row[i],c,unsigned(opacity));
            }
        }
    }
    void line(const Path& path,float r,C ink,int alpha=256){
        if(alpha<=0 || r<=0) return;
        Path band(0,0);band.n=2*path.n;
        for(int i=0;i<path.n;++i) {
            V a=path.pts[std::max(0,i-1)],b=path.pts[std::min(path.n-1,i+1)],q=path.pts[i];
            float x=a.y-b.y,y=b.x-a.x,len=r/std::sqrt(x*x+y*y+.00001f);
            band.pts[i]={q.x+x*len,q.y+y*len};
            band.pts[2*path.n-i-1]={q.x-x*len,q.y-y*len};
        }
        fill(band,ink,0,alpha);
        for(int i:{0,path.n-1}) oval(path.pts[i].x,path.pts[i].y,r,r,ink,0,alpha);
    }
    void shape(const Path& path,C top,C bottom=0,float r=1.1f,C outline=navy){
        line(path,r,outline);
        fill(path,top,bottom);
    }
    void ring(float x,float y,float rx,float ry,float r,C ink,int alpha=256,float a=0,float sweep=tau){
        Path arc(x+rx*std::cos(a),y+ry*std::sin(a));
        int n=std::max(5,int(10*sweep));
        float da=sweep/n,cs=std::cos(da),sn=std::sin(da),u=std::cos(a),v=std::sin(a);
        for(int i=1;i<=n;++i) {
            float x1=u*cs-v*sn; v=u*sn+v*cs;u=x1;
            arc.l(x+rx*u,y+ry*v);
        }
        line(arc,r,ink,alpha);
    }
    void star(float x,float y,float r,C c,int alpha=256){
        fill({{x,y-r},{x+.2f*r,y-.19f*r},{x+r*.76f,y},{x+.2f*r,y+.19f*r},
              {x,y+r},{x-.2f*r,y+.19f*r},{x-r*.76f,y},{x-.2f*r,y-.19f*r}},c,0,alpha);
    }
    void diamond(float x,float y,float rx,float ry,C top,C bottom=0){
        fill({{x,y-ry},{x+rx,y},{x,y+ry},{x-rx,y}},top,bottom);
    }
};

// Inlaid lacquer case. The second row and left mouse button are shared
// anchors with sword_pose.h, including the two-unit key travel.
void desk(Paint& g,const PetPose& p,const SwordPose& l,const SwordPose& r) {
    const auto& a=gems[p.theme][0];const auto& b=gems[p.theme][1];
    auto frame=[](float d,float y) {
        return Path(30-d,173-d+y).l(210+d,173-d+y)
            .c(218+d,173-d+y,221+d,175-d+y,224+d,181-d+y)
            .l(235+d,211+y).c(237+d,218+d+y,235+d,222+d+y,229+d,222+d+y)
            .l(11-d,222+d+y).c(5-d,222+d+y,3-d,218+d+y,5-d,211+y)
            .l(16-d,181-d+y).c(19-d,175-d+y,22-d,173-d+y,30-d,173-d+y);
    };
    g.shape(frame(0,5),0x344461,deep,1.7f);
    g.fill(frame(0,3),0x6b4f3d,0xac723c);
    g.fill(frame(0,1.5f),navy,0x213548);
    g.line(frame(0,0),1.9f,navy);g.line(frame(0,0),.92f,0xf9ce86);
    g.fill(frame(-1,0),0x495770,0x1b2b41);
    g.fill(frame(-3,0),deep,0x192037);
    auto key=[&](float x,float y,float w,float h,float d,C c,C base) {
        g.fill({{x-w+1,y},{x+w-1,y},{x+w,y+1},{x+w+d,y+h-1},
                {x+w+d-1,y+h},{x-w-d+1,y+h},{x-w-d,y+h-1},{x-w,y+1}},c,base);
    };
    for(int j=0;j<4;++j){
        float pitch=16.f+(j-1)*.72f;
        for(int i=0;i<12;++i) {
            int cols=(i==3 && j==3)?6:1;
            float x=120+(i+cols*.5f-6)*pitch;
            float y=178.2f+j*10;
            float w=(cols*pitch-2.1f)*.5f;
            float hit=j==1?(i==l.column?l.impact:i==r.column?r.impact:0.f):0.f;
            C c=mix(a.mid,b.mid,i/11.f);
            bool edge=i==0 || i==11 || cols>1;
            C cap=mix(0x38445a,c,edge?.65f:.22f);
            C mark=edge?cream:mix(ice,c,.50f);
            key(x,y,w,8.7f,.45f,mix(cap,deep,.42f),deep);
            key(x,y+hit*2,w,6.3f,.28f,mix(mix(cap,ice,.23f),cream,hit),mix(cap,c,hit));
            if(cols==1){
                if((i+j)%3) g.line(Path(x-1.6f,y+2.8f+2*hit).l(x+1.6f,y+2.8f+2*hit),.5f,mark);
                else g.diamond(x,y+3+2*hit,1.85f,1.3f,mark);
            } else {
                g.line(Path(x-16,y+3).l(x+16,y+3),.45f,0x9fefe7);
                g.diamond(x,y+3,5,2.5f,cream,gold);
            }
            i+=cols-1;
        }
    }
    g.line(Path(16,223.6f).l(104,223.6f),.7f,a.light);
    g.line(Path(136,223.6f).l(224,223.6f),.7f,b.light);
    g.diamond(120,223,11,4,cream,bronze);g.diamond(120,223,6,2.5f,deep);g.diamond(120,223,3,2,a.bright);
    for(float x:{15.f,225.f}) g.star(x,216,4,cream);
    // A jade mouse with an inset wheel.
    float down=r.column<0?r.impact:0;
    g.oval(278,201,23.5f,28.2f,navy,deep);
    g.oval(278,200,21.8f,26.8f,cream,bronze);
    g.oval(278,199,20.6f,25,0x627591,0x1c3447);
    g.oval(278,196,19,21,mix(b.dark,ice,.39f),mix(b.dark,navy,.58f));
    g.line(Path(261,200).c(269,197,287,197,295,200),1.1f,navy);
    g.line(Path(278,176).l(278,198),.9f,navy);
    if(down>0) g.fill(Path(277,177).c(267,177,258,189,261,199).l(277,197),cream,b.mid,int(down*210));
    g.oval(278,188,3.9f,7.5f,deep);g.oval(278,188,2.2f,5.9f,cream,gold);
    g.diamond(278,210,6,8,gold,bronze);g.diamond(278,210,4.4f,6,navy);g.star(278,210,5,b.bright);
}

void spirit(Paint& g,const PetPose& p,const SwordPose& s,bool right) {
    const auto& j=gems[p.theme][right?1:0];
    float side=right?1.f:-1.f,t=p.time;
    float lift=right?(s.column<0?p.click:p.right):p.left;
    float hit=s.impact;
    float flutter=4*std::sin(t*3+side)+5*lift;
    // Two streamers have a different lag from the suspended ornament.
    float cx=s.x+134*s.dx,cy=s.y+134*s.dy;
    g.basis(cx,cy,side);
    Path ribbon(0,0);
    ribbon.c(22,4,10,26,22+flutter*.32f,37).c(29+flutter*.3f,48,17,62,20,67+flutter)
          .c(12,52,23,54,15,38).c(6,23,16,9,0,0);
    g.line(ribbon,1,navy);g.fill(ribbon,j.cord,mix(j.cord,navy,.45f));
    g.line(Path(1,1).c(19,6,12,27,20,34+flutter*.55f),.85f,mix(j.cord,cream,.6f));
    g.line(Path(0,2).c(13,9,8,22,9,28+flutter),.8f,gold);
    g.diamond(9,29+flutter,3,5,cream,gold);
    g.diamond(9,29+flutter,1.5f,2.5f,j.light);
    g.basis(s.x,s.y,-s.dy,s.dx,s.dx,s.dy);
    // A long luminous edge with faceted, mirrored inlays. Work in the
    // sword's local space so every highlight follows the animated point.
    auto edge=Path(0,0).l(-7,23).l(-8.7f,76).l(-11.8f,87).l(-7,101).l(7,101)
                    .l(11.8f,87).l(8.7f,76).l(7,23).l(0,0);
    int light=int(35+24*lift+24*p.aura);
    g.line(edge,8,j.mid,light/3);g.line(edge,4,j.light,light);g.line(edge,2.1f,navy);
    g.fill(edge,ice,j.bright);
    g.fill({{0,3},{-5,24},{-6.8f,76},{-9,86},{-5,100},{0,100}},j.bright,j.mid);
    g.fill({{0,3},{4.9f,24},{6.5f,76},{9.2f,86},{5,98},{0,100}},j.dark,j.mid);
    g.fill({{0,8},{-1.6f,44},{0,88},{1.5f,44}},ice,j.bright);
    g.line(Path(6.7f,77).l(5.7f,27),.65f,ice);
    g.fill({{-6,98},{-6.9f,86},{0,59},{6.9f,86},{6,98}},navy,j.dark);
    g.fill({{-4.5f,93},{0,73},{4.5f,93},{0,85}},j.mid,j.bright);
    g.diamond(0,78,1.8f,7,cream,gold);
    g.diamond(0,54,1.9f,5,ice,j.light);
    g.diamond(0,42,1.25f,3.5f,ice);
    g.line(Path(0,98).l(0,134),6.5f,navy);
    g.line(Path(0,98).l(0,134),4.7f,bronze);
    g.line(Path(0,98).l(0,134),3.85f,j.dark);
    g.line(Path(-2.3f,101).l(-2.3f,131),.7f,j.mid);
    for(int k=0;k<4;++k) {
        float y=111.f+5*k;
        g.line(Path(-4,y+1).l(4,y-1.7f),.9f,gold);
        g.line(Path(-4,y+1.75f).l(4,y-.95f),.46f,cream);
    }
    g.diamond(0,134,8,9,navy);
    g.diamond(0,134,6.5f,7.4f,cream,bronze);
    g.diamond(0,134,4.1f,4.9f,j.bright,j.dark);
    g.oval(-1.4f,134.7f,1.3f,1.3f,ice);
    // Curved gold wings and a central jade seal.
    for(float d:{-1.f,1.f}){
        Path wing(0,103);
        wing.c(10*d,99,21*d,107,27*d,115).c(28*d,104,22*d,97,15*d,94)
            .l(21*d,93).c(15*d,87,7*d,92,0,98).l(0,103);
        g.shape(wing,cream,bronze,1.4f);
        g.fill(Path(6*d,99).c(16*d,98,23*d,105,25*d,110)
             .c(21*d,98,17*d,97,6*d,96),j.dark,j.mid);
        g.line(Path(7*d,101).c(13*d,100,23*d,107,26*d,113),.75f,cream);
        g.fill({{4*d,94},{13*d,94},{6*d,88},{0,82}},gold,bronze);
    }
    g.diamond(0,99,12,13.6f,navy);g.diamond(0,99,10,12,cream,bronze);
    g.diamond(0,99,7.6f,9.8f,navy);g.diamond(0,99,6,7.6f,j.bright,j.mid);
    g.star(0,99,5.4f,ice);
    float shine=std::fmod(t*.43f+(right?.38f:0.f),1.f);
    g.star(-6,24+51*shine,3+2*std::sin(shine*3.14f),ice);
    g.glow(0,99,18,18,j.mid,60);
    g.glow(0,3,12+hit*4,12+hit*4,j.light,85+int(hit*120));
    g.basis();
    if(hit>.01f) {
        int alpha=int(250*hit);
        g.ring(s.x,s.y,19+(1-hit)*13,6+(1-hit)*6,.8f,j.light,alpha);
        g.glow(s.x,s.y,28,16,j.mid,int(hit*170));
        g.star(s.x,s.y,11*hit,cream);
        for(float d:{-1.f,1.f}) {
            g.line(Path(s.x+8*d,s.y-7).l(s.x+16*d,s.y-15),1.f,j.bright,alpha);
            g.star(s.x+20*d,s.y-7,4*hit,cream);
        }
    }
}

constexpr float center=136.f;
void sanctum(Paint& g,const PetPose& p) {
    const auto& a=gems[p.theme][0];const auto& b=gems[p.theme][1];
    float t=p.time,amp=p.aura,rest=1-.55f*p.sleep;
    float r=50+4*amp;
    g.basis(center,79);
    g.glow(0,3,72,75,a.mid,int(98*rest+100*amp));
    g.oval(0,0,r,r,0x234669,a.dark,72);
    g.ring(0,0,r,r,.8f,0xffdc87,200);
    g.ring(0,0,r-3,r-3,.52f,a.bright,156);
    for(int i=0;i<4;++i){
        float phase=t*.12f+i*tau*.25f;
        g.ring(0,0,r+5,r+5,.84f,cream,185,phase,.97f);
        g.ring(0,0,r+7,r+7,.55f,a.bright,145,phase+.56f,.48f);
        float x=(r+5)*std::cos(phase),y=(r+5)*std::sin(phase);
        g.star(x,y,4.3f,cream);
    }
    for(int i=0;i<32;++i){
        float angle=i*tau/32-t*.16f,dx=std::cos(angle),dy=std::sin(angle);
        float q=r+(i%4==0?4.f:2.f);
        g.line(Path(r*dx,r*dy).l(q*dx,q*dy),.6f,cream,184);
    }
    if(amp>0) {
        g.ring(0,0,r+9+6*amp,r+9+6*amp,1.1f,a.light,int(190*amp));
        g.ring(0,0,r+11+6*amp,r+11+6*amp,.65f,cream,int(205*amp));
    }
    for(int i=0;i<18;++i) {
        float k=std::fmod(i*.618f+t*(.14f+.016f*(i%5)),1.f);
        float x=(i%2==0?-1:1)*(42+20*std::sin(i*2.734f+t*.84f)+amp*6);
        float y=78-k*125;
        float fade=std::sin(k*3.14159f)*rest;
        g.star(x,y,fade*((i%3==0?4.3f:2.3f)+3*amp),i%2==0?a.bright:cream,220);
    }
    g.basis(center,151);
    g.glow(0,0,78,26,b.mid,108);
    g.ring(0,0,62,12,.73f,a.light,198);
    g.ring(0,0,68,15,.6f,cream,136,t*.63f,3.86f);
    g.ring(0,0,54,8,1.f,cream,205);
    for(float d:{-1.f,1.f}) {
        g.basis(center,148,d);
        g.shape(Path(1,5).c(21,6,38,-16,56,-9).c(43,-6,40,10,7,10).l(1,5),
                a.bright,a.dark,1.2f);
        g.fill(Path(10,7).c(25,5,38,-7,49,-8).c(40,-3,34,7,10,7),cream,a.mid);
        g.shape(Path(0,7).c(10,1,22,-12,38,-14).c(34,-3,23,11,0,11).l(0,7),
                ice,b.mid,1.f);
        g.fill(Path(1,9).c(15,4,18,-3,32,-9).c(27,0,21,7,1,9),b.bright,b.dark);
    }
    g.basis();
}
// Interpolate all four premultiplied components together. Keeping alpha in
// the same fixed-point math avoids dark fringes on fine hair and the hem.
inline C lerp4(C a,C b,unsigned f) {
    constexpr unsigned m=0x00ff00ff;
    const unsigned rb=((a&m)*(256-f)+(b&m)*f+0x00800080)>>8;
    const unsigned ag=(((a>>8)&m)*(256-f)+((b>>8)&m)*f+0x00800080)>>8;
    return (rb&m)|((ag&m)<<8);
}
void immortal(Paint& g,const PetPose& p) {
    const auto* src=portrait();
    if(!src) return;
    const float breath=std::sin(p.time*1.76f);
    const float lift=1.52f*breath+2*p.sleep-1.45f*p.aura;
    constexpr float size=148;
    const float left=(center-size/2)*g.s,top=(6.8f+lift)*g.s;
    const float span=size*g.s,step=PortraitSize/span;
    const int x0=std::max(0,int(left)),x1=std::min(g.w,int(left+span+.5f));
    const int y0=std::max(0,int(top)),y1=std::min(g.h,int(top+span+.5f));
    struct Sample { int a,b; unsigned k; };
    auto sample=[step](float v) {
        const float u=std::clamp((v+.5f)*step-.5f,0.f,float(PortraitSize-1));
        const int a=int(u);
        return Sample{a,std::min(a+1,PortraitSize-1),unsigned((u-a)*256)};
    };
    Sample column[1280];
    for(int x=x0;x<x1;++x) column[x]=sample(x-left);
    for(int y=y0;y<y1;++y) {
        const Sample b=sample(y-top);
        auto row=g.dst+g.w*y;
        const auto upper=src+b.a*PortraitSize,lower=src+b.b*PortraitSize;
        for(int x=x0;x<x1;++x) {
            const Sample a=column[x];
            const C v=lerp4(lerp4(upper[a.a],upper[a.b],a.k),lerp4(lower[a.a],lower[a.b],a.k),b.k);
            const unsigned alpha=v>>24;
            if(alpha) row[x]=alpha==255?v:v+lerp4(row[x],0,alpha+1);
        }
    }
    const auto& jade=gems[p.theme][0];
    // A point of qi follows the pointer over the lotus. The portrait stays rigid.
    g.basis(center,109+lift);
    const float pulse=1+.18f*breath+.4f*p.aura;
    g.glow(0,0,17*pulse,15*pulse,jade.light,int(66+33*breath+90*p.aura));
    for(int i=0;i<5;++i) {
        float q=std::fmod(i*.2f+p.time*.54f,1.f),fade=std::sin(q*3.14159f);
        float x=std::sin(5*q+i*3.6f)*(3.f+6*q)+p.gazeX*q*8;
        float y=-2-20*q+p.gazeY*q*5;
        g.star(x,y,(1.6f+.9f*float(i%2))*fade,cream,205);
    }
    g.star(4*p.gazeX,-1+3*p.gazeY,pulse*3.6f,ice,227);
    g.basis();
}
} // namespace
void drawSmoothPet(unsigned* dst,int w,int h,const PetPose& p,unsigned* samples) {
    if(!dst || !samples || w<1 || h<1 || w>640 || h>480) return;
    if(!portrait()) { drawPixelPet(dst,w,h,p); return; }
    std::fill_n(samples,4*w*h,0u);
    Paint g{samples,2*w,2*h,w/160.f};
    auto l=swordPose(p,false),r=swordPose(p,true);
    sanctum(g,p);
    immortal(g,p);
    desk(g,p,l,r);
    spirit(g,p,l,false);
    spirit(g,p,r,true);
    for(int y=0;y<h;++y) {
        auto a=samples+4*w*y,b=a+2*w;
        for(int x=0;x<w;++x,a+=2,b+=2) {
            constexpr unsigned m=0x00ff00ff;
            unsigned lo=(a[0]&m)+(a[1]&m)+(b[0]&m)+(b[1]&m);
            unsigned hi=((a[0]>>8)&m)+((a[1]>>8)&m)+((b[0]>>8)&m)+((b[1]>>8)&m);
            *dst++=((lo>>2)&m)|(((hi>>2)&m)<<8);
        }
    }
}
} // namespace drift
