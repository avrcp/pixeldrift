#include "smooth.h"
#include <array>

namespace drift {
namespace {
constexpr double tau=6.283185307179586;
float sq(float f){return f*f;}
float sat(float f){return std::clamp(f,0.f,1.f);}
float sn(double t){return float(std::sin(t));}
float cs(double t){return float(std::cos(t));}

void leaf(Smooth c,int cx,int cy,int radius,float rot,bool golden) {
    const float r=float(radius);
    const Color shade=golden?0x374f29:0x115040,lit=golden?0x9caa52:0x479d62;
    const float tx=cs(rot),ty=sn(rot);
    for(int j=-radius-4;j<=radius+12;++j) for(int i=-radius-8;i<=radius+8;++i) {
        float x=i/r,y=j/(r*.87f);
        float angle=std::atan2(y,x);
        float rim=1.f+.025f*sn(angle*5+rot)+.014f*sn(angle*11+rot)+.012f*sn(19*angle-rot);
        float d=std::sqrt(x*x+y*y);
        float cut=std::abs(y*tx-x*ty)-.16f*(x*tx+y*ty);
        float cover=sat((rim-d)*r+.5f)*sat(cut*r+.5f);
        int px=cx+i,py=cy+j;
        if(cover<1.f) c.blend(px,py,0x02191b,.69f*sat((1.f-x*x-sq(y-.13f))*6.f));
        if(cover==0.f) continue;
        float vein=std::abs(sn(10*angle+.56f*sn(3*angle)+d*.47f));
        float l=.4f-.23f*y+.14f*x+.08f*sn(angle*6+d*.3);
        l+=.24f*sat(1.f-vein*(3.f+d*12.f))+.14f*(1.f-d);
        Color col=mix(shade,lit,l);
        col=mix(col,0xd5d684,sat((d-rim)*r+1.8f)*(.34f-.19f*y));
        c.blend(px,py,col,cover);
    }
    c.glow(float(cx),float(cy),r*.12f,0xe8db7e,.46f);
    if(r>29) {
        float x=cx-r*.36f,y=cy-r*.31f;
        c.glow(x,y+1.f,4.f,0x08261c,.7f);
        c.glow(x,y,3.2f,0xa4f7c8,.75f);
        c.point(x-.6f,y-1.f,0xffffe0);
    }
}

void lotus(Smooth c,int x,int y,float scale) {
    c.glow(float(x),float(y)+6,42*scale,0x011518,.78f);
    for(int layer=0;layer<3;++layer) {
        int count=11-2*layer;
        for(int k=0;k<count;++k) {
            double a=tau*k/count+layer*.89;
            float dx=cs(a),dy=sn(a);
            float len=scale*(32.f-7*layer)*(1.f+.1f*sn(k*31.));
            for(int j=-38;j<38;++j) for(int i=-38;i<38;++i) {
                float v=(dx*i+dy*j*1.35f)/len;
                if(v<0.f || v>1.f) continue;
                float b=std::abs(-dy*i+dx*j*1.35f);
                float w=.24f*len*sn(3.14159265*v);
                float alpha=sat(w+.4f-b);
                Color tip=mix(0xf7afaa,0xffebe0,layer*.38f);
                Color hue=mix(0xbd4961,tip,sat(v+.24f));
                if(b<.8f) hue=mix(hue,0xffefe3,.25f);
                c.blend(x+i,y+j,hue,alpha);
            }
        }
    }
    c.glow(float(x),float(y),8*scale,0xffb63f,1.f);
    for(int i=0;i<16;++i) c.point(x+cs(i*2.4)*5*scale,y+sn(i*2.4)*4*scale,0xffec93);
}

struct Section { float mid,half,tail; };
struct Mark { float x,y,rx,ry; Color color; };
constexpr Color vermilion=0xe94c20, amber=0xffab39, ink=0x253246;
constexpr Mark spots[][7]{
    {{.097f,.01f,.073f,.072f,vermilion},{.28f,-.045f,.084f,.078f,vermilion},
     {.38f,.022f,.068f,.089f,vermilion},{.532f,.043f,.072f,.058f,vermilion},
     {.65f,-.021f,.066f,.042f,vermilion},{.735f,.018f,.03f,.016f,vermilion},{.26f,.082f,.049f,.03f,vermilion}},
    {{.07f,.005f,.063f,.048f,amber},{.195f,-.038f,.052f,.062f,ink},
     {.33f,.0f,.096f,.08f,vermilion},{.39f,.065f,.083f,.045f,ink},
     {.44f,-.062f,.082f,.052f,ink},{.55f,.05f,.066f,.062f,vermilion},{.665f,.0f,.049f,.016f,ink}},
    {{.075f,.033f,.067f,.052f,0xffd471},{.126f,-.029f,.065f,.05f,0xffd471},
     {.26f,-.043f,.086f,.07f,amber},{.41f,.062f,.115f,.08f,amber},
     {.55f,.006f,.08f,.06f,0xffdd85},{.61f,-.02f,.07f,.036f,amber},{.7f,.0f,.06f,.02f,amber}}
};

void fish(Smooth c,double seconds,int id,float length,double phase) {
    // The spine follows a travelling wave with most of the bending at the tail.
    double a=phase+seconds*.155+.11*std::sin(phase*2+seconds*.34);
    float rx=id==2?157.f:206.f, ry=id==2?92.f:126.f;
    float cx=403+rx*cs(a),cy=248+ry*sn(a);
    float tx=-rx*sn(a),ty=ry*cs(a);
    const float inv=1.f/std::sqrt(tx*tx+ty*ty);
    tx*=inv; ty*=inv;
    double beat=std::remainder(seconds*(3.25+id*.43)+id*1.87,tau);
    std::array<Section,258> spine{};
    for(int i=0;i<=257;++i) {
        float u=i/256.f;
        float bend=sq(u)*.106f*sn(beat-5.8*u)+sq(u-.35f)*.31f;
        float thick=0.f,tail=0.f;
        if(u<.225f) thick=.109f*std::sqrt(sat(1.f-sq(1.f-u/.225f)));
        else if(u<.74f) thick=.018f+.091f*sq(cs((u-.225f)*3.05));
        else {
            float v=(u-.74f)/.26f;
            thick=(.018f+.096f*v)*std::sqrt(sat(1.65f-1.63f*v));
            tail=.068f*sat((v-.48f)*1.9f);
            thick+=tail;
        }
        spine[i]={bend,thick,tail};
    }
    const float headX=cx+tx*.405f*length,headY=cy+ty*.405f*length;
    int radius=int(length*.83f);
    const float invLength=1.f/length;
    for(int pass=0;pass<2;++pass) {
        const float dx=pass?0.f:7.f,dy=pass?0.f:10.f;
        for(int y=std::max(0,int(cy)-radius);y<=std::min(SH-1,int(cy)+radius);++y) {
            // Intersect the scan line with the fish's oriented bounding box.
            float fy=(y-headY-dy)*invLength;
            float left=-1.2f,right=1.2f;
            auto clip=[&](float slope,float offset,float low,float high) {
                if(std::abs(slope)<.00001f) return offset>=low && offset<=high;
                float a=(low-offset)/slope,b=(high-offset)/slope;
                left=std::max(left,std::min(a,b)); right=std::min(right,std::max(a,b));
                return left<=right;
            };
            if(!clip(-tx,-fy*ty,0.f,1.f) || !clip(-ty,fy*tx,-.24f,.4f)) continue;
            int x0=std::max(0,int(headX+dx+left*length)-1);
            int x1=std::min(SW-1,int(headX+dx+right*length)+1);
            float fx=(x0-headX-dx)*invLength;
            float u=-fx*tx-fy*ty,z=-fx*ty+fy*tx;
            for(int x=x0;x<=x1;++x,u-=tx*invLength,z-=ty*invLength) {
                if(u<0.f || u>=1.f) continue;
                float q=u*256;
                int i=int(q);
                const Section& s=spine[i];
                const Section& end=spine[i+1];
                float v=z-(s.mid+(q-i)*(end.mid-s.mid)),b=std::abs(v);
                float w=s.half+(q-i)*(end.half-s.half);
                float notch=s.tail+(q-i)*(end.tail-s.tail);
                if(!pass) {
                    if(b>w+.032f) continue;
                    float mask=sat((w-b)*length*.19f+.6f)*sat((b-notch)*length*.19f+1.f);
                    c.blend(x,y,0x01191a,mask*.50f*sat((1.f-u)*17.f));
                    continue;
                }
                float alpha=sat((w-b)*length+.5f)*sat((b-notch)*length+1.f);
                if(b>w-.009f && u>.18f && u<.655f) {
                    // Pectoral and pelvic fins. Fan rays hinge towards the body.
                    bool big=u<.48f;
                    float spread=big?.104f:.049f;
                    float t=(b-(big?.077f:.037f))/spread;
                    float p=(u-(big?.242f:.518f)-t*(big?.12f:.078f))/(big?.084f:.048f);
                    float edge=1.f-p*p-sq((t-.47f)*1.74f);
                    if(edge>0.f) c.blend(x,y,0xffecce,(.38f+.085f*sn(p*21+t*5)) * sat(edge*7.f));
                }
                if(alpha<=0.f) continue;
                float roll=b/std::max(.0001f,w);
                if(u>=.74f) {
                    float striation=sn(32.*v/(u-.65f));
                    Color color=mix(id==2?0xff9841:0xffead4,0xffffff,striation*.28f+.22f);
                    c.blend(x,y,color,alpha*sat((1-u)*24.f)*(.66f+striation*.12f));
                    continue;
                }
                Color hue=id==2?0xf39029:0xffeed6;
                for(auto& m:spots[id]) {
                    float metric=sq((u-m.x)/m.rx)+sq((v-m.y)/m.ry);
                    if(metric<1.18f && metric<1.f+.14f*sn(66*u+v*89)) hue=m.color;
                }
                float shade=.41f*sq(roll)+.08f*(v>0?roll:0);
                hue=mix(hue,0x30454b,shade);
                if(u>.22f && u<.68f) {
                    float scale=sn(210*u+2.6*cs(146*v))*.5f+.5f;
                    hue=mix(hue,0xffedbf,.1f*scale);
                    if(b<.0075f) hue=mix(hue,0xffe7c6,.35f);
                }
                float eye=sq(u-.102f)+sq(b-.072f);
                if(eye<.00033f) hue=eye<.00016f?0x10262b:0xefc980;
                if(eye<.000045f && u<.103f) hue=0xf4f8e9;
                c.blend(x,y,hue,alpha);
            }
        }
    }
}
} // namespace

void koiBase(Smooth c) {
    Rng r{73492};
    for(int y=0;y<SH;++y) for(int x=0;x<SW;++x) {
        float u=x/800.f,v=y/500.f;
        float light=sat(1-sq((u-.46f)*1.6f)-sq((v-.19f)*1.15f));
        float edge=sat(1.f-sq((x-395)/554.f)-sq((y-250)/358.f));
        float d=sn(x*.013+y*.016)+.65f*sn(y*.036-x*.01);
        Color bg=mix(0x041d2a,0x0b5053,edge);
        bg=mix(bg,0x2a8671,light*.66f+d*.075f);
        // Interlaced refracted sunlight on the bottom of the pond.
        float caustic=sn(.042*x+1.35*sn(y*.039+x*.015))+sn(.048*y+d+sn(.03*x));
        float shimmer=.028f/(1.f+sq(caustic*5.f));
        c.dot(x,y,mix(bg,0xc4f4b6,(shimmer+.027f*r.unit())*light));
    }
    for(int i=0;i<80;++i) {
        int x=r.range(0,799),y=r.range(0,499);
        if(sq((x-401)/298.f)+sq((y-250)/190.f)<1.f) continue;
        c.glow(float(x),float(y),float(r.range(20,67)),i%4?0x10363a:0x6d993c,.18f);
    }
    for(int i=0;i<520;++i) {
        int x=r.range(0,799),y=r.range(0,499);
        c.blend(x,y,0xffeec1,r.unit()*.25f);
    }
    leaf(c,686,58,53,.72f,false); leaf(c,600,7,36,.36f,true);
    leaf(c,771,113,51,2.1f,false); leaf(c,788,0,80,3.58f,true);
    leaf(c,744,30,54,1.78f,false); leaf(c,638,85,24,2.9f,true);
    leaf(c,760,178,19,3.9f,false);
    leaf(c,16,401,85,-.42f,false); leaf(c,77,458,62,4.51f,true);
    leaf(c,146,401,40,1.1f,false); leaf(c,43,322,35,2.1f,true);
    leaf(c,183,501,52,3.38f,false); leaf(c,36,503,48,1.6f,false);
    leaf(c,91,386,52,5.7f,false); leaf(c,218,435,18,.28f,true);
    leaf(c,4,254,27,5.8f,false); leaf(c,758,489,46,4.1f,false);
    lotus(c,687,98,1.07f); lotus(c,112,423,.86f);
}
void koiFrame(Smooth c,double seconds,int density) {
    fish(c,seconds,2,128.f,2.34);
    fish(c,seconds,1,168.f,4.38);
    fish(c,seconds,0,195.f,.25);
    Rng r{527462};
    for(int k=0;k<density*3/5;++k) {
        double phase=r.unit()*tau;
        float x=float(std::fmod(830*r.unit()+seconds*(.84+1.5*r.unit()),830.))-15.f;
        float y=SH*r.unit()+7*sn(.27*seconds+phase);
        float w=.5f+.5f*sn(seconds*.9+phase);
        if(k%7==0) {
            float dx=cs(phase+.32*seconds),dy=sn(phase+.32*seconds);
            for(int i=-5;i<=5;++i)
                c.glow(x+i*dx,y+i*dy,2.55f-.23f*std::abs(i),0xffc5bc,.56f);
        } else c.glow(x,y,1.9f,0xfff3aa,w*.65f);
    }
    for(int k=0;k<4;++k) {
        double t=std::fmod(seconds+k*2.8,11.2);
        if(t>3.5) continue;
        float x=192.f+k*113.f,y=125.f+float((k*137)%241);
        for(int j=0;j<2;++j) {
            float p=float(t/3.5)-.14f*j;
            if(p<=0.f) continue;
            float size=7.f+64.f*p;
            for(int i=0;i<420;++i) {
                double a=tau*i/420.;
                c.point(x+size*cs(a),y+size*sn(a)*.66f,0xcdfde3,.29f*sq(1.f-p));
            }
        }
    }
}
} // namespace drift
