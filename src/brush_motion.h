#pragma once
#include "canvas.h"

namespace drift {
// A short broken stroke: tapered ends, an optional hooked tip, and one
// colder underpaint row. Blending keeps it on the pixel grid without blinking.
inline void lightStroke(Canvas c, int x, int y, int len, int hook,
                        Color crest, Color under, float opacity) {
    for (int j=0;j<len;++j) {
        const int dy=j*3>=len*2 ? hook : 0;
        const float weight=(j==0 || j==len-1) ? .42f : 1.f;
        c.blend(x+j,y+dy,crest,opacity*weight);
        if (j>0 && j<len-1)
            c.blend(x+j,y+dy+1,under,opacity*.34f);
    }
}
} // namespace drift
