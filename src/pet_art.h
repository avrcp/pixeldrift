#pragma once
#include <array>
namespace drift {
// Normalized animation controls. The two columns are choreography, never key codes.
struct PetPose {
    float time=0, gazeX=0, gazeY=0;
    float left=0, right=0, mouse=0, click=0, sleep=0, aura=0;
    int theme=0, leftKey=2, rightKey=10;
    bool quiet=false;
    // Seconds after contact for six animated keycaps and the mouse. Negative
    // means no active ripple. The positions are choreography, not scan codes.
    std::array<float,7> echoes{{-1,-1,-1,-1,-1,-1,-1}};
    float attention=0, rhythm=0;
    // Pixel-only choreography. Negative flight keeps manually authored poses.
    float flight=-1, bloomAge=-1, perch=0;
    bool returning=false;
};
// Both painters own the whole frame. Top-down premultiplied BGRA, aspect 4:3.
void drawPixelPet(unsigned* dst,int w,int h,const PetPose& p);
// Reusable 2x2 antialiasing buffer, 4*w*h pixels.
void drawSmoothPet(unsigned* dst,int w,int h,const PetPose& p,unsigned* samples);
} // namespace drift
