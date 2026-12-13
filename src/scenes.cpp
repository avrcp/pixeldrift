#include "brush_motion.h"
#include "scenes.h"
#include "pixel_shapes.h"
#include <type_traits>

namespace drift {
namespace {
constexpr int sunX = 264, seaY = 177, lampX = 365, lampY = 123;
constexpr double tau = 6.283185307179586;
float sq(float x) { return x*x; }
float wave(double t) { return float(std::sin(t)); }

void glow(Canvas c, int x, int y, int radius, Color col, float strength) {
    for (int j=-radius; j<=radius; ++j)
        for (int i=-radius; i<=radius; ++i) {
            float d = float(i*i+j*j)/float(radius*radius);
            if (d<1.f) c.blend(x+i,y+j,col,strength*sq(1.f-d));
        }
}
void star(Canvas c, int x, int y, Color col, float a) {
    c.blend(x,y,col,a);
    c.blend(x-1,y,col,a*.45f); c.blend(x+1,y,col,a*.45f);
    c.blend(x,y-1,col,a*.55f); c.blend(x,y+1,col,a*.55f);
    c.blend(x,y-2,col,a*.22f); c.blend(x,y+2,col,a*.22f);
}

void pine(Canvas c, Rng& r, int x, int y, int h, Color col) {
    c.line(x,y-h,x,y,col);
    for (int j=2;j<h-h/9;++j) {
        int spread = std::max(1, (j + (j%std::max(3,h/6))*2)/6);
        int a = r.range(0,spread), b = r.range(0,spread);
        c.line(x,y-h+j,x-a,y-h+j+a/2,col);
        c.line(x,y-h+j,x+b,y-h+j+b/2,col);
    }
}

void tower(Canvas c) {
    constexpr Color ink=0x191932, shadow=0x342746, pink=0xab4c62, edge=0xf89b6b;
    // Keeper's cottage, chimney and lit windows.
    c.rect(377,160,24,12,shadow);
    c.rect(393,150,3,8,ink);
    for (int y=0;y<7;++y) c.rect(381-y,153+y,15+y*2,1,y==0?pink:ink);
    c.rect(377,160,1,10,edge);
    for (int x : {380,389,396}) {
        c.rect(x-1,162,4,6,ink); c.rect(x,163,2,3,0xffb666);
    }
    // Battered, tapered lighthouse with a red band, sunlit western face.
    for (int y=0;y<40;++y) {
        int w=5+y/10;
        bool band=(y>=9 && y<17) || y>=33;
        c.rect(366-w,130+y,w*2+1,1,ink);
        c.rect(367-w,130+y,w*2-1,1,band?0x773553:0x845573);
        c.rect(367-w,130+y,w,1,band?0xd7464f:0xffb488);
        c.rect(367-w,130+y,2,1,band?0xff7552:0xffdda0);
    }
    c.rect(366,134,2,4,ink); c.rect(366,151,2,4,ink);
    c.rect(363,161,4,7,ink);
    c.rect(365,106,1,15,ink);
    c.rect(365,108,7,2,0xef545d); c.rect(371,109,3,2,pink);
    for(int j=0;j<6;++j) c.rect(365-j,113+j,3+2*j,1,ink);
    c.rect(358,118,17,2,ink);
    c.rect(360,120,13,8,shadow); c.rect(361,120,10,6,0xff8d43);
    c.rect(363,120,6,6,0xfff5a8); c.rect(367,120,1,6,pink);
    c.rect(356,127,21,3,ink); c.rect(356,124,21,1,ink);
    for (int x=356;x<=376;x+=4) c.rect(x,124,1,4,ink);
    c.rect(361,122,9,2,0xffea94);
    glow(c,365,123,12,0xff9625,.33f); c.rect(364,121,2,4,0xfffdd2);
}

void harborBase(Canvas c) {
    Rng r{928741u};
    constexpr int stops[]={0,45,84,120,150,seaY};
    constexpr Color colors[]={0x0b102a,0x272159,0x65418a,0xd55983,0xff8760,0xffca7a};
    constexpr int dither[]={0,2,3,1};
    int k=0;
    for (int y=0;y<seaY;++y) {
        if (y>=stops[k+1]) ++k;
        for(int x=0;x<W;++x) {
            float v=float(y-stops[k])/float(stops[k+1]-stops[k]);
            float b=float(dither[(x&1)+2*(y&1)])*.25f;
            v=std::floor(v*13.f+b)/13.f;
            Color sky=mix(colors[k],colors[k+1],v);
            float d=sq(float(x-sunX)/194.f)+sq(float(y-141)/93.f);
            c.dot(x,y,mix(sky,0xff8d4d,.76f*sq(std::max(0.f,1.f-d))));
        }
    }
    for(int i=0;i<152;++i) {
        int x=r.range(0,W-1),y=r.range(0,97);
        c.blend(x,y,0xffefd6,(.24f+.65f*r.unit())*(1-y*.007f));
    }
    // Slender cloud banks frame the opening around the sun rather than
    // throwing short rectangles uniformly across the sky.
    pixelShape(c,{{-12,84},{38,83},{50,78},{73,80},{87,75},{126,79},{116,82},
                  {157,84},{174,87},{147,90},{113,87},{91,92},{42,90},{8,93},{-12,90}},0x5e3972);
    pixelShape(c,{{-8,90},{39,89},{92,91},{113,87},{151,89},{139,91},{108,92},
                  {91,94},{54,93},{30,96},{-8,94}},0x9c506f);
    pixelShape(c,{{303,83},{335,80},{350,82},{374,76},{406,79},{437,73},{484,76},
                  {484,90},{459,85},{433,87},{405,83},{367,89},{337,87},{318,88}},0x6e3d73);
    pixelShape(c,{{337,85},{369,87},{406,82},{424,85},{453,83},{468,86},{484,86},
                  {484,91},{450,89},{421,90},{399,86},{372,91},{341,91}},0xb55b73);
    pixelShape(c,{{15,112},{42,109},{64,111},{78,107},{104,111},{124,114},
                  {99,115},{82,114},{60,116},{24,115}},0xbc657f);
    pixelShape(c,{{362,113},{394,107},{413,109},{432,103},{484,106},{484,115},
                  {461,113},{437,116},{415,114},{391,118},{365,117}},0xc9727b);
    c.rect(49,94,30,1,0xc16b7c);
    c.rect(418,92,23,1,0xd17c82);
    c.rect(443,117,29,1,0xe69683);
    glow(c,sunX,134,61,0xffbb5e,.58f);
    for (int y=-32;y<=32;++y) {
        int dx=int(std::sqrt(double(32*32-y*y)));
        if (y==6 || y==13 || y==14 || y==21 || y==22 || y==27 || y==28 || y==29) continue;
        c.rect(sunX-dx,134+y,2*dx+1,1,mix(0xfff7ba,0xffac56,float(y+32)/64.f));
    }
    // Draw three shorelines with a gap for the sun path.
    for (int layer=0;layer<3;++layer) {
        int noise=0;
        for (int x=0;x<W;++x) {
            if (x%3==0) noise=std::clamp(noise+r.range(-2,2),-6,6);
            float dist=std::abs(float(x-sunX))/240.f;
            int height=int(dist*(48+11*wave(.051*x+layer*3.2)+8*wave(.112*x+layer)
                           +9*wave(.023*x+4*layer)))+noise-layer*9+6;
            if (height<=0) continue;
            Color col=layer==0?0xa64c77:layer==1?0x683965:0x382953;
            c.rect(x,seaY-height,1,height,col);
            if (layer==2 && height>5 && r.range(0,2)==1)
                pine(c,r,x,seaY-height+1,r.range(3,9),col);
        }
    }
    for (int y=seaY;y<H;++y) {
        float t=float(y-seaY)/float(H-seaY);
        Color water=t<.24f?mix(0xdd607b,0x733b78,t/.24f):mix(0x733b78,0x141734,(t-.24f)/.76f);
        c.rect(0,y,W,1,water);
        int span=16+int(24*t);
        for (int x=-span*3;x<=span*3;++x)
            c.blend(sunX+x,y,0xff8058,(1.f-std::abs(float(x))/(span*3))*(1.f-t)*.83f);
        for (int j=0;j<14;++j) {
            int x=r.range(0,W-1), w=r.range(1,9)+int(9*t), a=r.range(0,4);
            c.rect(x,y,w,1,mix(c.get(x,y),a==0?0xff976c:0x202051,.09f+.19f*r.unit()));
        }
        for (int j=0;j<4;++j) {
            int x=sunX+r.range(-span,span)+r.range(-14,12), w=r.range(1,12);
            if (r.unit() > t*.87f)
                c.rect(x,y,w,1,mix(c.get(x,y),j<3?0xff9860:0xffec94,r.unit()*(1.1f-t*.83f)));
        }
    }
    for(int i=0;i<16;++i) pine(c,r,r.range(402,479),172,r.range(16,49),0x221d40);
    tower(c);
    int jitter=0;
    for(int x=298;x<W;++x) {
        if(x%3==0) jitter=std::clamp(jitter+r.range(-2,2),-3,3);
        int y=std::max(168,194-(x-298)*2/5)+jitter;
        int bottom=195+(x-298)/19+jitter/2;
        c.rect(x,y,1,bottom-y,0x151731);
        if (x%8<3) c.rect(x,y,1,r.range(1,8),0x322042);
        c.rect(x,bottom,1,r.range(0,3),0x522951);
        if (x>415 && x%4==0) pine(c,r,x,y+4,r.range(14,46),0x14152f);
    }
    for(int i=0;i<56;++i) {
        int x=r.range(329,479), y=r.range(204,223);
        c.rect(x,y,r.range(2,17),1,0x412352);
    }
    for(int i=0;i<7;++i) {
        int x=147+i*9+r.range(-2,2),y=111-std::min(i,6-i)*3+r.range(-2,2);
        c.line(x-3,y-1,x,y+1,0x43234b); c.line(x,y+1,x+2,y,0x43234b);
    }
    // Foreground promontories and rough-edged cliff vegetation.
    for(int x=0;x<W;++x) {
        int y=std::min(210+x/3,222+(W-x)/2)+int(5*wave(.053*x)+2*wave(.15*x));
        y+=r.range(-2,2);
        c.rect(x,y,1,H-y,0x0d1026);
        if (x<126 && x%4==0) pine(c,r,x,y+4,r.range(10,35)+(126-x)/3,0x11142c);
        if (x%2==0) c.line(x,y+1,x+r.range(-3,3),y-r.range(1,9),0x0c1026);
    }
    // Whole rock faces and an interrupted tide rim read clearly at 2x.
    pixelShape(c,{{1,226},{13,218},{31,227},{45,226},{58,240},{79,244},{89,252},
                  {75,256},{60,250},{44,249},{38,240},{22,242},{9,237},{0,238}},0x211d36);
    pixelShape(c,{{0,237},{22,242},{37,241},{44,249},{60,250},{76,257},{62,261},
                  {43,255},{26,256},{17,247},{0,248}},0x171a30);
    c.line(12,219,26,227,0x49324c);
    c.line(40,226,48,231,0x51354e);
    c.line(59,240,73,243,0x48334c);
    pixelShape(c,{{390,283},{416,271},{432,269},{444,257},{465,250},{480,240},
                  {480,258},{468,267},{452,268},{442,282},{425,282},{415,291}},0x1c1d37);
    c.line(432,268,442,258,0x443349);
    c.line(448,255,463,251,0x4f384d);
    for(int x : {9,31,60,82,104,123,443,463,478}) {
        int y=x<150?222+x/3:228+(480-x)/2;
        pine(c,r,x,y,r.range(45,80)+(x<70?43:0),0x0b0e23);
    }
}

// The lamp sweeps a fan of haze from above the sun down to the open water.
// It is foreshortened: the fan slows at both ends, as a rotating beam does
// when it faces or turns away from the viewer. One pass takes 14 seconds.
void beacon(Canvas c,double seconds) {
    const double lift=-9.-29.*wave(seconds*tau/28.); // degrees above the horizon
    const double a=lift*tau/360.;
    const float dx=float(std::cos(a)),dy=float(std::sin(a));
    for(int x=lampX-6;x>=0;--x) {
        const float s=float(lampX-x)/dx;
        const float fade=1.f-s/290.f;
        if(fade<=0) break;
        const int y=int(lampY-dy*s+.5f);
        // The fan stops widening where its edges already round to nothing.
        const int w=std::min(14,int(1.f+s*.085f));
        const float strength=.50f*fade*fade;
        for(int u=-w;u<=w;++u) {
            const float k=1.f-float(u*u)/float(w*w+1), glow=strength*k*k;
            if(glow>.004f) c.blend(x,y+u,0xfff0d0,glow);
        }
        c.blend(x,y,0xfffbe8,.34f*fade);
        if(w>2) { c.blend(x,y-1,0xfff6dc,.16f*fade); c.blend(x,y+1,0xfff6dc,.16f*fade); }
        // Where the fan reaches the water it lifts a broken lane of glitter.
        if(dy>0 && y>seaY+1 && x<290 && y<209+x/3) {
            const float f=wave(seconds*2.1+x*1.7)*wave(seconds*1.3+x*.37);
            if(f>.30f) {
                c.blend(x,y,0xfff3cf,f*fade*1.3f);
                c.blend(x,y+1,0xffd9a0,f*fade*.7f);
                c.blend(x,y+2,0xffd9a0,f*fade*.4f);
            }
        }
    }
}

} // namespace
// A lantern boat rides the swell. Its silhouette, lit rim, warm lamp and
// broken reflection are redrawn each frame over the cached water.
Spot harborBoat(double seconds) {
    return {196+int(wave(seconds*.047)*9.),237+int(wave(seconds*.83)*.6f+.6f)};
}
namespace {
void boat(Canvas c,double seconds) {
    constexpr Color hull=0x3a2547,keel=0x241a38,rim=0xffb488;
    const Spot p=harborBoat(seconds);
    const int x=p.x,y=p.y,lean=int(wave(seconds*.61+.8)*1.5f);
    for(int j=0;j<6;++j) {
        const float a=.30f-.045f*j;
        const int shift=int(wave(seconds*1.9+j*1.3)*1.4f);
        c.rect(x-4+shift+j/2,y+3+j,8-j,1,mix(c.get(x-4+shift+j/2,y+3+j),keel,a));
    }
    c.rect(x-4,y+2,8,1,keel);
    c.rect(x-6,y+1,12,1,hull);
    c.rect(x-5,y,10,1,rim);
    c.rect(x-6+lean,y-1,11,1,hull);
    c.dot(x-6+lean,y-2,rim); c.dot(x+4+lean,y-2,rim);
    c.rect(x+1,y-5,1,4,keel);
    c.rect(x+3,y-3,1,2,keel);
    glow(c,x+3,y-4,4,0xffb060,.30f);
    c.dot(x+3,y-4,0xffe9b4);
    for(int j=0;j<5;++j) {
        const float f=.5f-.08f*j;
        c.blend(x+3+int(wave(seconds*2.3+j)*1.2f),y+3+j,0xffd27a,f*(.62f+.38f*wave(seconds*3.1+j*1.7)));
    }
}

// A loose line of gulls returns along the upper sky, gliding and flapping.
void gulls(Canvas c,double seconds) {
    const double flight=std::fmod(seconds+9.,47.);
    if(flight>=30.) return;
    for(int i=0;i<4;++i) {
        const int x=500-int(flight*17.)-i*11+(i%2)*3,y=58-i*6+int(3*wave(flight*.7+i));
        if(x<-6 || x>486) continue;
        const int up=int(4*wave(seconds*5.2+i*1.9));
        c.line(x-3,y-up/2,x,y,0x3a1f45); c.line(x,y,x+3,y-up/2,0x3a1f45);
    }
}

void meteor(Canvas c,double seconds,Color color) {
    double time=std::fmod(seconds+1.5,21.);
    if(time>1.4) return;
    int x=332-int(time*98), y=18+int(time*39);
    for(int j=0;j<24;++j)
        c.blend(x+j,y-j*2/5,color,(1.f-j/24.f)*wave(time*2.244));
}

void harborFrame(Canvas c,double time,int density) {
    Rng rng{1709};
    for (int i=0;i<23;++i) {
        int x=rng.range(10,470), y=rng.range(6,85);
        star(c,x,y,0xffefda,.54f+.45f*wave(time*1.15+i*14.1));
    }
    meteor(c,time,0xffebbe);
    for(int i=0;i<46;++i) {
        int y=rng.range(179,256), x=sunX+rng.range(-35,35);
        const float swell=wave(time*.65+(y-179)*.14+i*.083);
        x=sunX+(x-sunX)*(66+y-179)/110+int(swell*3);
        const float a=(.30f+.22f*swell)*(1.f-(y-179)/108.f);
        const int n=rng.range(2,9);
        lightStroke(c,x,y,n,i%4==0 ? 1 : 0,i%3==0 ? 0xffe5a5 : 0xefaf7c,0xb96778,a);
    }
    glow(c,365,123,7,0xffdb7c,.31f+.26f*wave(time*1.22));
    beacon(c,time);
    boat(c,time);
    gulls(c,time);
    // The depth and phase of each firefly stay constant when density changes.
    for (int i=0;i<density*13/10;++i) {
        double phase=rng.unit()*tau, rate=.7+rng.unit();
        int x=int(std::fmod(rng.unit()*512+time*(1.9+rate),512.))-16;
        int y=302-int(std::fmod(rng.unit()*135+time*rate*2.6,135.));
        x+=int(5*wave(time*.68+phase));
        y+=int(3*wave(time*.57+phase));
        float f=.5f+.5f*wave(time*rate+phase);
        f*=std::clamp((y-169)/24.f,0.f,1.f);
        if (i%4==0) {
            glow(c,x,y,5,0xff8227,f*.47f);
            star(c,x,y,0xffc455,f);
        }
        c.blend(x,y,i%4?0xffc65f:0xffff98,f);
    }
}

} // namespace
// The star rafts sail the two spiral arms from the core to the rim and set
// out again. A wake samples the same path at earlier times, so it never
// separates from the lane the boat came from.
Spot tideRaft(double seconds,int lane) {
    const double q=std::fmod(seconds/150.+.17+lane*.53,1.), along=.06+.9*q;
    const double turn=along*6.5+seconds*(.034+.025*(1-along))+lane*3.141592653589793;
    const double r=9+204*along, dx=r*std::cos(turn);
    return {259+int(dx+.5),151+int(r*std::sin(turn)*.37-dx*.238+.5)};
}
namespace {
void raft(Canvas c,double seconds,int density,int lane) {
    const double q=std::fmod(seconds/150.+.17+lane*.53,1.), along=.06+.9*q;
    const double turn=along*6.5+seconds*(.034+.025*(1-along))+lane*3.141592653589793;
    // Fade at both ends of the run and pass behind the bright core.
    float fade=float(std::clamp(std::min(q*12.,(1.-q)*8.),0.,1.));
    fade*=float(std::clamp(1.-std::max(0.,-std::sin(turn))*(1.-(9+204*along)/70.),0.,1.));
    if(fade<=0.f) return;
    const Spot p=tideRaft(seconds,lane), behind=tideRaft(seconds-.5,lane);
    const int x=p.x,y=p.y,face=p.x>=behind.x?1:-1;
    const int wake=4+density/25;
    for(int k=1;k<=wake;++k) {
        const Spot s=tideRaft(seconds-k*(.5+k*.1),lane);
        const float a=fade*(1.f-float(k)/(wake+1.f))*(.6f+.4f*wave(seconds*3.1+k*1.9));
        const Color col=k%3?0xeaf8ff:0xffe2a6;
        c.blend(s.x,s.y,col,a*.85f);
        if(k<4) { c.blend(s.x-face,s.y+1,k%3?0x63eeff:0xffc070,a*.6f); c.blend(s.x,s.y+1,k%3?0xb9abff:0xffd27a,a*.4f); }
    }
    glow(c,x,y,7,0x8f7fff,.10f*fade);
    glow(c,x-face*3,y-3,4,0xffc070,.22f*fade);
    // Hull, tips, mast, sail and the stern lantern; the sail leads the lamp.
    for(int i=-2;i<=2;++i) c.blend(x+i,y+2,0x4a3b6b,fade);
    for(int i=-4;i<=4;++i) c.blend(x+i,y+1,0x6a578f,fade);
    for(int i=-3;i<=3;++i) c.blend(x+i,y,0xb9a7d6,fade);
    c.blend(x-face*4,y-1,0xe9ddc0,fade); c.blend(x+face*4,y-1,0xe9ddc0,fade);
    for(int j=-6;j<0;++j) c.blend(x,y+j,0xd8cdee,fade);
    for(int j=-6;j<=-3;++j) {
        c.blend(x+face,y+j,0xf6eed6,fade); c.blend(x+face*2,y+j,0xf6eed6,fade); c.blend(x+face*3,y+j,0xd9c9a8,fade);
    }
    c.blend(x-face*3,y-2,0x8a7aa8,fade);
    c.blend(x-face*3,y-3,0xffe6a6,fade);
}
// A dark field of stars and two interleaved spiral arms, tilted in projection.
void tideBase(Canvas c) {
    Rng rng{76239};
    for(int y=0;y<H;++y) for(int x=0;x<W;++x) {
        float dx=float(x-259), dy=float(y-151)+dx*.238f;
        float d=sq(dx/237.f)+sq(dy/83.f);
        Color col=mix(0x050814,0x21224b,sq(std::max(0.f,1.f-d)));
        float v=std::max(0.f,1.f-sq(dx/125.f)-sq(dy/40.f));
        c.dot(x,y,mix(col,0x10445f,v*v));
    }
    for(int i=0;i<720;++i) {
        int x=rng.range(0,W-1),y=rng.range(0,H-1);
        c.blend(x,y,0xbdcff9,.07f+.45f*sq(rng.unit()));
    }
    // Broad luminous bodies and offset shadow lanes give the two arms
    // mass. A second clustered pass adds filaments; empty gaps stay dark.
    for(int arm=0;arm<2;++arm) {
        for(int step=18;step<390;++step) {
            const float t=step/390.f;
            const double a=t*6.5+arm*tau*.5;
            const float r=10.f+202.f*t;
            const int dx=int(r*std::cos(a)), dy=int(r*std::sin(a)*.37-dx*.238);
            const float tail=1.f-std::max(0.f,t-.77f)/.23f;
            auto knot=[&](float center,float width) {
                return sq(std::max(0.f,1.f-sq((t-center)/width)));
            };
            const float clump=std::max({knot(.29f+arm*.07f,.10f),
                knot(.58f-arm*.05f,.13f),.60f*knot(.77f+arm*.03f,.09f)});
            const int spill=int((2.f+5.f*t)*wave(a*2.9+arm));
            const Color cold=arm?0x51419e:0x165e81;
            const Color bright=arm?0xa182d5:0x61c9c7;
            glow(c,259+dx,151+dy+spill,9+int(t*12+3.f*clump),cold,
                (.035f+.047f*clump)*tail);
            if(clump>.12f && step%2==0)
                glow(c,259+dx,151+dy+spill/2,3+int(t*6),bright,.10f*clump*tail);
            if(step%3==0 && t>.21f && t<.83f) {
                const int offset=3+int(t*5);
                glow(c,259+dx,151+dy+(arm?offset:-offset),4,0x0c132f,.05f*tail);
            }
        }
    }
    for(int i=0;i<3650;++i) {
        float t=rng.unit();
        double a=t*6.5+(i&1)*tau*.5+(.5-rng.unit())*(.22+.8*t);
        float rad=t*(196+rng.range(-17,16));
        int dx=int(rad*std::cos(a)), dy=int(rad*std::sin(a)*.37-dx*.238);
        int y=151+dy+rng.range(-9,9);
        const float strength=(.10f+.48f*sq(rng.unit()))*(1.f-t*.70f);
        c.blend(259+dx,y,(i&1)?0xad9bea:0x7cd9e5,strength);
        if(i%43==0 && t>.2f && t<.83f) {
            c.blend(260+dx,y,(i&1)?0xdab8f0:0x96f0ed,strength*.53f);
            c.blend(259+dx,y+1,(i&1)?0xceabe8:0x7ce7db,strength*.36f);
        }
    }
    glow(c,258,150,29,0xe7bf9b,.25f);
    glow(c,258,150,12,0xffdeb2,.68f);
    pixelShape(c,{{250,151},{254,148},{260,147},{266,148},{263,151},{257,153},{252,153}},0xe8c4a3);
    c.rect(255,150,7,1,0xffe6ba);
    c.rect(257,149,3,1,0xfff3d6);
    for (const auto& p : {PixelPoint{88,83},PixelPoint{151,198},PixelPoint{330,66},PixelPoint{390,187}}) {
        glow(c,p.x,p.y,5,0x87b9e3,.19f);
        star(c,p.x,p.y,0xd3e4f5,.66f);
    }
}
void tideFrame(Canvas c,double time,int density) {
    Rng rng{78274};
    for (int i=0;i<density*5;++i) {
        float t=rng.unit();
        double a=std::fmod(time*(.034+.025*(1-t)),tau)+t*6.5+(i&1)*tau*.5+rng.unit()*tau;
        float rad=(9+204*t)*(.93f+rng.unit()*.14f);
        int dx=int(rad*std::cos(a)), dy=int(rad*std::sin(a)*.37-dx*.238);
        int x=259+dx,y=151+dy+rng.range(-7,7);
        Color col=i%9==0?0xffddac:i%3?0x63eeff:0xb9abff;
        float f=.33f+.25f*wave(time*(.28+rng.unit()*.34)+i*13.4);
        if(i%28==0) { glow(c,x,y,4,col,.16f*f); star(c,x,y,col,f); }
        else c.blend(x,y,col,f);
    }
    // Pigment glints travel along the existing arms, not around a rigid ring.
    const int strokes=std::clamp(density/4,10,37);
    for(int i=0;i<strokes;++i) {
        const int arm=i%2;
        const double u=std::fmod(time*.020+((i/2)*.227+arm*.047),1.);
        const double a=u*6.5+arm*tau*.5;
        const double radius=12.+197.*u;
        const double ca=std::cos(a), sa=std::sin(a);
        const int dx=int(radius*ca);
        const int dy=int(radius*sa*.37-dx*.238);
        const double vx=197.*ca-6.5*radius*sa;
        const double vy=.37*(197.*sa+6.5*radius*ca)-.238*vx;
        const float fade=float(std::min({1.,u*8.,(1.-u)*5.}));
        for(int j=0;j<6;++j) {
            const int sx=259+dx+int(vx*j*.0011);
            const int sy=151+dy+int(vy*j*.0011);
            const float coat=fade*(j==0 || j==5 ? .15f : .34f);
            c.blend(sx,sy,arm ? 0xb5a1e7 : 0x8bdde3,coat);
            if(j==2 || j==3) c.blend(sx,sy+1,arm ? 0x75599b : 0x5298ad,coat*.38f);
        }
    }
    for(int i=0;i<36;++i) {
        int x=rng.range(0,W-1), y=rng.range(0,H-1);
        star(c,x,y,0xc1defb,.43f+.41f*wave(time*.67+i*6.88));
    }
    raft(c,time,density,0); raft(c,time,density,1);
    meteor(c,time,0x86e7ff);
}
template<class Surface,void (*Base)(Surface),void (*Animate)(Surface,double,int)>
constexpr SceneDef entry(const wchar_t* id,const wchar_t* name) {
    constexpr bool smooth=std::is_same_v<Surface,Smooth>;
    return {id,name,smooth,smooth?SW:W,smooth?SH:H,
        [](Color* pixels){ Base(Surface{pixels}); return true; },
        [](Color* pixels,double t,int density){ Animate(Surface{pixels},t,density); }};
}
constexpr SceneDef scenes[]{
    entry<Canvas,harborBase,harborFrame>(L"harbor",L"暮色灯塔"),
    entry<Canvas,snowBase,snowFrame>(L"snow",L"雪夜车站"),
    entry<Canvas,tideBase,tideFrame>(L"tide",L"星潮"),
    entry<Smooth,auroraBase,auroraFrame>(L"aurora",L"极光峡湾"),
    entry<Smooth,silkBase,silkFrame>(L"silk",L"流光绸带"),
    entry<Smooth,eclipseBase,eclipseFrame>(L"eclipse",L"日蚀星环"),
    entry<Smooth,koiBase,koiFrame>(L"koi",L"锦鲤荷塘"),
    {L"sect",L"云海仙宗",true,SectWidth,SectHeight,loadSect,sectFrame},
    entry<Canvas,moonvaleBase,moonvaleFrame>(L"moonvale",L"月隐仙阙"),
    entry<Canvas,wheatBase,wheatFrame>(L"wheatnight",L"麦浪星夜"),
    entry<Canvas,matrixRainBase,matrixRainFrame>(L"matrixrain",L"矩阵 · 代码雨"),
    entry<Canvas,matrixAlleyBase,matrixAlleyFrame>(L"matrixalley",L"矩阵 · 雨巷"),
    entry<Canvas,matrixGridBase,matrixGridFrame>(L"matrixgrid",L"矩阵 · 构造空间"),
    entry<Canvas,nightLaunchBase,nightLaunchFrame>(L"nightlaunch",L"海岸夜航"),
    entry<Smooth,signalsBase,signalsFrame>(L"signals",L"信号与系统"),
    {L"signals-silk",L"信号与系统 · 柔光",true,SW,SH,signalSilkBase,signalSilkFrame}
};
static_assert(sizeof(scenes)/sizeof(scenes[0])==sceneCount);
} // namespace

const SceneDef& sceneDef(Scene id) {
    return scenes[int(id)];
}
} // namespace drift
