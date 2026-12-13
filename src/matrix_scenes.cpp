
#include "scenes.h"
#include "pixel_shapes.h"

namespace drift {
namespace {
constexpr Color deep=0x040b0a, mint=0x84e8b4;
constexpr double tau=6.283185307179586;
constexpr unsigned signs[]{
    0x7b5f,0x724f,0x5f6b,0x2ba7,0x7d2f,0x3e69,0x29fa,0x3dd2,
    0x75d7,0x175d,0x65b3,0x7d9d,0x3a7b,0x5aaf,0x73e9,0x6ad5
};
unsigned id(int x,int y,int salt) {
    unsigned h=unsigned(x)*0x9e3779b9u+unsigned(y)*0x85ebca6bu+unsigned(salt)*0xc2b2ae35u;
    h^=h>>16; h*=0x7feb352du; h^=h>>15; return h;
}
double cycle(double value,double period) {
    if(!std::isfinite(value)) return 0.;
    const double p=std::fmod(value,period);
    return p<0.?p+period:p;
}
// Wrap each lane at its own cycle, not all streams at a global time reset.
double phaseAt(double time,double speed,double period,double offset=0.) {
    return cycle(cycle(time,period/speed)*speed+offset,period);
}
void glyph(Canvas c,int x,int y,unsigned code,Color color,float alpha) {
    const auto bits=signs[code&15u];
    for(int r=0;r<5;++r) for(int j=0;j<3;++j)
        if(bits&(1u<<unsigned(r*3+j))) c.blend(x+j,y+r,color,alpha);
}
float ease(float x) { x=std::clamp(x,0.f,1.f); return x*x*(3.f-2.f*x); }

void rainColumn(Canvas c,int x,int start,int length,int stream,int limit,float gain) {
    for(int i=0;i<length;++i) {
        const int y=start-i*8;
        if(y<0 || y>limit) continue;
        const float t=1.f-float(i)/float(length);
        const Color col=i==0?0x9cf5c1: i<3?0x51c689:0x2b9e6e;
        glyph(c,x,y,id(stream,y/8,11),col,gain*t*t);
    }
}

void lightPool(Canvas c,int x,int y,int rx,int ry,Color color,float strength) {
    for(int j=-ry;j<=ry;++j) for(int k=-rx;k<=rx;++k) {
        const float u=float(k)/float(rx), v=float(j)/float(ry);
        const float a=std::max(0.f,1.f-u*u-v*v);
        if(a>0.f) c.blend(x+k,y+j,color,strength*a*a);
    }
}
void window(Canvas c,int x,int y,int w,int h,Color lit) {
    c.rect(x-1,y-1,w+2,h+2,0x05100f);
    c.rect(x,y,w,h,lit);
    if(h>4) c.rect(x,y+h/2,w,1,0x0e2924);
}
void pipe(Canvas c,int x,int top,int bottom) {
    c.line(x,top,x,bottom,0x1b3430);
    c.line(x+2,top+1,x+2,bottom,0x0a1516);
    for(int y=top+13;y<bottom;y+=21) c.rect(x-1,y,5,2,0x28423a);
}
constexpr int horizon=109, vanishing=291;
int gridY(float z) { return horizon+int(190.f*z*z); }
int gridHalf(float z) { return int(14.f+326.f*z); }
void gridRow(Canvas c,float z,Color tone,float strength) {
    const int y=gridY(z), half=gridHalf(z);
    const int left=std::max(0,vanishing-half), right=std::min(W,vanishing+half);
    for(int x=left;x<right;++x) {
        const float sx=float(x-vanishing)/float(half);
        if(x<125 && ((x/12)&1)) continue;
        const float edge=.48f+.52f*(1.f-std::abs(sx));
        c.blend(x,y,tone,strength*edge*(x<150?.40f:1.f));
    }
}
}

void matrixRainBase(Canvas c) {
    for(int y=0;y<H;++y) for(int x=0;x<W;++x) {
        const float dx=float(x-336)/250.f, dy=float(y-146)/195.f;
        const float l=std::max(0.f,1.f-dx*dx-dy*dy);
        const float haze=l*l*(x<150?.38f:1.f);
        c.dot(x,y,mix(deep,0x102f22,haze));
    }
    // A few separated streams peek through the mist at different depths.
    for(int col=0;col<49;++col) {
        const int x=5+col*10, start=int(id(col,2,7)%280u);
        if(x<155 && col%4!=0) continue;
        for(int i=0;i<6;++i) {
            const int y=start+i*9;
            glyph(c,x,y,id(col,i,27),0x2a6a4c,x<155?.13f:.21f);
        }
    }
    for(int x : {196,249,337,398,449}) {
        c.rect(x,0,1,H,0x0b211a);
        const int y=21+int(id(x,0,8)%243u);
        c.rect(x,y,1,18,0x1c4231);
        c.rect(x+2,y+3,5,1,0x254c39);
    }
}
void matrixRainFrame(Canvas c,double time,int density) {
    const int count=std::clamp(density,25,175);
    for(int col=0;col<56;++col) {
        const auto h=id(col,0,6);
        if(int((h>>8)%155u)>=count) continue;
        const int x=6+8*col+int(h&3u);
        const float gain=(x<154?.22f:.72f)*(col%4==0?1.f:.62f);
        const int length=7+int(h%9u);
        const double lane=H+8.*length+20.;
        const int y=int(phaseAt(time,12.+double(h%29u),lane,double((h>>12)%528u)));
        rainColumn(c,x,y,length,col,H-1,gain);
        // Tiny inward stroke, no whole-column brightness flash.
        if(x>190 && (h&15u)==3u) c.blend(x+1,y-1,mint,.38f);
    }
}

void matrixAlleyBase(Canvas c) {
    for(int y=0;y<H;++y) {
        const float t=y/float(H);
        c.rect(0,y,W,1,mix(0x060e11,0x1b302b,ease(t)));
    }
    // Facade masses leave a narrow mint-lit depth corridor.
    pixelShape(c,{{0,12},{91,26},{103,68},{148,79},{174,113},{212,133},{218,177},{85,300},{0,300}},0x081412);
    pixelShape(c,{{0,40},{62,47},{70,74},{102,82},{120,110},{153,116},{172,147},{173,203},{47,300},{0,300}},0x071110);
    pixelShape(c,{{480,8},{398,38},{391,81},{350,103},{333,134},{304,151},{300,178},{389,300},{480,300}},0x0a1919);
    pixelShape(c,{{480,48},{434,58},{419,81},{398,102},{381,141},{380,194},{453,300},{480,300}},0x101f20);
    pixelShape(c,{{0,300},{209,177},{299,177},{480,300}},0x101917);
    pixelShape(c,{{25,300},{215,181},{297,181},{467,300}},0x101c1d);
    pixelShape(c,{{127,300},{224,183},{287,183},{390,300}},0x102422);
    c.line(182,300,237,189,0x23372e);
    c.line(326,300,274,189,0x244139);
    c.line(380,300,292,189,0x1e3632);
    c.line(68,300,214,188,0x243731);
    // Local light pools reveal the sign wall, the arch and a stretch of wet
    // paving without lifting the full screen or flattening the silhouettes.
    lightPool(c,364,141,40,32,0x3b9270,.21f);
    lightPool(c,261,161,31,36,0x609f72,.19f);
    lightPool(c,267,218,34,41,0x569c77,.18f);
    lightPool(c,351,231,30,40,0x448764,.11f);
    c.line(390,81,359,107,0x1e3b31);
    c.line(418,82,397,111,0x1b3631);
    c.line(431,58,435,97,0x1b3430);
    c.line(450,53,450,84,0x152b28);
    c.line(392,116,390,159,0x24483b);
    c.line(443,176,480,187,0x284138);
    c.line(443,181,480,192,0x264035);
    c.rect(401,98,18,1,0x2a4a3d);
    c.rect(418,97,2,5,0x1f3a30);
    // Steel shutters, low windows and a freestanding passage at the vanishing point.
    for(int i=0;i<8;++i) {
        const int x=20+i*24;
        const int top=42+(i%3)*11+x/3;
        for(int y=top;y<151;y+=23) window(c,x,y,8+(i%3),6,i<4?0x122b24:0x16382d);
    }
    for(int i=0;i<6;++i) {
        const int x=332+i*24;
        const int top=110-i*11;
        for(int y=top;y<184;y+=21) window(c,x,y,9+(i%2)*4,7,i==3?0x356952:0x204137);
    }
    for(int y=157;y<207;y+=6) {
        c.line(27,y,92,y-11,0x1c2c26);
        c.line(410,y+8,463,y+17,0x203737);
    }
    pipe(c,179,104,208); pipe(c,375,94,229);
    c.rect(247,142,27,39,0x102f28);
    c.rect(251,146,19,35,0x214c3e);
    c.rect(255,148,12,33,0x0f2a28);
    c.rect(246,142,29,1,0x5c9c7a);
    c.line(249,146,249,179,0x41765e); c.line(272,146,272,179,0x376d58);
    c.rect(351,133,26,14,0x081c13);
    c.rect(352,134,24,1,0x347858); c.rect(352,145,24,1,0x275843);
    for(int j=0;j<4;++j) glyph(c,354+j*6,137,id(j,9,93),0x73c493,.72f);
    c.rect(192,139,2,19,0x42644e); c.rect(194,138,10,2,0x607e60);
    c.rect(202,140,6,2,0x7daf78);
    // Fragments of the passage and sign reflected on different wet paving stones.
    for(int i=0;i<37;++i) {
        const int y=185+i*3;
        const int x=(i%3==0?335:258)+int(id(i,9,7)%39u)-19;
        const int len=3+i/6+int(id(i,0,1)%9u);
        c.rect(x,y,len,1,mix(c.get(x,y),i%3==0?0x477c5d:0x32675b,.56f));
    }
}
void matrixAlleyFrame(Canvas c,double time,int density) {
    const int count=std::clamp(density,25,175)*34/100;
    // Wind moves rain only in the open channel, behind the nearer walls.
    for(int i=0;i<count;++i) {
        const unsigned h=id(i,2,24);
        const int y=int(phaseAt(time,45.+double(h%30u),328.,i*79.))-18;
        const int x=217+int((h>>8)%82u)+y/12;
        if(y<135 || y>258) continue;
        const int len=2+int((h>>18)&3u);
        for(int j=0;j<len;++j) c.blend(x+j/3,y+j,0x77b59c,.10f+float(j)*.026f);
    }
    const float lean=float(.55+.25*std::sin(phaseAt(time,.92,tau)));
    for(int j=0;j<4;++j) glyph(c,354+j*6,137,id(j,9,93),0x8bddab,.33f*lean);
    for(int i=0;i<12;++i) {
        const float a=float(phaseAt(time,.37,1.,i*.287));
        const int y=186+int(a*106), x=262+(i%3==1?69:0)+int(std::sin(phaseAt(time,1.7,tau,i*2.1))*a*8);
        const int width=4+int(a*18);
        for(int k=-width/2;k<=width/2;++k)
            if((k+i)%4!=0) c.blend(x+k,y,0x6eae88,.25f*a*(1.f-a)*lean);
    }
}

void matrixGridBase(Canvas c) {
    for(int y=0;y<H;++y) {
        const float dist=std::abs(y-horizon)/190.f;
        c.rect(0,y,W,1,mix(0x07100f,0x18332a,.48f*ease(1.f-dist)));
    }
    // The horizon is a silhouette of suspended data blocks, not a starfield.
    for(int i=0;i<20;++i) {
        const unsigned h=id(i,3,9);
        const int x=151+16*i, height=6+int(h%29u), w=4+int((h>>8)%10u);
        c.rect(x,horizon-height,w,height,0x102820);
        c.rect(x,horizon-height,w,1,0x25483a);
        if(i%3==1) c.rect(x+w/2,horizon-height+5,1,height/2,0x32674c);
    }
    for(int lane=-8;lane<=8;++lane) {
        const int start=vanishing+lane*2;
        const int goal=vanishing+lane*41;
        c.line(start,horizon,goal,H-1,lane%4==0?0x2d5641:0x1a382b);
    }
    for(int i=1;i<15;++i) {
        const float z=i/15.f;
        gridRow(c,z,0x386e50,.36f);
    }
    lightPool(c,vanishing,horizon,156,20,0x2a6c52,.24f);
    c.rect(125,horizon,339,1,0x315a44);
    c.rect(227,horizon-1,145,1,0x335744);
    constexpr PixelPoint anchors[]={{238,200},{343,199},{291,151},{332,131},{407,255}};
    for(const auto& a : anchors) {
        c.rect(a.x-4,a.y,9,1,0x4a775c);
        c.rect(a.x,a.y-4,1,9,0x4a775c);
        c.rect(a.x+5,a.y-3,5,1,0x304f3e);
    }
}
void matrixGridFrame(Canvas c,double time,int density) {
    const int rows=3+std::clamp(density,25,175)/40;
    for(int i=0;i<rows;++i) {
        const float a=float(phaseAt(time,.16,1.,double(i)/rows));
        gridRow(c,a,0x62ab7d,.18f*ease(a*6.f)*ease((1.f-a)*4.f));
    }
    // Each lane carries a pulse from the vanishing point down existing rails.
    for(int i=0;i<7;++i) {
        const float z=float(phaseAt(time,.09+(i%3)*.015,1.,i*.201));
        const float fade=ease(z*8.f)*ease((1.f-z)*6.f);
        const int lane=i-3+(i==0?-1:0);
        for(int k=0;k<5;++k) {
            const float tail=std::max(0.f,z-k*.013f);
            const int x=vanishing+lane*gridHalf(tail)/8, y=gridY(tail);
            c.blend(x,y,k==0?0xb4ebc1:0x6db38d,fade*(.69f-k*.12f));
            if(k==0) c.blend(x+1,y,0x8fccaa,.37f*fade);
        }
    }
}
} // namespace drift
