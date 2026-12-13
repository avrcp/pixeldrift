#include "scenes.h"
#include <cmath>
#include <algorithm>

namespace drift {
namespace {
struct SnowPoint { int x; int y; };

template <int N>
void snowRidge(Canvas c, const SnowPoint (&p)[N], Color color, int bottom = 299) {
    for (int i = 0; i < N - 1; ++i) {
        const int span = p[i + 1].x - p[i].x;
        for (int x = p[i].x; x < p[i + 1].x; ++x) {
            const int y = p[i].y + (p[i + 1].y - p[i].y) * (x - p[i].x) / span;
            c.rect(x, y, 1, bottom - y + 1, color);
        }
    }
}

void snowPine(Canvas c, int x, int y, int h, bool near) {
    const Color dark = near ? 0x172b3bu : 0x253d51u;
    const Color snow = near ? 0x7196acu : 0x607f9au;
    c.rect(x - 1, y - h + 5, 3, h - 5, dark);
    for (int j = 0; j < 5; ++j) {
        const int yy = y - h + 3 + j * h / 7;
        const int w = 3 + j * h / 10;
        for (int k = 0; k < h / 5; ++k) {
            const int half = std::min(w, 1 + k * 2);
            c.rect(x - half, yy + k, half * 2 + 1, 1, dark);
        }
        c.line(x - w + 2, yy + h / 5 - 2, x - 1, yy + 1, snow);
        c.line(x, yy + 1, x + w - 1, yy + h / 5 - 2, snow);
    }
}

float snowWave(double seconds, float phase) {
    return static_cast<float>(std::sin(seconds + static_cast<double>(phase)));
}

// Night train livery. u runs back from the nose and v rises from the near rail.
constexpr Color ink=0x0b141cu, body=0x27405au, band=0x7d9cb0u, carRoof=0x16232fu, pane=0xffd98au;
constexpr int railToRoof=26, hoodTop=21;
struct Train {
    Canvas c;
    int nose;
    int rail(int x) const { return 269-x/21; }
    void dot(int u,int v,Color col) const { c.dot(nose-u,rail(nose-u)-v,col); }
    void span(int u,int end,int v,Color col) const { for(int i=u;i<=end;++i) dot(i,v,col); }
    void riser(int u,int v,int top,Color col) const { for(int j=v;j<=top;++j) dot(u,j,col); }
    void block(int u,int end,int v,int top,Color col) const { for(int i=u;i<=end;++i) riser(i,v,top,col); }
    void blend(int u,int v,Color col,float alpha) const { c.blend(nose-u,rail(nose-u)-v,col,alpha); }
    void wash(int u,Color col,float alpha) const {
        for(int i=u-3;i<=u+3;++i) for(int j=2;j<=7;++j) c.blend(nose-i,rail(nose-i)+j,col,alpha*(1.f-j/9.f));
    }
};
void halo(Canvas c,int x,int y,int radius,Color col,float strength) {
    for(int j=-radius;j<=radius;++j) for(int i=-radius;i<=radius;++i) {
        const float d=float(i*i+j*j)/float(radius*radius);
        if(d<1.f) c.blend(x+i,y+j,col,strength*(1.f-d)*(1.f-d));
    }
}
// Bogie offsets are shared by the powder so every wheel throws its own snow.
void bogies(const Train& t,int u,int length) {
    t.block(u,u+length,6,8,ink);
    for(int b:{9,length-17}) {
        t.block(u+b,u+b+7,3,6,ink);
        for(int w:{0,4}) {
            t.block(u+b+w+1,u+b+w+2,0,3,0x1c2832u);
            t.dot(u+b+w+1,3,0x51697au); t.dot(u+b+w+2,3,0x51697au);
            t.dot(u+b+w+1,0,0x51697au); t.dot(u+b+w+2,0,0x51697au);
        }
    }
}
// A lit pane with its frame, mullion and the warm spill under the rails.
void window(const Train& t,int a,bool curtain) {
    t.block(a-1,a+7,13,21,0x101a24u);
    t.block(a,a+6,14,20,curtain?0xa8783eu:pane);
    t.span(a,a+6,14,curtain?0xc79252u:0xffe9b6u);
    if(!curtain) t.span(a,a+6,19,0xe9ad62u);
    t.riser(a+3,14,20,0x101a24u);
    t.wash(a+3,0xffc98au,curtain?.05f:.11f);
}

void carriage(const Train& t,int u,int length,int cars) {
    bogies(t,u,length);
    t.block(u,u+length,9,railToRoof-4,body);
    t.span(u,u+length,10,band); t.span(u,u+length,11,0x4f7086u);
    t.span(u,u+length,railToRoof-3,0x3d5a72u);
    t.span(u,u+length,railToRoof-2,carRoof); t.span(u,u+length,railToRoof-1,carRoof);
    // Snow rides the roof and breaks where the wind scours it.
    for(int i=u+2;i<u+length-2;++i) if((i*7+cars*3)%9) t.dot(i,railToRoof,0xc9d6dcu);
    // The odd drawn curtain and a passenger reading late.
    Rng rng{941u+unsigned(cars*7919)};
    for(int a=u+8;a<u+length-9;a+=12) {
        const bool curtain=rng.range(0,4)==0, reader=!curtain && rng.range(0,2)==0;
        window(t,a,curtain);
        if(reader) t.block(a+1+rng.range(0,3),a+2+rng.range(0,3),16,20,0x3a2a2cu);
    }
    t.block(u,u+length,railToRoof-14,railToRoof-12,0x1b2d40u);
}

void locomotive(const Train& t) {
    constexpr int length=62, cab=20;
    bogies(t,0,length);
    // A long low hood trails the tall cab: the silhouette of a small diesel.
    t.block(cab,length,9,hoodTop-2,body);
    t.span(cab,length,10,band); t.span(0,length,11,0x4f7086u);
    t.span(cab,length,hoodTop-1,0x3d5a72u); t.span(cab,length,hoodTop,carRoof);
    for(int i=cab+2;i<length-2;++i) if((i*5)%8) t.dot(i,hoodTop+1,0xc9d6dcu);
    for(int v=9;v<=railToRoof-4;++v) t.span(std::max(0,(v-14)/3),cab,v,body);
    t.span(0,cab,10,band); t.span(0,cab,railToRoof-3,0x3d5a72u);
    t.span(0,cab,railToRoof-2,carRoof); t.span(0,cab,railToRoof-1,carRoof);
    for(int i=2;i<cab-1;++i) if(i%4) t.dot(i,railToRoof,0xc9d6dcu);
    // Louvres on the hood, the exhaust stack and the cab roof marker.
    for(int i=cab+6;i<length-6;i+=5) t.block(i,i+2,13,17,0x1b2d40u);
    t.block(26,27,hoodTop+1,hoodTop+2,ink); t.dot(26,hoodTop+3,0x2b3a48u);
    t.dot(1,railToRoof-2,0xff6a5au);
    // Warning panel, twin lamps and the raked windscreen.
    t.block(0,1,9,13,0xe8c15au);
    t.block(0,0,10,10,0xfffff0u); t.block(0,0,12,12,0xfffff0u);
    t.block(1,2,15,21,0x101a24u); t.dot(2,16,0xbfe3f0u); t.dot(2,17,0xbfe3f0u);
    window(t,4,false); window(t,12,false);
}

void train(Canvas c,int nose,double seconds) {
    const Train t{c,nose};
    const float flick=float(.5+.5*snowWave(seconds*9.,0.f));
    // The headlamp fans along the ballast and lifts the snow ahead of it.
    for(int s=2;s<124;++s) {
        const int x=nose+s;
        if(x<0) continue;
        if(x>=W) break;
        const float fade=1.f-s/124.f;
        const int half=int(3+s*.16f);
        for(int j=-half;j<=half;++j) {
            const float k=1.f-float(j*j)/float(half*half+1);
            c.blend(x,t.rail(x)-3+j,0xfff6d8,.72f*fade*fade*k*k);
        }
    }
    // Every wheel throws powder that curls up and settles along the train.
    for(int car:{0,65,138}) for(int b:{9,car?53:45}) for(int w:{1,2,5,6}) {
        const int wheel=car+b+w;
        for(int k=0;k<3;++k) {
            const float a=float(std::fmod(seconds*2.4+wheel*.31+k*.33,1.));
            const float lift=float(std::sin(a*3.14159265));
            t.blend(wheel+int(a*(7.+k*5.)),1+int(lift*(1+k)-a*a*2.),0xf4f9fbu,(1.f-a)*(.9f-.2f*k));
        }
    }
    // Diesel exhaust is left behind in the cold air.
    Rng rng{5150u};
    for(int i=0;i<9;++i) {
        const float a=float(std::fmod(seconds*.8+i/9.,1.));
        const int u=26+int(a*(86.+14.*rng.unit()));
        const int v=hoodTop+3+int(a*20.+std::sin(a*6.+i)*1.5f);
        const int r=1+int(a*3.6f);
        const Color col=mix(0x7c8c9au,0xd5e0e6u,a);
        const float alpha=(1.f-a)*.62f*std::min(1.f,6.f*a);
        for(int j=-r;j<=r;++j) for(int k=-r;k<=r;++k)
            if(k*k*4<=r*r*4-j*j*3) t.blend(u+k,v+j,col,alpha);
    }
    carriage(t,138,70,2);
    carriage(t,65,70,1);
    locomotive(t);
    // Couplings close the gaps between the three cars.
    for(int gap:{62,135}) t.block(gap,gap+2,9,19,0x060b10u);
    // A red tail lamp closes the train.
    t.block(206,207,11,12,0xff5a4au);
    halo(c,nose-206,t.rail(nose-206)-11,5,0xff5a4a,.20f*flick);
    // The headlamp outshines its own beam.
    halo(c,nose,t.rail(nose)-11,7,0xfff4d0,.42f+.16f*flick);
}
}

int stationTrain(double seconds) {
    // A three-car express crosses every 52 seconds; the first one is at 8 s.
    const double local=std::fmod(seconds,52.)-8.;
    const double nose=-24.+92.*local;
    return nose>-24. && nose<690. ? int(nose+.5) : -1000;
}

void snowBase(Canvas c) {
    // Large quiet sky leaves room for desktop icons; the station anchors the right.
    for (int y = 0; y < 300; ++y) {
        const float t = static_cast<float>(y) / 299.0f;
        c.rect(0, y, 480, 1, mix(0x081626u, 0x56718au, t));
    }
    Rng stars{43219u};
    for (int i = 0; i < 100; ++i) {
        const int x = stars.range(4, 475);
        const int y = stars.range(7, 118);
        const Color shade = stars.range(0, 4) == 0 ? 0x8195b2u : 0x405570u;
        c.dot(x, y, shade);
    }
    // Crescent and a diffuse, stepped halo.
    for(int y=-38;y<=38;++y) for(int x=-38;x<=38;++x) {
        int d=x*x+y*y;
        if(d<1444) c.blend(397+x,60+y,0x82cbff,.025f*(8-d/181));
        if(d<=196 && (x-6)*(x-6)+(y+4)*(y+4)>153)
            c.dot(397+x,60+y,d>169?0xb5d7e0:0xe3eff2);
    }

    const SnowPoint far[] = {{0,139},{29,128},{43,133},{74,110},{91,119},{120,88},
        {142,111},{160,98},{184,121},{203,108},{231,129},{264,103},{292,124},
        {321,94},{347,118},{374,99},{405,126},{439,109},{480,133}};
    snowRidge(c, far, 0x41566fu);
    const SnowPoint middle[] = {{0,170},{28,157},{53,167},{84,143},{105,149},{138,126},
        {163,148},{184,132},{205,153},{236,136},{265,151},{291,140},{319,158},
        {349,145},{379,161},{410,143},{441,160},{480,150}};
    snowRidge(c, middle, 0x30475fu);
    // Broken, angular snow seams describe the slopes without outlining them all.
    c.line(96,118,120,90,0x698097u); c.line(120,90,136,108,0x5a718bu);
    c.line(121,92,113,113,0x7890a4u); c.line(113,113,101,125,0x526e88u);
    c.line(150,111,160,100,0x5c7690u); c.line(160,100,179,121,0x58728bu);
    c.line(307,111,321,96,0x6c8297u); c.line(321,96,337,115,0x60788fu);
    c.line(357,116,374,101,0x5b758fu); c.line(374,101,385,117,0x566f87u);
    c.line(120,144,138,128,0x5e7c95u); c.line(138,128,149,143,0x53728bu);
    c.line(176,143,184,134,0x54758eu);

    const SnowPoint forest[] = {{0,192},{42,183},{81,187},{121,175},{166,184},
        {207,176},{252,187},{291,176},{336,185},{379,178},{424,183},{480,172}};
    snowRidge(c, forest, 0x243e53u);
    Rng trees{1256u};
    for (int x = 4; x < 478; x += trees.range(8, 16))
        snowPine(c, x, trees.range(190, 202), trees.range(13, 29), false);

    const SnowPoint field[] = {{0,218},{52,213},{109,217},{169,207},{220,211},
        {266,205},{314,213},{368,206},{425,212},{480,204}};
    snowRidge(c, field, 0x68859au);
    c.line(0,225,165,216,0x7993a7u);
    c.line(19,232,177,222,0x5b798fu);
    c.line(162,222,266,218,0x7892a6u);
    c.line(15,241,134,233,0x829bacu);
    // Receding fence and power line give the snowy valley a human scale.
    for (int x = 26; x < 286; x += 24) {
        const int y = 220 - x / 29;
        c.rect(x,y-8,2,12,0x3a5367u);
        c.dot(x,y-9,0x9ab0bbu);
    }
    c.line(26,216,270,207,0x405c72u);
    c.line(26,221,270,212,0x526c80u);

    // Platform, foundation and its snow lip.
    c.rect(263,225,190,15,0x283e50u);
    c.rect(259,222,199,4,0x9eb4bfu);
    c.rect(261,226,195,2,0x647f90u);
    for (int x = 265; x < 453; x += 15) c.rect(x,231,11,1,0x344c5du);
    c.rect(330,236,35,3,0x415e73u);
    c.rect(325,239,45,3,0x728d9fu);
    c.rect(321,242,53,2,0x8ca5b4u);

    // Timber station: lit panes behind thick dark beams.
    c.rect(315,175,107,47,0x705d50u);
    c.rect(317,178,103,42,0x625449u);
    for (int y=181; y<220; y+=5) c.rect(317,y,102,1,0x544b44u);
    c.rect(320,182,29,30,0x332f2fu);
    c.rect(323,185,23,24,0xd89952u);
    c.rect(324,185,21,4,0xf2bd70u);
    c.rect(324,199,21,9,0xe6a858u);
    c.rect(333,185,2,24,0x685039u);
    c.rect(323,196,23,2,0x6a5038u);
    c.rect(320,212,30,3,0x353b3du);
    c.rect(357,180,22,42,0x30363au);
    c.rect(360,184,16,24,0xc38a4cu);
    c.rect(361,185,14,4,0xf1bc70u);
    c.rect(367,184,2,24,0x62503eu);
    c.rect(360,195,16,2,0x65513du);
    c.rect(360,211,16,8,0x695749u);
    c.dot(374,212,0xd2af77u);
    c.rect(387,183,27,27,0x343432u);
    c.rect(390,186,21,21,0xe0a15du);
    c.rect(391,186,19,4,0xf5c17au);
    c.rect(399,186,2,21,0x72553bu);
    c.rect(390,196,21,2,0x72553bu);
    c.rect(387,211,28,3,0x383c3bu);
    c.rect(315,176,4,46,0x3c4140u);
    c.rect(351,176,4,46,0x41423du);
    c.rect(416,175,5,47,0x3d403du);
    c.rect(315,218,107,4,0x394446u);

    const SnowPoint roof[] = {{304,174},{316,160},{405,155},{435,173},{436,179}};
    snowRidge(c, roof, 0x253b4au,179);
    c.line(306,172,317,159,0xc2cfd0u);
    c.line(317,159,405,154,0xc2cfd0u);
    c.line(405,154,435,171,0xb5c5cau);
    c.line(307,174,318,161,0x93aebcu);
    c.line(318,161,405,156,0xa5bac3u);
    c.line(406,157,432,172,0x90a9b8u);
    c.rect(304,176,132,3,0x1c303fu);
    c.rect(310,174,121,2,0x687e88u);
    c.rect(391,145,8,11,0x3e4b50u);
    c.rect(389,143,12,3,0xa3b7c1u);
    c.rect(391,146,8,2,0x738996u);

    // Open shelter and a small warm platform lantern.
    c.rect(270,190,3,31,0x304653u);
    c.rect(306,185,3,37,0x304653u);
    c.line(264,190,315,183,0xb1c3cbu);
    c.line(264,191,315,184,0x9cb2bfu);
    c.line(265,194,313,187,0x263d4fu);
    c.rect(279,209,23,3,0x776950u);
    c.rect(282,212,2,9,0x3c4849u);
    c.rect(297,212,2,9,0x3c4849u);
    c.rect(279,205,23,3,0x665c4bu);
    c.rect(444,179,2,43,0x263e4eu);
    c.line(439,180,451,180,0x2a3a44u);
    c.rect(440,182,10,12,0x2a3a44u);
    c.rect(442,184,6,8,0xffcb7eu);
    c.rect(443,185,4,6,0xffdf9cu);
    c.rect(439,194,12,2,0x263b49u);
    c.rect(441,178,8,2,0xadc1c9u);
    c.line(437,222,452,222,0xc3b192u);
    c.line(430,224,456,224,0x9b9b93u);
    // Warm reflected light breaks into thin pixels on the platform snow.
    c.rect(324,220,20,2,0xc0ad8cu);
    c.rect(359,220,18,2,0xc7ae83u);
    c.rect(391,220,19,2,0xc8ae87u);
    c.rect(329,228,13,1,0x888d85u);
    c.rect(394,228,11,1,0x8d9188u);

    // Telegraph poles and sagging wire: one clear dark silhouette.
    c.rect(235,160,3,69,0x283e50u);
    c.rect(227,166,19,2,0x2b4254u);
    c.rect(229,162,2,4,0x8aa7b9u);
    c.rect(241,162,2,4,0x8aa7b9u);
    c.rect(471,143,3,80,0x233b4cu);
    c.rect(461,149,20,2,0x283e50u);
    c.line(0,150,73,165,0x294055u);
    c.line(73,165,151,172,0x294055u);
    c.line(151,172,236,164,0x294055u);
    c.line(236,164,309,170,0x294055u);
    c.line(309,170,387,166,0x294055u);
    c.line(387,166,472,147,0x294055u);

    // Two rails cut a shallow diagonal across the foreground.
    for (int x=0; x<480; x+=13) {
        const int y=261-x/21;
        c.line(x,y-1,x+7,y+10,0x344f65u);
        c.line(x,y,x+7,y+11,0x3d5a70u);
    }
    c.line(0,258,479,236,0x253e53u);
    c.line(0,257,479,235,0x93adbeu);
    c.line(0,270,479,245,0x20394du);
    c.line(0,269,479,244,0xa1b8c6u);
    const SnowPoint bank[] = {{0,283},{39,278},{84,280},{126,273},{169,277},
        {207,269},{258,271},{302,263},{355,266},{401,258},{442,260},{480,255}};
    snowRidge(c, bank, 0x91aabbu);
    const SnowPoint front[] = {{0,293},{46,287},{84,291},{133,284},{182,289},
        {222,282},{270,286},{319,278},{369,282},{420,276},{480,280}};
    snowRidge(c, front, 0x7b98aeu);
    c.line(3,283,38,279,0xb0c2cbu);
    c.line(128,274,165,278,0xaac0ccu);
    c.line(305,264,349,267,0xadc2cdu);
    c.line(403,259,438,261,0xb6c7ceu);
    for(int x : {334,367,400,445}) {
        int y=x==445?188:197;
        int radius=x==445?16:26;
        for(int j=-radius;j<=radius;++j) for(int i=-radius;i<=radius;++i) {
            float f=1.f-float(i*i+j*j)/float(radius*radius);
            if(f>0.f) c.blend(x+i,y+j,0xffb858,f*f*(x==445?.42f:.24f));
        }
    }
    snowPine(c,462,273,63,true);
    snowPine(c,479,282,45,true);
    // Isolated near-field grasses under tiny caps of snow.
    for (int x : {35, 92, 197, 282, 386}) {
        const int y=287-x/35;
        c.line(x,y,x-3,y-7,0x496477u);
        c.line(x,y,x+2,y-9,0x496477u);
        c.line(x-4,y-7,x-1,y-7,0xb3c6d0u);
    }
}

void snowFrame(Canvas c, double seconds, int density) {
    for(int i=0;i<16;++i) {
        float a=float(std::fmod(seconds*.13+i/16.,1.));
        int x=395+int(28*a+std::sin(a*9.+seconds*.47)*a*5);
        int y=142-int(36*a);
        int w=1+int(a*5);
        for(int j=-w;j<=w;++j)
            c.blend(x+j,y,0xd3e3ef,.32f*(1.f-a));
    }
    Rng flakes{85621u};
    const int count = std::clamp(density, 25, 175) * 150 / 100;
    for (int i=0; i<count; ++i) {
        const float x0=flakes.unit()*520.0f;
        const float y0=flakes.unit()*324.0f;
        const float depth=flakes.unit();
        const float speed=5.0f+depth*12.0f;
        const float phase=flakes.unit()*6.2831853f;
        const double fall=std::fmod(static_cast<double>(y0)+seconds*speed,324.0);
        const double wind=std::fmod(static_cast<double>(x0)+seconds*(1.4+depth*2.5),520.0);
        const int y=static_cast<int>(fall)-12;
        const int x=static_cast<int>(wind+static_cast<double>(snowWave(seconds*0.32,phase))*4.0)-20;
        const Color color=depth>0.68f ? 0xc8d7dfu : 0x7b9bb3u;
        c.dot(x,y,color);
        if (depth>0.88f) {
            c.dot(x,y+1,0xadc6d4u);
            c.dot(x+1,y,0x9db8cbu);
        }
    }
    const int nose=stationTrain(seconds);
    if(nose>-1000) {
        train(c,nose,seconds);
        // The near pine stands in front of the running line.
        if(nose>222) { snowPine(c,462,273,63,true); snowPine(c,479,282,45,true); }
    }
    for(int i=0;i<9;++i) {
        const int x=47+i*43;
        const int y=19+(i*31)%71;
        const float pulse=(snowWave(seconds*0.7,static_cast<float>(i)*1.7f)+1.0f)*0.5f;
        c.blend(x,y,0xc0d0dbu,0.15f+pulse*0.5f);
    }
    const float lamp=0.65f+snowWave(seconds*1.4,0.0f)*0.035f;
    c.blend(444,187,0xffecc0u,lamp);
    c.blend(445,187,0xffecc0u,lamp);
}
}
