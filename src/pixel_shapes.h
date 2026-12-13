#pragma once
#include "canvas.h"
#include <array>
#include <cstddef>

namespace drift {
struct PixelPoint { int x, y; };

// Scan-convert authored clusters into whole pixels. Used only when rebuilding
// the background, never inside the per-frame animation.
template <std::size_t N>
void pixelShape(Canvas c, const PixelPoint (&path)[N], Color color) {
    static_assert(N >= 3);
    int first=H, last=0;
    for (const auto& p : path) {
        first=std::min(first,p.y);
        last=std::max(last,p.y);
    }
    for (int y=std::max(0,first);y<std::min(H,last);++y) {
        std::array<int,N> cuts{};
        std::size_t n=0;
        for (std::size_t i=0,j=N-1;i<N;j=i++) {
            const auto a=path[j], b=path[i];
            if ((a.y<=y && b.y>y) || (b.y<=y && a.y>y))
                cuts[n++]=a.x+(y-a.y)*(b.x-a.x)/(b.y-a.y);
        }
        std::sort(cuts.begin(),cuts.begin()+n);
        for (std::size_t i=1;i<n;i+=2)
            c.rect(cuts[i-1],y,cuts[i]-cuts[i-1]+1,1,color);
    }
}
} // namespace drift
