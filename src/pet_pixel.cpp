#include "pet_art.h"
#include "art.h"
#include "sword_pose.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <cstring>

namespace drift {
namespace {
using Color = unsigned;
constexpr int sw = 160, sh = 120;
constexpr Color goldLight=0xffffde94u, white=0xfffffcebu;
int ir(float v) { return static_cast<int>(std::lround(v)); }
float unit(float v) { return std::clamp(v, 0.0f, 1.0f); }
// Scale premultiplied channels in pairs; 0..256 includes both endpoints.
inline Color scale(Color c,unsigned k) {
    constexpr unsigned mask=0x00ff00ff;
    return ((((c&mask)*k+0x00800080)>>8)&mask) |
           (((((c>>8)&mask)*k+0x00800080)>>8)&mask)<<8;
}
inline Color over(Color dst,Color v) {
    unsigned a=v>>24;
    return a==255?v:!a?dst:v+scale(dst,255-a);
}
struct Palette { Color mint,bright,shade; };
constexpr Palette tones[]{
    {0xff79dbbbu,0xffccffdeu,0xff387777u},
    {0xffffa175u,0xffffebacu,0xff9b5763u},
    {0xffbe97ffu,0xfff1dcffu,0xff635794u}
};
const Palette& palette(const PetPose& p) { return tones[std::clamp(p.theme,0,2)]; }
struct Point { int x, y; };
struct Sprite {
    std::array<Color, sw * sh> a{};
    bool front=false;
    bool inside(int x,int y) const {
        return x>=3 && x<sw-3 && y>=3 && y<sh-3 &&
               !(front && x>=52 && x<=84 && y>=36 && y<=56);
    }
    void dot(int x,int y,Color c) {
        if(inside(x,y)) a[size_t(y*sw+x)]=c;
    }
    void blend(int x,int y,Color c,float amount) {
        if(!inside(x,y) || amount<=0) return;
        Color& d=a[size_t(y*sw+x)];
        unsigned f=unsigned(unit(amount)*256.f+.5f);
        d=over(d,scale(c,f));
    }
    void glow(int cx,int cy,int rx,int ry,Color color,float strength) {
        if(strength<1) return;
        const float ix=1.f/(rx*rx),iy=1.f/(ry*ry);
        for(int y=1-ry;y<ry;++y) {
            float cap=1-y*y*iy;
            for(int x=1-rx;x<rx;++x) {
                float d=cap-x*x*ix;
                if(d>0 && inside(cx+x,cy+y)) {
                    auto& v=a[size_t((cy+y)*sw+cx+x)];
                    const int k=int(strength*d*d);
                    if(k) v=over(v,scale(color,unsigned(k)));
                }
            }
        }
    }
    void box(int x,int y,int w,int h,Color c) {
        if(!front && x>=3 && y>=3 && x+w<=sw-3 && y+h<=sh-3) {
            for(int j=y;j<y+h;++j) std::fill_n(a.data()+j*sw+x,w,c);
        } else {
            for(int j=y;j<y+h;++j) for(int i=x;i<x+w;++i) dot(i,j,c);
        }
    }
    void line(int x, int y, int ex, int ey, Color c, int width = 1) {
        const int dx = std::abs(ex - x), sx = x < ex ? 1 : -1;
        const int dy = -std::abs(ey - y), sy = y < ey ? 1 : -1;
        int err = dx + dy;
        for (;;) {
            if(width==1) dot(x,y,c);
            else box(x - width / 2, y - width / 2, width, width, c);
            if (x == ex && y == ey) break;
            const int e = err * 2;
            if (e >= dy) { err += dy; x += sx; }
            if (e <= dx) { err += dx; y += sy; }
        }
    }
    void poly(std::initializer_list<Point> points, Color c) {
        int lo=sh,hi=0;
        for(auto v:points){ lo=std::min(lo,v.y); hi=std::max(hi,v.y); }
        for (int y = lo; y < hi; ++y) {
            std::array<int, 32> crossings;
            int n = 0;
            Point prev = *(points.end() - 1);
            for (const Point v : points) {
                if ((v.y <= y && prev.y > y) || (prev.y <= y && v.y > y))
                    crossings[static_cast<size_t>(n++)] = v.x + (y - v.y) * (prev.x - v.x) / (prev.y - v.y);
                prev = v;
            }
            std::sort(crossings.begin(), crossings.begin() + n);
            for (int k = 0; k + 1 < n; k += 2)
                box(crossings[static_cast<size_t>(k)], y,
                    crossings[static_cast<size_t>(k + 1)] - crossings[static_cast<size_t>(k)] + 1, 1, c);
        }
    }
    void star(int x,int y,Color c,int radius=2) {
        if(radius<1) return;
        line(x-radius+1,y,x+radius-1,y,c);
        line(x,y-radius,x,y+radius,c);
        dot(x,y,white);
    }
};

// Hand-drawn expression cels in the local coordinates of the 78px character.
// Only the eyelids and mouth change; hair, head shape and garment keep their
// original pixel silhouettes. Resting with no activity keeps the original smile.
void expression(Sprite& s,const PetPose& p,int top) {
    constexpr Color skin=0xfffaded0u, lash=0xff412032u;
    const auto& tone=palette(p);
    const bool nap=p.sleep>.54f;
    const float peek=unit((p.perch-.94f)*18);
    const float awake=p.quiet?0.f:std::max(peek,p.attention);
    const float blink=std::fmod(p.time+.37f,3.84f);
    const bool happy=p.aura>.15f;
    const int gy=ir(unit((p.gazeY+1)*.5f)*2)-1;
    if(nap || (awake>.04f && !happy)) {
        for(int side:{-1,1}) {
            if(peek>0 && side>0) continue;
            const int x=side<0?60:75;
            // Taper the top row to follow the bangs.
            int first=side<0?57:72;
            s.box(first,top+41,7,1,skin);
            s.box(x-5,top+42,11,4,skin);
            s.dot(x+6*side,top+44,0xffefbfb4u);
            if(nap || blink<.10f || awake<.29f) {
                s.line(x-3,top+45,x+3,top+45,lash);
                s.dot(x-4,top+44,lash);s.dot(x+4,top+44,lash);
                s.dot(x+side*5,top+43,lash);
            } else {
                const bool half=awake<.7f || blink<.16f || blink>3.79f;
                const int y=top+(half?44:41);
                const int eye=x+(peek>0?-1:ir(std::clamp(p.gazeX,-1.f,1.f)*1.45f));
                s.box(x-3,y+1,7,half?2:5,0xfffff5e9u);
                if(!half) {
                    s.box(eye-2,y+1,5,5,lash);
                    s.box(eye-1,y+2,3,5,0xff573543u);
                    s.box(eye-1,y+4,3,2,tone.shade);
                    s.line(eye-1,y+6,eye+1,y+6,tone.mint);
                    s.dot(eye+1,y+5,tone.bright);
                    s.dot(eye-1,y+2+(gy>0),white);
                    s.dot(eye,y+2+(gy>0),white);
                    s.dot(eye-1,y+3+(gy>0),white);
                    s.dot(eye+1,y+4,0xff8eacc2u);
                } else {
                    s.box(eye-2,y+1,5,2,lash);
                    s.line(eye-1,y+2,eye+1,y+2,tone.shade);
                    s.dot(eye-1,y+1,white);
                }
                s.box(x-3,y,7,1,lash);
                s.box(x-4,y+1,9,1,lash);
                s.dot(x+5*side,y,lash);
                s.dot(x+4*side,y+2,lash);
                s.dot(x-4*side,y+2,0xffc88075u);
            }
        }
    }
    if(happy || nap || p.rhythm>.57f) {
        s.box(65,top+47,6,4,skin);
        int m=top+48;
        if(nap) {
            s.box(67,m,2,2,0xffb26567u);
            s.dot(68,m+1,0xfff79491u);
        } else {
            s.box(65,m-1,6,2,0xff8e4056u);
            s.box(66,m,4,3,0xff983d4cu);
            s.box(66,m+1,4,1,0xffff8281u);
            s.box(67,m+2,2,1,0xffffaea1u);
            s.dot(66,m-1,white);
        }
    }
}

void heart(Sprite& s,int x,int y,int d,float f) {
    constexpr const char* rows[]={" ##  ## ","#++##++#","#*+++++#","#++++++#"," #++++# ","  #++#  ","   ##   "};
    for(int j=0;j<7;++j) for(int i=0;i<8;++i) {
        char v=rows[j][i];if(v==' ') continue;
        auto c=v=='#'?0xff853956u:v=='*'?white:0xffff8494u;
        for(int u=0;u<d;++u) for(int k=0;k<d;++k)
            s.blend(x+(i-4)*d+u,y+(j-3)*d+k,c,f);
    }
}

void companion(Sprite& s,const PetPose& p,int top) {
    const auto& tone=palette(p);
    if(p.sleep>.54f) {
        // A gently ascending pair of Zs. Keep the cycle legible even at 2 fps.
        for(int i=0;i<2;++i) {
            float u=std::fmod(p.time*.24f+i*.5f,1.f);
            int x=87+ir(15*u),y=25-ir(19*u),r=i+3;
            float fade=std::min(1.f,4.f*std::min(u,1.f-u));
            for(int n=0;n<=r;++n) {
                s.blend(x+n,y,tone.bright,fade);
                s.blend(x+r-n,y+n,tone.bright,fade);
                s.blend(x+n,y+r,tone.bright,fade);
            }
        }
    } else if(p.aura>.03f) {
        int y=24-ir(p.aura*11);
        s.glow(97,y,14,11,0xffff859au,65*p.aura);
        heart(s,97,y,2,unit(p.aura*2.2f));
        heart(s,36,17-ir(p.aura*6),1,unit(p.aura*1.8f));
    } else {
        // A tiny jade butterfly drifts above the right ribbon. The wings fold
        // separately, with a dark lower rim readable over a light wallpaper.
        float a=p.time*.89f;
        int x=101+ir(11*std::sin(a)+4*std::sin(2.2f*a));
        int y=16+ir(5*std::sin(a*1.51f)+1.7f*std::cos(a*3));
        // Coast above the topknot and fold the wings on the hairpin.
        const float perch=p.perch, arc=4*perch*(1-perch);
        x+=ir((46-x)*perch);
        y=std::max(9,y+ir((top+15-y)*perch-10*arc));
        x-=ir(p.windX*9.f); y-=ir(p.windY*6.f);
        const float fold=unit((perch-.9f)*10);
        int w=4+ir((2-fold)*std::sin(10.7f*p.time)-fold);
        if(arc>.1f) {
            s.blend(x+8,y+3,tone.bright,arc);
            s.blend(x+12,y+5,goldLight,arc*.7f);
        }
        for(int side:{-1,1}) {
            int edge=x+w*side;
            s.line(x,y,edge,y-3,0xff544268u,4);
            s.dot(x+side*2,y-4,goldLight);
            s.line(x,y-1,edge,y-4,tone.bright);
            s.line(x,y,edge,y-3,tone.mint,2);
            s.line(x,y+1,edge-side,y+2,tone.shade,3);
            s.line(x+side,y+1,edge-side,y+2,tone.mint);
            s.dot(edge,y-3,white);
            s.dot(edge-side,y+1,goldLight);
        }
        s.line(x,y-2,x,y+2,0xff744458u);
        s.dot(x,y-2,white);
        s.dot(x,y,goldLight);
        s.blend(x-6,y+6,tone.bright,.7f);
        s.blend(x-10,y+8,goldLight,.45f);
    }
}

// The palm lotus sheds two small fans of petals. Stagger the outer leaves
// and draw them behind the portrait to keep the face unobstructed.
void blossom(Sprite& s,const PetPose& p) {
    if(p.bloomAge<0 || p.quiet) return;
    const auto& tone=palette(p);
    for(int i=0;i<6;++i) {
        float u=unit((p.bloomAge-.035f*i)/.77f);
        const float fade=unit(7*u)*unit(3*(1-u));
        if(fade<=0) continue;
        const float lift=u*(2-u);
        const int dx=ir(16+(24+3*i)*lift+7*std::sin(5*u+.73f*i));
        const int y=68-ir((57-6*i)*lift-10*u*u);
        const int lean=ir(std::cos(i+6*u)*1.6f);
        for(int side:{-1,1}) {
            const int x=68+side*dx;
            s.blend(x,y+2,tone.shade,fade);
            s.blend(x+side,y+1,i%2?0xffff95a2u:tone.mint,fade);
            s.blend(x+side,y,i%2?0xffffc2b2u:tone.bright,fade);
            s.blend(x,y+1,i%2?0xffeb8b87u:tone.mint,fade);
            s.blend(x-side,y+1,tone.mint,fade);
            s.blend(x,y,i%2?goldLight:tone.bright,fade);
            s.blend(x+lean*side,y-1,white,fade);
            s.blend(x+lean*side,y-2,i%2?goldLight:tone.bright,fade*.85f);
            s.blend(x-side*2,y+4,goldLight,fade*.8f);
        }
    }
}

// The halo is always the first layer. Mirror one quadrant onto clear
// pixels, using the 67 possible premultiplied shades as a per-frame table.
void backlight(Sprite& s,Color color,float strength) {
    Color shades[67];
    for(unsigned k=0;k<67;++k) shades[k]=scale(color,k);
    const float ix=1.f/(40*40),iy=1.f/(38*38);
    for(int y=0;y<38;++y) {
        const float cap=1-y*y*iy;
        auto* top=s.a.data()+(44-y)*sw+68;
        auto* bottom=s.a.data()+(44+y)*sw+68;
        for(int x=0;x<40;++x) {
            const float d=cap-x*x*ix;
            if(d<=0) break;
            const auto c=shades[int(strength*d*d)];
            top[-x]=top[x]=bottom[-x]=bottom[x]=c;
        }
    }
}

float ease(float v) { const float a=unit(v); return a*a*(3.f-2.f*a); }

// Speed lines trail the sitter while her window is dragged. They follow the
// dominant axis of travel and lengthen with speed.
void streaks(Sprite& s,const PetPose& p) {
    const bool across=std::abs(p.windX)>=std::abs(p.windY);
    const float speed=unit(across?std::abs(p.windX):std::abs(p.windY));
    if(speed<.05f) return;
    const auto& tone=palette(p);
    const bool back=(across?p.windX:p.windY)<0.f;
    const int reach=ir(5+29*speed);
    constexpr int slots[]{26,48,70,92,108};
    for(int i=0;i<5;++i) {
        const int length=ir(reach*(.55f+.45f*float(std::abs(std::sin(i*2.1f+p.time*7.f)))));
        for(int k=0;k<length;++k) {
            const float a=speed*(1.f-float(k)/float(length))*(.5f+.2f*(i%2));
            const Color col=k%3?white:tone.bright;
            if(across) s.blend(back?157-k:4+k,slots[i]+ir(p.windY*6.f),col,a);
            else s.blend(slots[i]+ir(p.windX*8.f),back?116-k:4+k,col,a);
        }
    }
}

// A greeting opens a formation behind the sitter. The ring is a wide oval
// so it clears the canvas: it passes behind the topknot and the robes, and
// its ends, lower seals and spokes show on either side of her. Twelve runes
// turn one way and a dotted ring turns the other before the array closes.
void formation(Sprite& s,const PetPose& p) {
    const float age=p.auraAge;
    if(age<0) return;
    const auto& tone=palette(p);
    const float open=ease(age/.42f), fade=1.f-ease((age-.72f)/.9f);
    if(fade<=0) return;
    const float spin=age*1.3f, rx=44+17*open, ry=rx*.6f;
    s.glow(68,47,ir(26+12*open),ir(22+10*open),tone.mint,34*fade*open);
    const auto rim=[&](float a,float kx,float ky) {
        return Point{68+ir(std::cos(a)*kx),47+ir(std::sin(a)*ky)};
    };
    for(int k=0;k<4;++k) {
        const float a=spin*.5f+k*1.5707963f+.7853982f;
        for(int r=14;r<int(rx);r+=2) {
            const Point q=rim(a,float(r),float(r)*.6f);
            s.blend(q.x,q.y,tone.bright,fade*.3f*(1.f-float(r)/rx));
        }
    }
    for(int k=0;k<12;++k) {
        const float a=spin+k*.5235988f;
        const Point q=rim(a,rx,ry), out=rim(a,rx+2,ry+1.5f);
        s.blend(q.x,q.y,white,fade*.9f);
        s.blend(out.x,out.y,k%3?tone.bright:goldLight,fade*.85f);
        if(k%3==0) s.star(q.x,q.y,goldLight,2);
    }
    for(int k=0;k<32;++k) {
        const Point q=rim(-spin*1.6f+k*.19634954f,rx-6,ry-4);
        s.blend(q.x,q.y,goldLight,fade*(k%2?.75f:.45f));
    }
    // Four bright seals mark the ends of the oval and its lower diagonals.
    for(int k=0;k<4;++k) {
        const float side=k<2?1.f:-1.f;
        const int x=68+ir(side*(k%2?rx*.7f:rx)), y=47+ir(k%2?ry*.7f:0.f);
        s.glow(x,y,6,6,k%2?tone.bright:goldLight,70*fade);
        s.star(x,y,k%2?tone.bright:goldLight,2+ir(fade));
    }
}

// At a sustained typing rhythm five lotus petals circle the sitter. The
// upper arc passes behind her and is drawn first; the lower arc is in front.
// The oval is flat so its lower arc crosses her robes above the keyboard,
// which is drawn later and would hide it.
void orbit(Sprite& s,const PetPose& p,bool front) {
    const float strength=unit((p.rhythm-.18f)*2.2f);
    if(strength<=0) return;
    for(int k=0;k<5;++k) {
        const float a=p.time*2.1f+k*1.2566371f, ca=std::cos(a), sa=std::sin(a);
        if((sa>0)!=front) continue;
        const int x=68+ir(46*ca), y=44+ir(24*sa);
        const float fade=strength*(front?1.f:.8f);
        // Blush and rose lotus pink alternate. Both stay clear of the mint,
        // cream and lavender robes and of the dark hair and water.
        const Color petal=k%2?0xffffb8b0u:0xffe87884u, heart=k%2?white:0xffffd0ccu;
        // A five by four petal with a pale heart, coral tips and a dark
        // underside, as large as a heart, so it reads over robes and water.
        s.blend(x+1,y,heart,fade); s.blend(x+2,y,petal,fade); s.blend(x+3,y,petal,fade);
        for(int i=0;i<5;++i) s.blend(x+i,y+1,petal,fade);
        for(int i=1;i<4;++i) s.blend(x+i,y+2,petal,fade*.9f);
        for(int i=1;i<4;++i) s.blend(x+i,y+3,0xff8a5a58u,fade*.7f);
        s.blend(x-ir(ca*1.5f),y+1-ir(sa*1.2f),0xff9c8cu,fade);
        s.blend(x+4+ir(ca*1.5f),y+1+ir(sa*1.2f),0xff9c8cu,fade);
    }
}

// The palm lotus flares for a moment each time a spark arrives from a key.
constexpr float sparkFlight=.42f;
float lotusFlare(const PetPose& p) {
    float flare=0;
    if(p.quiet) return flare;
    for(float age:p.echoes) if(age>=sparkFlight) flare=std::max(flare,1.f-unit((age-sparkFlight)/.13f));
    return flare;
}

// Every keystroke sends a gold spark from its keycap up to the palm lotus.
// Gold and ivory stay readable over both the dark keys and the mint robe.
void sparks(Sprite& s,const PetPose& p,int top) {
    if(p.quiet) return;
    const auto& tone=palette(p);
    const int ly=top+62;
    for(int i=0;i<6;++i) {
        const float age=p.echoes[i];
        if(age<0 || age>=sparkFlight) continue;
        const int kx=16+(i<3?i+1:i+6)*8;
        // The path bows upward so it clears the folded hands.
        const auto at=[&](float u) {
            return Point{kx+ir((68-kx)*u),94+ir((ly-94)*u-9.f*std::sin(u*3.14159265f))};
        };
        for(int k=5;k>=1;--k) {
            const Point q=at(unit((age-k*.028f)/sparkFlight));
            s.blend(q.x,q.y,k<4?goldLight:tone.mint,(1.f-k/6.f)*.9f);
            if(k==1) s.blend(q.x,q.y+1,goldLight,.5f);
        }
        const Point head=at(age/sparkFlight);
        s.glow(head.x,head.y,5,5,goldLight,110);
        for(int k:{1,2}) {
            const int d=k==2?1:0;
            const float a=k==1?.82f:.42f;
            s.blend(head.x+d,head.y,goldLight,a); s.blend(head.x-d,head.y,goldLight,a);
            s.blend(head.x,head.y+d,goldLight,a); s.blend(head.x,head.y-d,goldLight,a);
        }
        s.blend(head.x,head.y,white,1.f);
    }
}

// She hums a short phrase once the butterfly has gone: five quavers rise
// beside the right ribbon, each swaying as it fades. The glyph is doubled so
// it stays legible at the small window size, with a soft shadow for contrast.
constexpr char quaver[][5]={"..#.",".##.",".#..",".#..",".##.","###.","##.."};
void notes(Sprite& s,const PetPose& p) {
    if(p.hum<0) return;
    const auto& tone=palette(p);
    for(int k=0;k<5;++k) {
        const float age=p.hum-k*1.05f;
        if(age<0 || age>=1.9f) continue;
        const float u=age/1.9f, fade=unit(7.f*std::min(u,1.f-u));
        const int x=86+ir(5.f*std::sin(age*3.1f+k)), y=31-ir(17.f*u);
        for(int j=0;j<7;++j) for(int i=0;i<4;++i) {
            if(quaver[j][i]=='.') continue;
            const Color col=j<4?0xfffff6e9u:j==4?0xffffd0c4u:0xffff9c8cu;
            for(int v=0;v<2;++v) for(int h=0;h<2;++h) {
                s.blend(x+i*2+h+1,y+j*2+v+1,0xff5a2a44u,fade*.42f);
                s.blend(x+i*2+h,y+j*2+v,j<4?white:col,fade);
            }
        }
        if(k==4) s.blend(x-2,y+2,tone.bright,fade*.8f);
    }
}

void immortal(Sprite& s,const PetPose& p) {
    const auto* hero=chibi();
    if(!hero) return;
    const float t=p.time;
    const float aura=unit(p.aura),energy=std::max(aura,p.rhythm);
    constexpr int cx=68;
    const int top=std::clamp(5+ir((1.4f-p.sleep*.7f)*std::sin(t*1.72f)+p.sleep-1.8f*aura),3,7);
    const int wind=p.quiet?0:ir(p.gazeX*4.f),rise=p.quiet?0:ir(p.gazeY*3.f);
    const auto& tone=palette(p);
    const float breath=.5f+.5f*std::sin(t*2);
    backlight(s,tone.mint,std::clamp(34+32*energy-14*p.sleep,0.f,66.f));
    streaks(s,p);
    s.glow(cx,82,38,5,tone.mint,62+30*breath+47*energy);
    // Broken arcs with circulating gold markers, inked behind the sitter.
    float a=t*.16f;
    float u=std::cos(a),v=std::sin(a);
    constexpr float cs=.998795456f,sn=.049067674f;
    for(int i=0;i<128;++i) {
        int x=cx+ir((33+energy*3)*u),y=44+ir((34+energy*3)*v);
        if(i%32<24) s.dot(x,y,i%8==0?goldLight:tone.shade);
        if(i%32==0) s.star(x,y,tone.bright,2);
        const float x1=u*cs-v*sn;v=u*sn+v*cs;u=x1;
    }
    formation(s,p);
    orbit(s,p,false);
    blossom(s,p);
    for(int y=0;y<ChibiSize;++y) {
        auto* row=&s.a[size_t(y+top)*sw+cx-ChibiSize/2];
        for(int x=0;x<ChibiSize;++x) {
            const Color pixel=hero[y*ChibiSize+x];
            if((pixel>>24)>=16) row[x]=over(row[x],pixel);
        }
    }
    expression(s,p,top);
    orbit(s,p,true);
    sparks(s,p,top);
    notes(s,p);
    for(int side:{-1,1}) {
        int x=cx+side*29+wind-ir(p.windX*5.f),y=29+rise+ir(3*std::sin(t*2+side*1.3f))-ir(p.windY*4.f);
        s.star(x,y,goldLight,ir(2+std::sin(t*3+side)+energy));
        s.dot(x+side*4,y+5,tone.mint);
    }
    // The palm lotus unfurls from a small bud when the player types a run.
    const int ly=top+62;
    const float flare=lotusFlare(p);
    s.glow(cx,ly,10,9,tone.mint,21+28*breath+74*energy+72*flare);
    if(flare>.05f) s.star(cx,ly-1,goldLight,2+ir(flare));
    if(energy>.02f) {
        for(int k=-2;k<=2;++k) {
            int x=cx+ir(k*(2+1.5f*energy)),y=ly-ir((8-std::abs(k)*2)*energy);
            s.line(cx,ly+2,x,y,tone.shade,3);
            s.line(cx,ly+1,x,y,tone.mint,2);
            s.line(cx,ly,x,y,tone.bright);
            s.dot(x,y,white);
        }
        s.star(cx,ly-1,goldLight,2+ir(energy));
    }
    for(int i=0;i<5;++i) {
        float k=std::fmod(t*.7f+i*.2f,1.f);
        int x=cx+ir(std::sin(i*2.13f+4*k)*(6+7*energy))+wind/2;
        int y=ly-1-ir((5+energy*5)*k);
        s.blend(x,y,white,1-k);
    }
    companion(s,p,top);
}

// Keep a landing visible for one whole 12 Hz interval, including the
// low-power case where the physical travel is sampled between two frames.
PetPose heldPose(PetPose p) {
    if(p.quiet) { p.perch=0; return p; }
    if(p.flight>=0) p.mouse=std::min(p.flight,1-p.right);
    auto held=[&](int i) { return p.echoes[i]>=0 && p.echoes[i]<.086f; };
    if(p.leftKey>=1 && p.leftKey<=3 && held(p.leftKey-1)) p.left=1;
    if(held(6) && !p.returning && p.click+p.mouse>0) {
        p.right=0; p.mouse=p.click=1;
    } else if(p.rightKey>=9 && p.rightKey<=11 && held(p.rightKey-6) && p.right>0 && !p.click) {
        p.right=1; p.mouse=0;
    }
    return p;
}

SwordPose pixelSword(const PetPose& p,bool right) {
    auto pose=swordPose(p,right);
    if(p.quiet) return pose;
    const float travel=right?unit(std::max(p.mouse,p.click)):0.f;
    pose.y-=96*travel*(1-travel);
    // Tilt around the guard when Qinglan greets. Strikes and flight take priority.
    const float strike=right?p.right:p.left;
    const float bow=unit(p.aura)*(1-std::max(strike,travel));
    if(bow>0) {
        const float dx=pose.dx+(right?-.46f:.46f)*bow;
        const float dy=-std::sqrt(1-dx*dx);
        pose.x+=36*(pose.dx-dx);
        pose.y+=36*(pose.dy-dy)+12*bow;
        pose.dx=dx;
        pose.dy=dy;
    }
    // Between strikes an idle sword twirls about its guard: out, in, out.
    const float twirl=(p.flourish<1?unit(p.flourish):0.f)*(1-std::max({strike,travel,bow}));
    if(twirl>0) {
        const float angle=(right?1.f:-1.f)*.52f*std::sin(9.424778f*twirl)*(1.f-twirl*.62f);
        const float cs=std::cos(angle),sn=std::sin(angle);
        const float dx=pose.dx*cs-pose.dy*sn,dy=pose.dx*sn+pose.dy*cs;
        pose.x+=36*(pose.dx-dx);
        pose.y+=36*(pose.dy-dy);
        pose.dx=dx;
        pose.dy=dy;
    }
    return pose;
}

void ripples(Sprite& s,const PetPose& p) {
    if(p.quiet) return;
    const auto& tone=palette(p);
    for(int i=0;i<7;++i) {
        const float age=p.echoes[i];
        if(age<0 || age>=.46f) continue;
        const bool mouse=i==6;
        const int cx=mouse?136:16+(i<3?i+1:i+6)*8;
        const int cy=mouse?95:96;
        const float u=age/.46f,fade=(1-u)*(1-u);
        const Color col=i<3?tone.bright:0xffffce8cu;
        // Bright first contact with a traveling wave over neighboring keycaps.
        int radius=ir(3+(mouse?14:21)*u*(2-u));
        s.glow(cx,cy,10+radius/2,8,col,123*fade);
        for(int d:{-1,1}) {
            int x=cx+d*radius;
            if(mouse || (x>=12 && x<=108)) {
                s.blend(x,cy-1,white,fade);
                s.blend(x,cy,col,fade);
                s.blend(x-d,cy+1,col,fade);
                s.blend(x-d*2,cy+2,col,fade);
            }
            // Two pairs of shards rise, arc out and fall back under gravity.
            for(int j=0;j<2;++j) {
                x=cx+d*ir(2+(8+j*7)*u);
                int y=cy-ir(4+(55-j*20)*u-44*u*u);
                s.blend(x,y,col,1-u);
                s.blend(x,y+1,white,fade);
                s.blend(x-d,y+2,tone.mint,fade);
            }
        }
    }
}

void sword(Sprite& s,const PetPose& p,const SwordPose& pose,bool right) {
    constexpr Color outline=0xff35263fu, gold=0xffd7a95eu, lightGold=0xffffe4a0u;
    const int theme=std::clamp(p.theme,0,2);
    const Color jade=theme==0?(right?0xffcab9f5u:0xffa0e4cbu):theme==1?(right?0xfff4b8b5u:0xffffd590u):(right?0xffc1ddf5u:0xffd4b7efu);
    const Color shade=theme==0?(right?0xff8978b5u:0xff599d92u):theme==1?(right?0xffb87991u:0xffb58a59u):(right?0xff7a99b9u:0xff9875afu);
    const float px=pose.x*.5f,py=pose.y*.5f;
    const auto q=[&](int u,int v) {return Point{ir(px-v*pose.dx-u*pose.dy),ir(py-v*pose.dy+u*pose.dx)};};
    const auto edge=[&](int u,int v,int a,int b,Color c,int width=1) {
        const Point x=q(u,v),y=q(a,b);s.line(x.x,x.y,y.x,y.y,c,width);
    };
    const Point heart=q(0,-27);
    s.glow(heart.x,heart.y,10,24,jade,20.0f+unit(p.aura)*15.0f);
    // A fading arc marks where the tip swung from during an idle twirl.
    for(int k=p.flourish>=0 && p.flourish<1?3:0;k>=1;--k) {
        PetPose was=p;
        was.flourish=p.flourish-k*.07f;
        if(was.flourish<0) continue;
        const SwordPose old=pixelSword(was,right);
        s.blend(ir(old.x*.5f),ir(old.y*.5f),jade,(1.f-k/4.f)*.34f);
    }
    // A small jade pendant and two silk tails hang from the rounded pommel.
    const Point knot=q(0,-56);
    const float strike=right?std::max(p.click,p.right):p.left;
    const int side=right?1:-1,sway=ir(std::sin(p.time*2.2f+(right?1.1f:0.0f))*2.0f+side*strike*3);
    if(!p.quiet && strike>.14f) {
        float f=unit(strike);
        // Fine streaks ride behind the moving tip without crossing the face.
        for(int i=0;i<3;++i) {
            int x=ir(px)+side*(5+i*3);
            int y=ir(py)-8-i*4;
            for(int k=0;k<13;++k)
                s.blend(x+side*k/4,y-k,i==1?lightGold:jade,(1-k/13.f)*f*.8f);
        }
    }
    if(right && !p.quiet && p.mouse>0 && p.mouse<1 && !p.right) {
        for(int i=1;i<=12;++i) {
            const float u=p.mouse+(p.returning?1:-1)*i*.027f;
            if(u<=0 || u>=1) break;
            int x=ir(px+(u-p.mouse)*35);
            int y=ir(py+48*(p.mouse*(1-p.mouse)-u*(1-u)));
            s.blend(x,y-3,i%4?jade:lightGold,1-i/13.f);
            if(i%3==0) s.blend(x,y-5,white,.54f);
        }
    }
    const int tx=knot.x+side*7,ty=knot.y+10-ir(strike*5);
    s.line(knot.x,knot.y,tx,ty,outline,3);
    s.line(knot.x,knot.y,tx,ty,lightGold);
    s.line(tx,ty,tx+side*4+sway,ty+13,outline,3);
    s.line(tx,ty,tx+side*4+sway,ty+13,jade);
    s.line(tx+side*2,ty+1,tx+side*8+sway,ty+10,shade,2);
    s.box(tx-2,ty-1,5,5,outline);s.box(tx-1,ty,3,3,gold);s.dot(tx,ty,0xfffff4c9u);
    s.box(tx+side*4+sway-1,ty+12,3,3,lightGold);
    // Compact double-edged blade: a mint/lilac face, ivory edge and gold rune.
    s.poly({q(-5,-38),q(5,-38),q(5,-13),q(3,-6),q(0,0),q(-3,-6),q(-5,-13)},outline);
    s.poly({q(-3,-37),q(3,-37),q(3,-13),q(0,-3),q(-3,-13)},jade);
    s.poly({q(0,-37),q(3,-37),q(3,-13),q(0,-3)},shade);
    edge(-3,-35,-3,-14,0xfffff5e3u);edge(-3,-14,0,-4,0xfffff5e3u);
    edge(0,-34,0,-11,0xffefffe9u);
    s.poly({q(0,-29),q(2,-26),q(0,-23),q(-2,-26)},gold);
    edge(0,-28,0,-25,lightGold);edge(-1,-19,1,-18,lightGold);
    const float shimmer=std::fmod(.46f*p.time+(right?.48f:0.f),1.f);
    if(shimmer<.61f && p.sleep<.5f) {
        const int k=-34+ir(shimmer*38);
        edge(-2,k,2,k-2,white);
        edge(-1,k+1,2,k,jade);
    }
    // A lotus-wing guard keeps the two swords recognisably Qinglan's.
    s.poly({q(-3,-40),q(-8,-44),q(-12,-43),q(-10,-37),q(-5,-34),q(0,-36),q(5,-34),q(10,-37),q(12,-43),q(8,-44),q(3,-40)},outline);
    s.poly({q(-3,-39),q(-8,-42),q(-10,-42),q(-8,-38),q(-4,-36),q(0,-38),q(4,-36),q(8,-38),q(10,-42),q(8,-42),q(3,-39)},gold);
    edge(-9,-41,-4,-38,lightGold);edge(9,-41,4,-38,lightGold);
    s.poly({q(-3,-52),q(3,-52),q(3,-40),q(-3,-40)},outline);
    s.poly({q(-1,-51),q(1,-51),q(1,-40),q(-1,-40)},shade);
    for(int v=-50;v<-41;v+=3)edge(-1,v,1,v+1,lightGold);
    s.poly({q(0,-59),q(4,-55),q(3,-51),q(0,-49),q(-3,-51),q(-4,-55)},outline);
    s.poly({q(0,-57),q(2,-55),q(1,-52),q(-1,-52),q(-2,-55)},gold);
    s.poly({q(0,-43),q(4,-39),q(0,-35),q(-4,-39)},outline);
    s.poly({q(0,-41),q(2,-39),q(0,-37),q(-2,-39)},jade);
    Point glint=q(-1,-40);s.dot(glint.x,glint.y,0xffffffe9u);
    if(pose.impact>.05f) {
        const int x=ir(px),y=ir(py),r=3+ir((1-unit(pose.impact))*4);
        s.line(x-r,y-2,x-2,y-4,jade);s.line(x+2,y-4,x+r,y-2,jade);
        s.dot(x-r-1,y-5,lightGold);s.dot(x+r+1,y-5,lightGold);
        s.box(x-1,y-2,3,2,0xfffff5c6u);
    }
}

constexpr Color outline=0xff35263fu,gold=0xffd5ab6cu,cream=0xffffedc9u;
struct DeskColors { Color cap,shade,caseColor,trim; };
constexpr DeskColors deskColors[]{
    {0xffa6d7c0u,0xff649b8bu,0xff497771u,0xffc9f2dau},
    {0xffefd0a0u,0xffae896bu,0xff936c78u,0xffffe0b4u},
    {0xffc8b9dfu,0xff8c78a5u,0xff71678fu,0xffe7d4ffu}
};
void keycap(Sprite& s,const DeskColors& c,int row,int col,bool active) {
    const int x=14+col*8-row,y=90+row*5,top=y+int(active);
    s.box(x,y,7,5,outline);
    s.box(x,top,6,active?3:4,active?cream:c.shade);
    s.box(x+1,top,4,3,active?0xfffff6dcu:c.cap);
    s.box(x+1,top,4,1,active?0xffffffffu:c.trim);
    s.dot(x+2,top+2,active?0xffce9659u:0xfff9e6b7u);
}
void mouseButtons(Sprite& s,const DeskColors& colors,bool mouseHit) {
    const Color cap=colors.cap,trim=colors.trim;
    s.poly({{134,88},{141,88},{145,91},{147,97},{147,102},{131,102},{131,96}},mouseHit?cream:cap);
    s.line(134,88,141,88,trim);s.line(131,93,131,98,trim);
    s.line(139,89,139,101,outline);s.line(131,102,147,102,outline);
    s.box(138,91,3,7,outline);s.box(139,92,1,5,mouseHit?0xffffffffu:gold);
    s.dot(139,93,cream);
}
void drawDesk(Sprite& s,const DeskColors& colors) {
    const auto [cap,capShade,caseColor,trim]=colors;
    // A tiny rounded jade keyboard with gold corner fittings and a proper space bar.
    s.poly({{18,86},{110,86},{115,91},{123,107},{123,112},{120,115},{9,115},{6,112},{6,107},{15,90}},outline);
    s.poly({{18,88},{109,88},{113,92},{120,107},{120,112},{118,113},{11,113},{9,111},{9,108},{17,91}},caseColor);
    s.line(19,88,109,88,trim);s.line(10,110,119,110,capShade);
    s.line(12,112,117,112,gold);s.box(12,109,3,2,cream);s.box(116,109,3,2,cream);
    s.dot(9,108,gold);s.dot(120,108,gold);
    for(int row=0;row<3;++row) for(int col=0;col<12;++col)
        keycap(s,colors,row,col,false);
    // Four small bottom-row modifiers frame a broad ivory-and-jade space key.
    for(int x:{12,22,97,107}) {
        s.box(x,105,9,4,outline);s.box(x+1,105,7,3,cap);s.line(x+2,105,x+6,105,trim);
    }
    s.box(34,105,60,4,outline);s.box(35,105,58,3,capShade);
    s.box(36,105,56,2,cap);s.line(39,105,88,105,trim);
    s.box(60,106,10,1,cream);
    // A short braided cord leads into a plump, lotus-carved jade mouse.
    s.line(138,87,144,81,outline,3);s.line(144,81,152,81,outline,3);
    s.line(138,87,144,81,gold);s.line(144,81,152,81,cream);
    s.poly({{134,85},{143,85},{148,89},{151,98},{151,106},{148,112},{144,115},{135,115},{129,111},{127,105},{127,96},{130,89}},outline);
    s.poly({{134,87},{142,87},{146,90},{149,98},{149,105},{146,111},{143,113},{136,113},{131,109},{129,104},{129,96},{132,90}},caseColor);
    mouseButtons(s,colors,false);
    // Three petals form the same little lotus as the one held by the character.
    s.poly({{134,106},{137,107},{139,104},{141,107},{144,106},{142,110},{139,111},{136,110}},gold);
    s.dot(139,106,trim);s.line(137,108,139,110,trim);s.line(141,108,139,110,trim);
}

// Cache the opaque artwork once per used theme. Build row ranges so the
// keyboard and mouse can be copied without erasing the space between them.
struct Desk {
    static constexpr int top=80, height=36, split=125;
    std::array<Color,sw*height> pixels{};
    struct Span { int begin=0,end=0; };
    Span spans[height][2]{};
    explicit Desk(const DeskColors& colors) {
        Sprite art;
        drawDesk(art,colors);
        std::copy_n(art.a.data()+top*sw,pixels.size(),pixels.data());
        for(int y=0;y<height;++y) {
            for(int part=0;part<2;++part) {
                const auto* row=pixels.data()+y*sw;
                const int begin=part?split:0,end=part?sw:split;
                auto& span=spans[y][part];
                span.begin=begin; span.end=end;
                while(span.begin<span.end && !row[span.begin]) ++span.begin;
                while(span.end>span.begin && !row[span.end-1]) --span.end;
            }
        }
    }
    void draw(Sprite& s) const {
        for(int y=0;y<height;++y) {
            auto* dst=s.a.data()+(y+top)*sw;
            const auto* src=pixels.data()+y*sw;
            for(auto span:spans[y])
                for(int x=span.begin;x<span.end;++x)
                    if(src[x]) dst[x]=src[x];
        }
    }
};
const Desk& deskFor(int theme) {
    if(theme==1) { static const Desk ember(deskColors[1]); return ember; }
    if(theme==2) { static const Desk moon(deskColors[2]); return moon; }
    static const Desk jade(deskColors[0]); return jade;
}
void peripherals(Sprite& s,int theme,const SwordPose& left,const SwordPose& right) {
    const auto& colors=deskColors[theme];
    deskFor(theme).draw(s);
    if(left.impact>.05f && unsigned(left.column)<12u) keycap(s,colors,1,left.column,true);
    if(right.impact<=.05f) return;
    if(unsigned(right.column)<12u) {
        keycap(s,colors,1,right.column,true);
    } else if(right.column<0) {
        mouseButtons(s,colors,true);
        s.dot(128,88,cream);s.dot(150,88,colors.trim);s.line(151,91,153,89,colors.trim);
    }
}

// Scaled presentation uses one x lookup per output column, and reuses
// finished scanlines for repeated rows. Sample at texel centers to keep
// both sides of the face symmetric at fractional monitor DPI.
void presentPixels(const Sprite& s,Color* dst,int w,int h) {
    int columns[640];
    if(w<=640) for(int x=0;x<w;++x) columns[x]=int((2LL*x+1)*sw/(2LL*w));
    int last=-1;
    for(int y=0;y<h;++y) {
        int sy=int((2LL*y+1)*sh/(2LL*h));
        auto out=dst+size_t(y)*w;
        auto src=s.a.data()+sy*sw;
        if(sy==last) std::memcpy(out,out-w,size_t(w)*sizeof(Color));
        else if(w==sw) std::memcpy(out,src,sw*sizeof(Color));
        else if(w<=640) for(int x=0;x<w;++x) out[x]=src[columns[x]];
        else for(int x=0;x<w;++x) out[x]=src[(2LL*x+1)*sw/(2LL*w)];
        last=sy;
    }
}
}
void drawPixelPet(unsigned* dst,int w,int h,const PetPose& raw) {
    if(!dst||w<=0||h<=0)return;
    const PetPose p=heldPose(raw);
    Sprite s;
    const int theme=std::clamp(p.theme,0,2);
    const Color trim=deskColors[theme].trim;
    const SwordPose left=pixelSword(p,false),right=pixelSword(p,true);
    immortal(s,p);
    peripherals(s,theme,left,right);
    ripples(s,p);
    s.front=true;
    sword(s,p,left,false);sword(s,p,right,true);
    // Sparse gold and mint pixels leave the silhouette floating on transparency.
    for(int i=0;i<4;++i) {
        const int x=i<2?15+i*13:119+(i-2)*16;
        const int y=57+ir(std::sin(p.time*.8f+i*2.0f)*11);
        s.dot(x,y,i%2?trim:gold);
    }
    presentPixels(s,dst,w,h);
}
}
