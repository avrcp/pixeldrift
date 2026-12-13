#include "tiles.h"
#include "smooth.h"
#include <cstring>
#include <limits>
#include <new>

namespace drift {
namespace {
constexpr int Block = 8;
constexpr int Strip = 32;
}

bool Tiles::open(HWND hwnd, int targetWidth, int targetHeight, bool smooth, int sourceW, int sourceH) {
    close();
    if (targetWidth <= 0 || targetHeight <= 0 || sourceW < 0 || sourceH < 0 || (hwnd && !IsWindow(hwnd)))
        return false;
    sourceWidth_ = sourceW ? sourceW : (smooth ? SW : W);
    sourceHeight_ = sourceH ? sourceH : (smooth ? SH : H);
    if (sourceWidth_ > (std::numeric_limits<int>::max)() - Block ||
        sourceHeight_ > (std::numeric_limits<int>::max)() - Block) return false;
    tileColumns_ = (sourceWidth_ + Block - 1) / Block;
    tileRows_ = (sourceHeight_ + Block - 1) / Block;
    paddedWidth_ = tileColumns_ * Block;
    paddedHeight_ = tileRows_ * Block;
    smooth_ = smooth;
    if (smooth_) {
        width_ = targetWidth;
        height_ = targetHeight;
    } else {
        const double scale8 = std::ceil(std::max(double(targetWidth) / sourceWidth_,
            double(targetHeight) / sourceHeight_) * Block);
        if (scale8 > (std::numeric_limits<int>::max)() / std::max(paddedWidth_, paddedHeight_)) return false;
        scale8_ = int(scale8);
        left_ = int(std::floor((targetWidth - double(sourceWidth_) * scale8_ / Block) * .5));
        top_ = int(std::floor((targetHeight - double(sourceHeight_) * scale8_ / Block) * .5));
    }
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = smooth_ ? width_ : paddedWidth_;
    info.bmiHeader.biHeight = -(smooth_ ? std::min(height_, Strip) : paddedHeight_);
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    memory_ = CreateCompatibleDC(nullptr);
    if (!memory_) { close(); return false; }
    void* bits = nullptr;
    bitmap_ = CreateDIBSection(memory_, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bitmap_) { close(); return false; }
    previous_ = SelectObject(memory_, bitmap_);
    if (!previous_ || previous_ == HGDI_ERROR) { close(); return false; }
    frame_ = static_cast<Color*>(bits);
    std::memset(frame_, 0, size_t(info.bmiHeader.biWidth) *
        size_t(-info.bmiHeader.biHeight) * sizeof(Color));
    if (smooth_) {
        try {
            columns_.resize(size_t(width_));
            rows_.resize(size_t(height_));
            source_.resize(size_t(sourceWidth_) * sourceHeight_);
        } catch (const std::bad_alloc&) { close(); return false; }
        const double scale = std::max(double(width_) / sourceWidth_, double(height_) / sourceHeight_);
        auto map = [scale](int index, int target, int source) {
            const double position = std::clamp((index + .5 - target * .5) / scale +
                source * .5 - .5, 0., double(source - 1));
            const int first = int(position);
            return Sample{first, std::min(first + 1, source - 1),
                unsigned((position - first) * 256. + .5)};
        };
        for (int x = 0; x < width_; ++x) columns_[size_t(x)] = map(x, width_, sourceWidth_);
        for (int y = 0; y < height_; ++y) rows_[size_t(y)] = map(y, height_, sourceHeight_);
    }
    if (!smooth_) {
        try { dirty_.resize(size_t(tileRows_) * tileColumns_); }
        catch (const std::bad_alloc&) { close(); return false; }
    }
    hwnd_ = hwnd;
    return true;
}

bool Tiles::paintSmooth(HDC dc) {
    // Some GDI drivers enlarge HALFTONE using nearest-neighbour sampling.
    // Bilinear strips bound memory even on a 4K desktop. Retain only the source.
    auto lerp = [](Color a, Color b, unsigned weight) {
        const unsigned inverse = 256 - weight;
        const auto rb = ((a & 0xff00ffu) * inverse +
            (b & 0xff00ffu) * weight) & 0xff00ff00u;
        const auto g = ((a & 0x00ff00u) * inverse +
            (b & 0x00ff00u) * weight) & 0x00ff0000u;
        return (rb | g) >> 8;
    };
    if (!GdiFlush()) return false;
    for (int start = 0; start < height_;) {
        const int count = std::min(Strip, height_ - start);
        for (int row = 0; row < count; ++row) {
            const auto sy = rows_[size_t(start + row)];
            const Color* upper = source_.data() + size_t(sy.first) * sourceWidth_;
            const Color* lower = source_.data() + size_t(sy.second) * sourceWidth_;
            Color* destination = frame_ + size_t(row) * width_;
            for (int x = 0; x < width_; ++x) {
                const auto sx = columns_[size_t(x)];
                destination[x] = lerp(lerp(upper[sx.first], upper[sx.second], sx.weight),
                    lerp(lower[sx.first], lower[sx.second], sx.weight), sy.weight);
            }
        }
        const bool painted = BitBlt(dc, 0, start, width_, count, memory_, 0, 0, SRCCOPY) != FALSE;
        // The same strip is about to be overwritten, so complete the queued read.
        const bool flushed = GdiFlush() != FALSE;
        if (!painted || !flushed) return false;
        start += count;
    }
    return true;
}

bool Tiles::paint(HDC dc, int x, int y, int width, int height) {
    return StretchBlt(dc, left_ + x * scale8_ / Block,
        top_ + y * scale8_ / Block, width * scale8_ / Block,
        height * scale8_ / Block, memory_, x, y, width, height, SRCCOPY) != FALSE;
}

bool Tiles::drawTo(HDC dc, const Color* pixels) {
    if (!dc || !frame_ || !pixels) return false;
    // DIB memory must not be touched while a previous GDI batch reads it.
    if (!GdiFlush()) { full_ = true; return false; }
    if (smooth_) {
        std::memcpy(source_.data(), pixels, size_t(sourceWidth_) * sourceHeight_ * sizeof(Color));
        const bool painted = paintSmooth(dc);
        const bool flushed = GdiFlush() != FALSE;
        full_ = !(painted && flushed);
        return !full_;
    }
    std::fill(dirty_.begin(), dirty_.end(), static_cast<unsigned char>(0));
    auto dirty = [this](int row, int col) -> unsigned char& {
        return dirty_[size_t(row) * tileColumns_ + col];
    };
    for (int row = 0; row < tileRows_; ++row) {
        const int y0 = row * Block, y1 = std::min(y0 + Block, sourceHeight_);
        for (int col = 0; col < tileColumns_; ++col) {
            const int x = col * Block, count = std::min(Block, sourceWidth_ - x);
            bool changed = full_;
            for (int y = y0; y < y1 && !changed; ++y)
                changed = std::memcmp(frame_ + size_t(y) * paddedWidth_ + x,
                    pixels + size_t(y) * sourceWidth_ + x, size_t(count) * sizeof(Color)) != 0;
            if (!changed) continue;
            dirty(row, col) = true;
            for (int y = y0; y < y1; ++y) {
                Color* destination = frame_ + size_t(y) * paddedWidth_ + x;
                const Color* source = pixels + size_t(y) * sourceWidth_ + x;
                std::memcpy(destination, source, size_t(count) * sizeof(Color));
                std::fill(destination + count, destination + Block, source[count - 1]);
            }
            // Complete edge tiles so every blit uses the same rational scale.
            if (y1 == sourceHeight_)
                for (int y = sourceHeight_; y < paddedHeight_; ++y)
                    std::memcpy(frame_ + size_t(y) * paddedWidth_ + x,
                        frame_ + size_t(sourceHeight_ - 1) * paddedWidth_ + x,
                        Block * sizeof(Color));
        }
    }
    const int oldMode = SetStretchBltMode(dc, COLORONCOLOR);
    if (!oldMode) { full_ = true; return false; }
    bool ok = true;
    for (int row = 0; row < tileRows_; ++row) {
        for (int col = 0; col < tileColumns_;) {
            if (!dirty(row, col)) { ++col; continue; }
            int end = col + 1;
            while (end < tileColumns_ && dirty(row, end)) ++end;
            int bottom = row + 1;
            for (; bottom < tileRows_; ++bottom) {
                bool complete = true;
                for (int x = col; x < end; ++x)
                    complete = complete && dirty(bottom, x);
                if (!complete) break;
            }
            for (int y = row; y < bottom; ++y)
                for (int x = col; x < end; ++x) dirty(y, x) = false;
            if (!paint(dc, col * Block, row * Block,
                (end - col) * Block, (bottom - row) * Block)) ok = false;
            col = end;
        }
    }
    if (!SetStretchBltMode(dc, oldMode)) ok = false;
    if (!GdiFlush()) ok = false;
    full_ = !ok;
    return ok;
}

bool Tiles::draw(const Color* pixels) {
    if (!hwnd_ || !frame_ || !pixels) return false;
    HDC dc = GetDC(hwnd_);
    if (!dc) { full_ = true; return false; }
    const bool ok = drawTo(dc, pixels);
    ReleaseDC(hwnd_, dc);
    return ok;
}

void Tiles::repaint(HDC dc) {
    if (!dc || !frame_) return;
    if (smooth_) {
        if (!paintSmooth(dc)) full_ = true;
        if (!GdiFlush()) full_ = true;
        return;
    }
    const int oldMode = SetStretchBltMode(dc, COLORONCOLOR);
    if (!oldMode) { full_ = true; return; }
    if (!paint(dc, 0, 0, paddedWidth_, paddedHeight_)) full_ = true;
    if (!SetStretchBltMode(dc, oldMode)) full_ = true;
    if (!GdiFlush()) full_ = true;
}

void Tiles::close() {
    if (memory_) {
        GdiFlush();
        if (previous_ && previous_ != HGDI_ERROR) SelectObject(memory_, previous_);
    }
    if (bitmap_) DeleteObject(bitmap_);
    if (memory_) DeleteDC(memory_);
    hwnd_ = nullptr;
    memory_ = nullptr;
    bitmap_ = nullptr;
    previous_ = nullptr;
    frame_ = nullptr;
    width_ = height_ = 0;
    smooth_ = false;
    std::vector<Sample>().swap(columns_);
    std::vector<Sample>().swap(rows_);
    std::vector<Color>().swap(source_);
    std::vector<unsigned char>().swap(dirty_);
    full_ = true;
}
} // namespace drift
