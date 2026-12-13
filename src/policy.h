#pragma once
#include <algorithm>
#include <cstdint>

namespace drift {
struct Box { int l,t,r,b; };
struct Coverage {
    // Sample the centres of 384 cells. Union is idempotent, so overlapping
    // windows cannot double-count a cell. No bitmap of the screen is read.
    static constexpr int nx=24, ny=16;
    Box area;
    int hits=0;
    bool taken[ny][nx]{};
    bool add(Box w) {
        if(w.r<=area.l || w.l>=area.r || w.b<=area.t || w.t>=area.b) return full();
        for (int y=0;y<ny;++y) {
            int cy=area.t+(2*y+1)*(area.b-area.t)/(2*ny);
            if (cy<w.t || cy>=w.b) continue;
            for(int x=0;x<nx;++x) {
                int cx=area.l+(2*x+1)*(area.r-area.l)/(2*nx);
                if (cx>=w.l && cx<w.r && !taken[y][x]) {
                    taken[y][x]=true;
                    ++hits;
                }
            }
        }
        return full();
    }
    bool full() const { return hits*100>=nx*ny*95; }
};
enum class State { Active, Manual, Covered, Locked, ScreenOff, Battery, Retry, Minimized };
struct Policy {
    bool manual=false, covered=false, locked=false, off=false;
    bool battery=false, freezeBattery=false, minimized=false, ready=false;
    bool saver=false;
    State state() const {
        if (manual) return State::Manual;
        if (locked) return State::Locked;
        if (off) return State::ScreenOff;
        if (battery && freezeBattery) return State::Battery;
        if (minimized) return State::Minimized;
        if (!ready) return State::Retry;
        if (covered) return State::Covered;
        return State::Active;
    }
    int fps(int target) const {
        return state()!=State::Active ? 0 : (battery||saver) ? std::min(6,target) : target;
    }
};
} // namespace drift
