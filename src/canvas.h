#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace drift {
constexpr int W = 480, H = 300;
using Color = std::uint32_t; // top-down BGRX, 0x00RRGGBB

inline Color mix(Color a, Color b, float t) {
    unsigned k = unsigned(std::clamp(t, 0.f, 1.f) * 256.f + .5f);
    unsigned j = 256 - k;
    auto rb = ((a & 0xff00ff) * j + (b & 0xff00ff) * k) & 0xff00ff00;
    auto g  = ((a & 0x00ff00) * j + (b & 0x00ff00) * k) & 0x00ff0000;
    return (rb | g) >> 8;
}

struct Rng {
    std::uint32_t seed;
    std::uint32_t next() {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        return seed;
    }
    int range(int lo, int hi) { return lo + int(next() % unsigned(hi - lo + 1)); }
    float unit() { return float(next() >> 8) * (1.f / 16777216.f); }
};

struct Canvas {
    Color* pixels;
    static bool inside(int x, int y) { return unsigned(x) < W && unsigned(y) < H; }
    Color get(int x, int y) const { return inside(x, y) ? pixels[y*W+x] : 0; }
    void dot(int x, int y, Color color) const {
        if (inside(x, y)) pixels[y*W+x] = color;
    }
    void blend(int x, int y, Color color, float alpha) const {
        if (inside(x, y)) pixels[y*W+x] = mix(pixels[y*W+x], color, alpha);
    }
    void rect(int x, int y, int w, int h, Color color) const {
        int x0 = std::max(x,0), x1 = std::min(x+w,W);
        if (x0 >= x1) return;
        for (int j=std::max(y,0); j<std::min(y+h,H); ++j)
            std::fill(pixels+j*W+x0, pixels+j*W+x1, color);
    }
    void line(int x, int y, int x1, int y1, Color color) const {
        int dx = std::abs(x1-x), dy = -std::abs(y1-y), err = dx+dy;
        int sx = x<x1 ? 1 : -1, sy = y<y1 ? 1 : -1;
        for (;;) {
            dot(x,y,color);
            if (x==x1 && y==y1) break;
            int e = err*2;
            if (e >= dy) { err += dy; x += sx; }
            if (e <= dx) { err += dx; y += sy; }
        }
    }
};

void snowBase(Canvas);
void snowFrame(Canvas, double seconds, int density);
} // namespace drift
