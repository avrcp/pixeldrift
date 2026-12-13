#pragma once
#include "scenes.h"
#include <array>

namespace drift {
class Reaction {
public:
    void clear();
    void move(float x, float y, double time);
    void pulse(float x, float y, double time);
    void draw(World& world, double time);
private:
    struct Trail {
        float x=0.f, y=0.f, fromX=0.f, fromY=0.f;
        double born=0.;
        bool active=false;
    };
    struct Pulse {
        float x=0.f, y=0.f;
        double born=0.;
        unsigned seed=0;
        bool active=false;
    };
    std::array<Trail,48> trails_{};
    std::array<Pulse,6> pulses_{};
    unsigned trailHead_=0, pulseHead_=0, serial_=0;
    float lastX_=0.f, lastY_=0.f;
    double lastTime_=0.;
    bool tracking_=false;
};
} // namespace drift
