#include <windows.h>
#include "smooth.h"
#include <array>
#include <initializer_list>
#include <string_view>
#include <vector>

namespace drift {
namespace {
constexpr int center=494, count=13;
constexpr double period=7., tau=6.283185307179586;
constexpr std::array<Color,count> hues{
    0x99d7ee,0xb4bafd,0xd2b1f5,0xf2cf9f,0xa7dfd2,0xe0cce9,0xa4dce3,
    0xf6c8a5,0xb1c8ff,0xb6e4c9,0xc8b8fb,0xa2d8f0,0xeed8a7
};
struct Sample { unsigned short x,y; unsigned char coverage; };
using Formula=std::vector<Sample>;
using Series=std::array<Formula,count>;

struct Raster {
    HDC dc=CreateCompatibleDC(nullptr);
    HBITMAP bitmap{};
    HGDIOBJ oldBitmap{},oldFont{};
    Color* pixels{};
    std::array<HFONT,4> fonts{};
    Raster() {
        if(!dc)return;
        BITMAPINFO bi{};
        bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth=SW;
        bi.bmiHeader.biHeight=-SH;
        bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
        bi.bmiHeader.biCompression=BI_RGB;
        void* ptr=nullptr;
        bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&ptr,nullptr,0);
        if(!bitmap||!ptr)return;
        oldBitmap=SelectObject(dc,bitmap);
        if(!oldBitmap||oldBitmap==HGDI_ERROR)return;
        pixels=static_cast<Color*>(ptr);
        constexpr int heights[]{-40,-24,-59,-34};
        for(std::size_t i=0;i<fonts.size();++i)
            fonts[i]=CreateFontW(heights[i],0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Cambria Math");
        if(fonts[0])oldFont=SelectObject(dc,fonts[0]);
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,RGB(255,255,255));
        SetTextAlign(dc,TA_LEFT|TA_BASELINE);
    }
    ~Raster() {
        if(dc&&oldFont&&oldFont!=HGDI_ERROR)SelectObject(dc,oldFont);
        if(dc&&oldBitmap&&oldBitmap!=HGDI_ERROR)SelectObject(dc,oldBitmap);
        if(dc)DeleteDC(dc);
        for(auto f:fonts)if(f)DeleteObject(f);
        if(bitmap)DeleteObject(bitmap);
    }
    bool ready() const {
        return pixels&&oldFont&&oldFont!=HGDI_ERROR&&
            std::all_of(fonts.begin(),fonts.end(),[](HFONT f){return f!=nullptr;});
    }
    int width(std::wstring_view s,int style) {
        SelectObject(dc,fonts[style]);SIZE extent{};
        return GetTextExtentPoint32W(dc,s.data(),int(s.size()),&extent)?extent.cx:0;
    }
    void text(std::wstring_view s,int x,int y,int style) {
        SelectObject(dc,fonts[style]);TextOutW(dc,x,y,s.data(),int(s.size()));
    }
    void bar(int x,int y,int w,int h) {
        GdiFlush();
        for(int j=y;j<y+h;++j)for(int i=x;i<x+w;++i)pixels[j*SW+i]=0xffffff;
    }
};
struct Run { std::wstring_view text;int style=0;int offset=0; };
void compose(Raster& r,int y,std::initializer_list<Run> parts) {
    int w=0;
    for(const auto& p:parts)w+=r.width(p.text,p.style);
    int x=center-w/2;
    for(const auto& p:parts){r.text(p.text,x,y+p.offset,p.style);x+=r.width(p.text,p.style);}
}
void fraction(Raster& r,std::wstring_view head,std::wstring_view num,std::wstring_view denom) {
    const int left=r.width(head,0)+19, body=std::max(r.width(num,3),r.width(denom,3))+23;
    const int x=center-(left+body)/2;
    r.text(head,x,259,0);
    r.text(num,x+left+(body-r.width(num,3))/2,231,3);
    r.text(denom,x+left+(body-r.width(denom,3))/2,286,3);
    r.bar(x+left,248,body,1);
}
void matrix(Raster& r) {
    r.text(L"x′",304,238,3);r.text(L"y′",304,281,3);r.text(L"=",368,260,0);
    r.text(L"cos θ",417,238,3);r.text(L"−sin θ",520,238,3);
    r.text(L"sin θ",417,281,3);r.text(L"cos θ",527,281,3);
    r.text(L"x",672,238,3);r.text(L"y",672,281,3);
    for(int x:{288,345,402,631,656,706}) {
        r.bar(x,204,1,87);
        const int a=(x==345||x==631||x==706)?x-9:x;
        r.bar(a,204,10,1);r.bar(a,290,10,1);
    }
}
const Series& data() {
    static const Series glyphs=[] {
        Series out;
        try {
            Raster r;
            if(!r.ready())return out;
            for(int i=0;i<count;++i) {
                GdiFlush();
                std::fill_n(r.pixels,SW*SH,Color{});
                switch(i) {
                case 0:compose(r,255,{{L"X(f) = "},{L"∫",2,3},{L" x(t) e"},{L"−j2πft",1,-22},{L" dt"}});break;
                case 1:compose(r,255,{{L"X(s) = "},{L"∫",2,3},{L" x(t) e"},{L"−st",1,-22},{L" dt"}});break;
                case 2:compose(r,255,{{L"X(z) = "},{L"∑",2,4},{L" x[n] z"},{L"−n",1,-22}});break;
                case 3:matrix(r);break;
                case 4:compose(r,255,{{L"C = B log"},{L"2",1,8},{L"(1 + S/N)"}});break;
                case 5:compose(r,255,{{L"f"},{L"s",1,8},{L" > 2f"},{L"max",1,8}});break;
                case 6:fraction(r,L"T(s) =",L"L(s)",L"1 + L(s)");break;
                case 7:compose(r,255,{{L"C(s) = K"},{L"p",1,8},{L" + K"},{L"i",1,8},{L"/s + K"},{L"d",1,8},{L" s"}});break;
                case 8:fraction(r,L"G(s) =",L"ωₙ²",L"s² + 2ζωₙs + ωₙ²");break;
                case 9:compose(r,229,{{L"ẋ = Ax + Bu"}});compose(r,282,{{L"y = Cx + Du"}});break;
                case 10:compose(r,255,{{L"G(jω) = |G(jω)| e"},{L"jφ(ω)",1,-22}});break;
                case 11:compose(r,255,{{L"x[k+1] = Ax[k] + Bu[k]",3}});break;
                case 12:compose(r,255,{{L"z = e",2},{L"sT",1,-29}});break;
                default:break;
                }
                if(i<=2) {
                    // Add bounds beside the large operator without disturbing the expression spacing.
                    const int body=r.width(i==0?L"X(f) = ":i==1?L"X(s) = ":L"X(z) = ",0);
                    const int total=body+r.width(i==2?L"∑":L"∫",2)+
                        r.width(i==2?L" x[n] z":L" x(t) e",0)+
                        r.width(i==0?L"−j2πft":i==1?L"−st":L"−n",1)+(i==2?0:r.width(L" dt",0));
                    const int x=center-total/2+body;
                    r.text(L"∞",x+11,202,1);
                    r.text(i==2?L"n=−∞":L"−∞",x-5,294,1);
                }
                GdiFlush();
                for(int y=145;y<325;++y)for(int x=160;x<SW-12;++x) {
                    const auto a=r.pixels[y*SW+x]&255u;
                    if(a>0)out[std::size_t(i)].push_back({static_cast<unsigned short>(x),
                        static_cast<unsigned short>(y),static_cast<unsigned char>(a)});
                }
            }
        }catch(...){return Series{};}
        return out;
    }();
    return glyphs;
}
double wrap(double t,double limit) {
    if(!std::isfinite(t))return 0.;
    const double p=std::fmod(t,limit);return p<0.?p+limit:p;
}
float ease(float x){x=std::clamp(x,0.f,1.f);return x*x*(3.f-2.f*x);}
}

bool signalSilkBase(Color* pixels) {
    const auto& formulas=data();
    if(!std::all_of(formulas.begin(),formulas.end(),[](const Formula& f){return !f.empty();}))return false;
    for(int y=0;y<SH;++y)for(int x=0;x<SW;++x) {
        const float dx=(x-center)/550.f,dy=(y-250)/330.f;
        const float gradient=std::max(0.f,1.f-dx*dx-dy*dy);
        pixels[y*SW+x]=mix(0x060d19,0x15233b,gradient*gradient);
    }
    return true;
}
void signalSilkFrame(Color* pixels,double t,int density) {
    const Smooth surface{pixels};
    const double cursor=wrap(t+1.45,period*count);
    const int index=int(cursor/period);
    const double local=cursor-index*period;
    const auto hue=hues[std::size_t(index)];
    const bool leaving=local>period-1.37;
    const float entry=ease(float(local/1.15));
    const float end=ease(float((period-local)/1.37));
    const float visible=std::min(entry,end);
    constexpr float settledInk=.89f;
    const float arcPhase=float(wrap(t,18.)/18.);
    // Long optical threads faintly circle the live glyphs. The left icon zone is untouched.
    const int lanes=std::clamp(density,25,175)>=100?3:2;
    for(int lane=0;lane<lanes;++lane)for(int i=0;i<228;++i) {
        const float u=i/227.f, edge=4.f*u*(1.f-u);
        const float drift=.5f+.5f*float(std::sin(tau*(u*1.48-arcPhase+lane*.16f)));
        const float x=213.f+u*(530.f-lane*31.f);
        const float y=lane%2==0 ? 333.f-29.f*edge+8.f*drift-lane*9.f :
            159.f+23.f*edge-7.f*drift;
        const float a=edge*(.045f+.19f*drift*drift)*(.5f+.5f*visible);
        surface.point(x,y,mix(hue,0x538ad0,.55f),a);
        if(i%19==0)surface.point(x+.45f,y+.7f,0xa6c5ef,a*.55f);
    }
    for(const auto& ink:data()[std::size_t(index)]) {
        const float lane=std::clamp((ink.x-218)/560.f,0.f,1.f);
        const float opacity=leaving?ease(float((period-local-.20*lane)/1.12)):
            ease(float((local-.18*lane)/1.0));
        if(opacity<=0.f)continue;
        const float offset=1.f-opacity;
        const float a=(ink.coverage/255.f)*opacity*settledInk;
        const Color tone=mix(hue,0xf5f8ff,.51f);
        if(offset>.002f) {
            const float x=ink.x+offset*(leaving?37.f:-29.f);
            const float y=ink.y+offset*(leaving?-8.f:14.f)+
                offset*(1.f-offset)*12.f*(lane-.5f);
            surface.point(x,y,tone,a);
            if((ink.x+ink.y)%3==0)surface.point(x+(leaving?-4.f:4.f)*offset,
                y+2.f*offset,0x767ece,a*offset*.63f);
        }else{
            surface.blend(ink.x,ink.y,tone,a);
        }
    }
}
} // namespace drift
