#include "scenes.h"
#include "brush_motion.h"
#include "pixel_shapes.h"

namespace drift {
namespace {
constexpr double tau=6.283185307179586;
constexpr float controlTime=384.f;
double clockPhase(double t) {
    return std::isfinite(t) ? std::fmod(std::max(0.,t),controlTime) : 0.;
}
void disk(Canvas c,int cx,int cy,int rx,int ry,Color color) {
    for(int dy=-ry;dy<=ry;++dy) {
        const auto f=double(dy)/ry;
        const int w=int(rx*std::sqrt(std::max(0.,1.-f*f)));
        c.rect(cx-w,cy+dy,w*2+1,1,color);
    }
}
void blush(Canvas c,int cx,int cy,int rx,int ry,Color color,float alpha) {
    for(int dy=-ry;dy<=ry;++dy) {
        const float f=float(dy)/ry;
        for(int dx=-rx;dx<=rx;++dx) {
            const float q=float(dx)/rx;
            const float r=1.f-q*q-f*f;
            if(r>0) c.blend(cx+dx,cy+dy,color,r*r*alpha);
        }
    }
}
void wheatStem(Canvas c,int x,int y,int h,int lean,Color stalk,Color chaff,Color tip) {
    const int sx=x+lean,sy=y-h;
    c.line(x,y,sx,sy,stalk);
    if(h<5) { c.dot(sx,sy,tip); return; }
    c.line(sx,sy+2,sx-2,sy,chaff);
    c.line(sx,sy+1,sx+2,sy-2,chaff);
    c.line(sx,sy,sx-1,sy-3,tip);
}
bool pathAt(int x,int y) {
    const double p=std::clamp((y-157)/143.,0.,1.);
    const int center=321+int(94*p*p-51*p);
    const int span=2+int(38*p*p);
    return std::abs(x-center)<span;
}
void tower(Canvas c,int x,int bottom,int h,int span,Color iron,Color edge) {
    c.line(x-span,bottom,x,bottom-h,iron);
    c.line(x+span,bottom,x,bottom-h,edge);
    c.line(x,bottom-h-9,x,bottom-h,edge);
    for(int y=bottom-4;y>bottom-h+9;y-=12) {
        const int a=std::max(2,span*(y-(bottom-h))/h);
        c.line(x-a,y,x+a,y,iron);
        c.line(x-a,y,x+a-2,y-9,iron);
        c.line(x+a,y,x-a+2,y-9,edge);
    }
    c.dot(x,bottom-h-9,0xe7a06a);
}
} // namespace

void wheatBase(Canvas c) {
    constexpr int horizon=151;
    for(int y=0;y<H;++y) {
        const bool sky=y<horizon;
        const float t=sky ? float(y)/horizon : float(y-horizon)/(H-horizon);
        c.rect(0,y,W,1,sky ? mix(0x101d48,0x447387,t*t) : mix(0x60532f,0x533515,t));
    }
    // A quiet band of blue brush marks follows the wind toward the moon.
    for(int i=0;i<86;++i) {
        const double a=i*.087;
        const int x=285+int(86*std::cos(a)+i*.36);
        const int y=80+int(32*std::sin(a)+i*.19);
        lightStroke(c,x,y,4+i%6,i%4==0?-1:0,i%5?0x47669c:0x7393b0,0x34476e,.19f+.16f*float(.5+.5*std::sin(a*3.)));
    }
    blush(c,370,69,63,48,0xbb926b,.42f);
    disk(c,370,69,16,16,0xebbe6f);
    disk(c,367,66,12,12,0xffd792);
    c.rect(364,60,8,1,0xffe1a6);
    constexpr PixelPoint hillsFar[]={{0,155},{0,142},{27,137},{47,141},{83,130},{111,133},{145,122},
        {179,130},{210,124},{241,134},{269,127},{309,142},{339,134},{372,142},{407,127},{445,136},{480,125},{480,165}};
    constexpr PixelPoint hillsNear[]={{0,155},{35,149},{61,148},{92,142},{124,146},{157,137},
        {190,141},{225,135},{257,142},{290,144},{309,151},{344,146},{366,151},{399,143},{435,147},{480,140},{480,173},{0,171}};
    pixelShape(c,hillsFar,0x334d65);pixelShape(c,hillsNear,0x253f4b);
    pixelShape(c,{{0,171},{54,165},{102,168},{155,158},{212,165},{265,154},{307,164},
        {365,158},{420,165},{480,157},{480,188},{0,189}},0x786339);
    pixelShape(c,{{0,183},{62,174},{105,179},{160,169},{238,181},{276,170},{310,172},
        {354,161},{405,172},{480,164},{480,213},{0,214}},0x8d7139);
    pixelShape(c,{{0,207},{63,190},{111,196},{141,183},{204,193},{251,181},{310,181},
        {364,174},{406,186},{480,170},{480,239},{0,239}},0x9c7632);
    pixelShape(c,{{0,237},{65,218},{110,227},{169,205},{219,211},{260,199},{312,202},
        {370,187},{425,195},{480,180},{480,299},{0,299}},0x96713a);
    pixelShape(c,{{0,262},{54,248},{105,256},{159,241},{215,240},{258,230},{299,235},
        {335,224},{389,218},{439,210},{480,197},{480,299},{0,299}},0x79552b);
    pixelShape(c,{{0,285},{43,270},{87,280},{145,267},{204,266},{244,252},{290,258},
        {344,241},{403,238},{480,222},{480,300},{0,300}},0x61401f);
    for(int y=158;y<H;++y) {
        const double p=(y-157)/143.;
        const int center=321+int(94*p*p-51*p),span=2+int(38*p*p);
        c.rect(center-span,y,span*2,1,mix(0x625b52,0x443641,float(p)));
        c.dot(center-span-1,y,0xb28146);
        if((y*17+y*y)%13<3) {
            const int shift=(y*113)%(span+1);
            lightStroke(c,center-span+shift,y,std::min(8,span),0,0xa99176,0x716275,.27f);
        }
    }
    Rng rng{0x437a21};
    for(int i=0;i<2400;++i) {
        const int x=rng.range(0,W-1),y=rng.range(165,H-1);
        const int len=1+rng.range(0,2)+(y-166)/35;
        if(pathAt(x,y)||pathAt(x+len,y)||pathAt(x+len/2,y)) continue;
        const Color hi=i%5==0?0xd2a455:i%2?0xb58a44:0x523d29;
        lightStroke(c,x,y,len,i%5==0?-1:0,hi,0x946b3e,.22f+.24f*rng.unit());
    }
    // Deep cypress silhouette placed opposite the darker icon area.
    pixelShape(c,{{437,190},{435,171},{429,164},{429,151},{424,144},{427,133},
        {423,122},{427,109},{426,96},{431,83},{432,65},{440,82},{442,99},
        {446,114},{444,128},{450,141},{447,155},{450,169},{446,190}},0x13242d);
    pixelShape(c,{{436,173},{433,158},{434,144},{430,130},{432,117},{431,102},
        {435,86},{438,108},{437,124},{442,139},{440,154},{443,169}},0x28403c);
    c.line(442,157,440,186,0x2d3433);
    pixelShape(c,{{304,153},{316,145},{331,153},{330,165},{305,165}},0x293640);
    c.line(304,153,316,144,0x624d44);c.line(316,144,331,153,0x88614c);
    c.rect(316,156,4,6,0xdda45c);c.dot(317,157,0xffd18a);
    // Deliberately sparse brush marks where desktop icons usually sit.
    for(int i=0;i<90;++i) {
        const int x=rng.range(11,468),y=rng.range(8,117);
        if((x-370)*(x-370)+(y-69)*(y-69)<34*34) continue;
        c.blend(x,y,i%11?0x93a8c3:0xe0c893,i%11?.29f:.60f);
    }
}
void wheatFrame(Canvas c,double seconds,int density) {
    const double t=clockPhase(seconds);
    const double tWave=t*tau/12.;
    Rng seeds{0xf29ac1};
    const int count=std::clamp(density,25,175)*2;
    for(int i=0;i<count;++i) {
        const int x=seeds.range(38,W-4),y=seeds.range(175,H-1);
        const int h=2+(y-174)/14+seeds.range(0,3);
        if(pathAt(x,y)||pathAt(x+7,y-h)||pathAt(x-6,y-h)) continue;
        const double phase=tWave-x*.049+y*.036;
        const float gust=float(std::sin(phase)+.32*std::sin(2.*phase+.7));
        const int lean=2+int(gust*(1.f+h*.20f));
        wheatStem(c,x,y,h,lean,0x594127,0xb68c47,i%4==0?0xe6bb61:0xbb8f4a);
    }
    for(int i=0;i<32;++i) {
        const double arc=i*.148+tWave*.5;
        const double radius=22.+4.*(i%4);
        const int x=370+int(std::cos(arc)*radius),y=69+int(std::sin(arc)*radius*.83);
        const float a=.16f+.13f*float(.5+.5*std::sin(arc*2.));
        lightStroke(c,x,y,4,i%2?1:-1,i%4?0x9eb5c2:0xe5b975,0x607da3,a);
    }
    c.blend(317,159,0xffd18c,.40f+.16f*float(std::sin(tWave)));
}

void nightLaunchBase(Canvas c) {
    for(int y=0;y<H;++y)
        c.rect(0,y,W,1,y<249 ? mix(0x050d1c,0x1a2b40,float(y)/265.f) : mix(0x0c1d29,0x050b14,float(y-249)/51.f));
    blush(c,380,159,95,95,0x9a633f,.41f);
    Rng clouds{0x37ea9b};
    for(int i=0;i<117;++i) {
        const int x=clouds.range(128,502),y=clouds.range(208,247),rx=clouds.range(7,28),ry=clouds.range(3,12);
        const float a=.07f+.19f*std::max(0.f,1.f-std::abs(x-385)/155.f);
        blush(c,x,y,rx,ry,0x494650,a);
    }
    // Lift the smoke into a bank with lit rims and deep occluding cores.
    constexpr int bank[][5]{{302,239,29,11,0},{327,228,27,16,1},{347,217,23,19,2},
        {368,208,20,21,3},{393,210,22,20,3},{417,217,25,19,2},{446,213,26,19,2},
        {469,199,24,23,1},{480,181,16,19,1},{439,232,27,13,1},{373,234,31,14,1}};
    constexpr Color rim[]{0x242c3a,0x504354,0x835545,0xad7050};
    constexpr Color shade[]{0x192332,0x302b3a,0x493842,0x624237};
    for(const auto& l:bank) {
        disk(c,l[0],l[1],l[2],l[3],rim[l[4]]);
        disk(c,l[0]+2,l[1]+3,l[2],l[3]-2,shade[l[4]]);
        if(l[4]>1) {
            lightStroke(c,l[0]-l[2]/2,l[1]-l[3]+2,12,1,0xefad71,0xbd7955,.46f);
            lightStroke(c,l[0]-l[2]+2,l[1]-l[3]/2,8,-1,0xda925f,0x92595a,.40f);
        }
    }
    pixelShape(c,{{0,253},{69,250},{133,254},{177,251},{254,253},{311,250},{375,251},{480,247},
        {480,263},{329,263},{278,264},{212,260},{155,262},{90,258},{0,260}},0x080f19);
    pixelShape(c,{{0,281},{50,278},{121,282},{170,277},{224,282},{276,280},{338,283},
        {383,278},{432,279},{480,277},{480,300},{0,300}},0x060c15);
    for(int i=0;i<86;++i) {
        const int x=clouds.range(1,474),y=clouds.range(258,297);
        lightStroke(c,x,y,clouds.range(2,17),0,0x33475a,0x172838,.21f);
    }
    tower(c,327,248,102,10,0x182532,0x624a3a);
    tower(c,421,249,90,16,0x212532,0x966642);
    tower(c,294,251,75,7,0x202634,0x503e38);
    for(int y : {172,190,212}) {
        c.rect(406,y,32,3,0x18202a);c.rect(407,y,31,1,0x99694c);
        c.dot(405,y,0xfbb46b);
    }
    for(int i=0;i<18;++i){
        const int x=258+i*12+clouds.range(-3,3);
        c.dot(x,247+clouds.range(-2,2),i%3==0?0xf4a464:0x886049);
    }
    // An original silhouette: the current image's placement and flame palette,
    // not a copy of the user's private wallpaper, model or vehicle engineering.
    pixelShape(c,{{374,48},{379,38},{384,33},{390,39},{393,49},{392,113},
        {395,126},{373,126},{376,112}},0x1a2735);
    c.rect(379,53,9,61,0x4f5860);
    c.rect(389,53,3,61,0x1c2630);
    c.rect(377,54,2,55,0xa37c63);
    c.rect(379,56,2,50,0xaeb0a7);
    c.rect(376,71,16,4,0x202b36);
    c.rect(377,110,13,5,0x6d645d);
    c.rect(376,124,16,2,0xcb9169);
    c.line(382,38,377,50,0x8b95a1);
    c.dot(388,45,0x424b59);
}
void nightLaunchFrame(Canvas c,double seconds,int density) {
    const double t=clockPhase(seconds);
    const double phase=t*tau/6.;
    // Banked smoke curls low over the pad; the sky and horizon never flash.
    for(int i=0;i<17;++i) {
        const double q=(i*13%17)/17.;
        const int x=383+(i%2==0?1:-1)*(12+int(q*81))+int(4*std::sin(phase*.5+i));
        const int y=210+(i*7)%35+int(2*std::sin(phase+i*.8));
        blush(c,x,y,9+i%6,5+i%5,i%3?0x935c47:0xe5a361,.19f+.11f*float(std::sin(phase+i)));
    }
    for(int y=126;y<227;++y) {
        const float d=float(y-126)/101.f;
        const double pulse=phase-y*.19;
        const int x=384+int((1.+5.*d)*std::sin(pulse)*d);
        const int span=5+int(14*d+4*d*std::sin(pulse));
        for(int j=-span;j<=span;++j) {
            const float cross=1.f-float(std::abs(j))/span;
            const float a=cross*cross*(1.f-d*.69f);
            c.blend(x+j,y,0xffa456,a);
            if(cross>.56f && y<201) c.blend(x+j,y,0xffefc5,a*.83f);
        }
    }
    Rng dust{0x45b2351};
    const int n=std::clamp(density/4,8,38);
    for(int i=0;i<n;++i) {
        const float u=float(std::fmod(t/3.+dust.unit(),1.));
        const int direction=dust.range(-18,18);
        const int x=384+int(direction*u*2.2f);
        const int y=178+int(u*61.f);
        const float alpha=.56f*std::min(1.f,u*9.f)*(1.f-u);
        c.blend(x,y,0xffd490,alpha);
    }
    for(int i=0;i<20;++i) {
        const int y=258+i*2;
        const float f=float(.5+.5*std::sin(phase+(y-259)*.42));
        const int x=366+(i*17)%30+int((f-.5f)*14.f);
        lightStroke(c,x,y,5+i%10,i%5==0?1:0,0xf0a86e,0xad7658,.15f+.37f*f);
    }
}
} // namespace drift
