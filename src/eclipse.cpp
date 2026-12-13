#include "smooth.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace drift {
namespace {
constexpr float pi = 3.14159265358979323846f;
constexpr float cx = 553.f, cy = 226.f, planetRadius = 112.f;
constexpr float ca = .943858f, sa = -.33035f;

float hash(int x, int y) {
    std::uint32_t n = static_cast<std::uint32_t>(x) * 374761393u
        + static_cast<std::uint32_t>(y) * 668265263u + 743921u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return static_cast<float>((n ^ (n >> 16)) >> 8) / 16777216.f;
}
float noise(float x, float y) {
    const int ix = static_cast<int>(std::floor(x)), iy = static_cast<int>(std::floor(y));
    float u = x - static_cast<float>(ix), v = y - static_cast<float>(iy);
    u = u*u*(3.f-2.f*u); v = v*v*(3.f-2.f*v);
    const float a = hash(ix,iy), b = hash(ix+1,iy);
    const float d = hash(ix,iy+1), e = hash(ix+1,iy+1);
    return (a+(b-a)*u)*(1.f-v)+(d+(e-d)*u)*v;
}
float cloud(float x, float y) {
    return .54f*noise(x,y) + .27f*noise(x*2.07f+9.f,y*2.07f)
        + .13f*noise(x*4.13f,y*4.13f+17.f) + .06f*noise(x*8.3f,y*8.3f);
}
Color rgb(float r, float g, float b) {
    const auto channel = [](float v) { return static_cast<unsigned>(std::clamp(v,0.f,255.f)); };
    return (channel(r)<<16) | (channel(g)<<8) | channel(b);
}
float sat(float a) { return std::clamp(a,0.f,1.f); }

void ring(Smooth c, int x, int y, float u, float v, float r, float grain) {
    const float inner = sat((r-138.f)*.42f), outer = sat((224.f-r)*.55f);
    if (inner*outer <= 0.f) return;
    const float radial = (r-138.f)/86.f;
    const float wav = std::sin(r*.83f+.42f*std::sin(r*.123f));
    const float fine = .5f+.5f*std::sin(r*3.87f+grain*.6f);
    const float bands = .28f+.18f*wav+.13f*fine;
    const float gap = 1.f-.86f*std::exp(-((r-181.f)*(r-181.f))*.15f);
    const float gap2 = 1.f-.66f*std::exp(-((r-201.f)*(r-201.f))*.52f);
    const float lit = .63f+.37f*sat((-u+160.f)/300.f);
    const float turbulent = .84f+.16f*std::sin(u*.089f+v*.12f+grain*3.f);
    const float alpha = inner*outer*gap*gap2*bands*lit*turbulent;
    const Color hue = mix(0xe9be82,0x5c708e,radial*.85f);
    c.blend(x,y,hue,alpha);
    const float thread = std::exp(-(r-151.f)*(r-151.f)*.8f)
        + .6f*std::exp(-(r-169.f)*(r-169.f)*1.4f)
        + .45f*std::exp(-(r-215.f)*(r-215.f)*1.1f);
    c.blend(x,y,0xe9bd8c,thread*.24f*lit);
}
void point(Smooth c, float x, float y, Color color, float alpha) {
    const int ix = static_cast<int>(std::floor(x)), iy = static_cast<int>(std::floor(y));
    const float fx = x-static_cast<float>(ix), fy = y-static_cast<float>(iy);
    c.blend(ix,iy,color,alpha*(1.f-fx)*(1.f-fy));
    c.blend(ix+1,iy,color,alpha*fx*(1.f-fy));
    c.blend(ix,iy+1,color,alpha*(1.f-fx)*fy);
    c.blend(ix+1,iy+1,color,alpha*fx*fy);
}
}

void eclipseBase(Smooth c) {
    for (int y=0; y<SH; ++y) {
        for (int x=0; x<SW; ++x) {
            const float px = static_cast<float>(x), py = static_cast<float>(y);
            const float dx = px-cx, dy = py-cy;
            const float r = std::sqrt(dx*dx+dy*dy);
            const float n = cloud(px*.006f,py*.007f);
            const float mist = std::pow(sat((n-.28f)*1.5f),2.f);
            const float diagonal = std::exp(-std::pow((py-330.f+px*.27f)/125.f,2.f));
            const float grain = hash(x,y)-.5f;
            const float vignette = sat(1.f-((px-440.f)*(px-440.f)/650000.f
                +(py-230.f)*(py-230.f)/420000.f));
            c.dot(x,y,rgb(3.5f+mist*12.f*diagonal+grain,
                5.f+mist*14.f*diagonal+grain,12.f+mist*33.f*diagonal+grain));
            c.blend(x,y,0x02040a,(1.f-vignette)*.44f);
            if (r > planetRadius-.8f && r < 196.f) {
                const float back = sat((-dx*.65f-dy*.76f)/std::max(r,1.f));
                const float distance = std::max(0.f,r-planetRadius);
                const float corona = std::exp(-distance/15.f)*(.07f+.3f*back*back)
                    +std::exp(-distance/3.1f)*(.14f+.56f*back);
                c.blend(x,y,0xd99650,corona);
            }
        }
    }
    Rng stars{0x8e65fc31u};
    for (int i=0; i<92; ++i) {
        const float x = stars.unit()*static_cast<float>(SW);
        const float y = stars.unit()*static_cast<float>(SH);
        const float strength = .12f+std::pow(stars.unit(),4.f)*.61f;
        point(c,x,y,mix(0x8197bd,0xe6cba4,stars.unit()),strength);
        if (i%29 == 0) c.glow(x,y,3.f,0xa5bddb,.11f);
    }
    for (int y=75; y<380; ++y) {
        for (int x=304; x<795; ++x) {
            const float dx = static_cast<float>(x)-cx, dy = static_cast<float>(y)-cy;
            const float u = ca*dx+sa*dy, v = -sa*dx+ca*dy;
            const float rr = std::sqrt(u*u+v*v/(.245f*.245f));
            const float pr = std::sqrt(dx*dx+dy*dy);
            const float grain = noise(u*.065f+12.f,v*.065f+9.f);
            if (v<0.f) ring(c,x,y,u,v,rr,grain);
            if (pr < planetRadius+1.f) {
                const float nx = dx/planetRadius, ny = dy/planetRadius;
                const float z = std::sqrt(std::max(0.f,1.f-nx*nx-ny*ny));
                const float surface = cloud(nx*3.1f+14.f,ny*3.1f+7.f);
                const float limb = std::pow(1.f-z,3.f);
                const float light = sat(-nx*.65f-ny*.76f);
                Color body = rgb(5.f+surface*4.f+limb*light*11.f,
                    7.f+surface*5.f+limb*light*9.f,14.f+surface*9.f+limb*light*11.f);
                const float rim = std::exp(-std::pow((pr-planetRadius+1.1f)/1.12f,2.f));
                body = mix(body,0xf3bd7c,rim*(.13f+.8f*light));
                c.blend(x,y,body,sat(planetRadius+.65f-pr));
            }
            if (v>=0.f) ring(c,x,y,u,v,rr,grain);
        }
    }
}

void eclipseFrame(Smooth c, double seconds, int density) {
    // Reduce each phase only after its own angular speed is applied, so long
    // sessions never hit a shared clock wrap or lose subpixel precision.
    const double time = seconds;
    const int count = std::clamp(density,25,200)*2;
    Rng dust{0x16ec3b95u};
    for (int i=0; i<count; ++i) {
        const float radius = 140.f+84.f*dust.unit();
        const double phase = static_cast<double>(dust.unit())*6.283185307179586
            +time*(.032+static_cast<double>(224.f-radius)*.00045);
        const float a = static_cast<float>(std::fmod(phase,6.283185307179586));
        const float u = radius*std::cos(a), v = radius*.245f*std::sin(a);
        const float x = cx+ca*u-sa*v, y = cy+sa*u+ca*v;
        const float dx = x-cx, dy = y-cy;
        const float size = dust.unit();
        const float strength = .17f+.45f*dust.unit();
        if (v<0.f && dx*dx+dy*dy<(planetRadius+1.f)*(planetRadius+1.f)) continue;
        const float twinkle = .75f+.25f*std::sin(static_cast<float>(std::fmod(time*.7+i*1.7,6.283185307179586)));
        point(c,x,y,mix(0xa09b8e,0xffd29c,size),strength*twinkle);
        const float ta = a-.009f;
        const float tu = radius*std::cos(ta), tv = radius*.245f*std::sin(ta);
        point(c,cx+ca*tu-sa*tv,cy+sa*tu+ca*tv,0xe9b77b,strength*.3f*twinkle);
        if (size>.96f) c.glow(x,y,2.8f,0xe4b67c,.14f*twinkle);
    }
    const float breath = .045f+.025f*std::sin(static_cast<float>(std::fmod(time*.32,6.283185307179586)));
    for (int i=0; i<42; ++i) {
        const float a = pi*(1.02f+static_cast<float>(i)*.023f);
        const float x = cx+(planetRadius+2.f)*std::cos(a);
        const float y = cy+(planetRadius+2.f)*std::sin(a);
        c.glow(x,y,3.4f,0xf3ae63,breath);
    }
}
} // namespace drift
