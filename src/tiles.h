#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "canvas.h"
#include <vector>

namespace drift {
class Tiles final {
public:
    Tiles() = default;
    ~Tiles() { close(); }
    Tiles(const Tiles&) = delete;
    Tiles& operator=(const Tiles&) = delete;
    // Zero source dimensions select the existing pixel/smooth canvas defaults.
    bool open(HWND hwnd, int targetWidth, int targetHeight, bool smooth = false, int sourceW = 0, int sourceH = 0);
    bool draw(const Color* pixels);
    void repaint(HDC dc);
    void close();
private:
    friend struct TilesTestAccess;
    bool drawTo(HDC dc, const Color* pixels);
    bool paint(HDC dc, int x, int y, int width, int height);
    bool paintSmooth(HDC dc);
    HWND hwnd_ = nullptr;
    HDC memory_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ previous_ = nullptr;
    Color* frame_ = nullptr;
    int scale8_ = 8, left_ = 0, top_ = 0;
    int width_ = 0, height_ = 0;
    int sourceWidth_ = W, sourceHeight_ = H;
    int paddedWidth_ = W, paddedHeight_ = (H + 7) / 8 * 8;
    int tileColumns_ = 0, tileRows_ = 0;
    std::vector<unsigned char> dirty_;
    struct Sample { int first, second; unsigned weight; };
    std::vector<Sample> columns_, rows_;
    std::vector<Color> source_;
    bool smooth_ = false;
    bool full_ = true;
};
} // namespace drift
