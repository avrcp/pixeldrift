#include "../src/tiles.h"
#include "../src/smooth.h"
#include <cstdio>
#include <cstring>
#include <vector>

namespace drift {
struct TilesTestAccess {
    static bool draw(Tiles& tiles, HDC dc, const Color* pixels) {
        return tiles.drawTo(dc, pixels);
    }
};
}

namespace {
struct Surface {
    HDC dc = nullptr;
    HBITMAP bitmap = nullptr;
    HGDIOBJ old = nullptr;
    drift::Color* pixels = nullptr;
    int width, height;
    Surface(int w, int h) : width(w), height(h) {
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = w;
        info.bmiHeader.biHeight = -h;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        dc = CreateCompatibleDC(nullptr);
        void* bits = nullptr;
        bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        pixels = static_cast<drift::Color*>(bits);
        if (dc && bitmap) old = SelectObject(dc, bitmap);
    }
    ~Surface() {
        GdiFlush();
        if (dc && old && old != HGDI_ERROR) SelectObject(dc, old);
        if (bitmap) DeleteObject(bitmap);
        if (dc) DeleteDC(dc);
    }
    bool valid() const { return dc && bitmap && pixels && old && old != HGDI_ERROR; }
};

bool run(int width, int height, int sourceWidth = drift::W, int sourceHeight = drift::H) {
    Surface partial(width, height), reference(width, height);
    Surface original((sourceWidth + 7) / 8 * 8, (sourceHeight + 7) / 8 * 8);
    if (!partial.valid() || !reference.valid() || !original.valid()) return false;
    drift::Tiles tiles;
    if (!tiles.open(nullptr, width, height, false, sourceWidth, sourceHeight)) return false;
    drift::Rng random{0x21f15a89u};
    std::vector<drift::Color> source(sourceWidth * sourceHeight);
    for (auto& p : source) p = random.next() & 0xffffff;
    const size_t bytes = size_t(width) * size_t(height) * sizeof(drift::Color);
    for (int frame = 0; frame < 24; ++frame) {
        // Cross tile boundaries, hit bottom padding, and include unchanged frames.
        if (frame % 4 != 3) {
            for (int k = 0; k < 40; ++k) {
                const int x = random.range(0, sourceWidth - 1);
                const int y = k < 8 ? sourceHeight - 1 : random.range(0, sourceHeight - 1);
                source[size_t(y) * sourceWidth + x] = random.next() & 0xffffff;
            }
            if (frame == 8) std::fill(source.begin(), source.end(), 0x00123456u);
        }
        if (!drift::TilesTestAccess::draw(tiles, partial.dc, source.data())) return false;
        GdiFlush();
        std::memset(reference.pixels, 0xa5, bytes);
        for (int y = 0; y < sourceHeight; ++y) {
            auto* destination = original.pixels + size_t(y) * original.width;
            const auto* row = source.data() + size_t(y) * sourceWidth;
            std::memcpy(destination, row, size_t(sourceWidth) * sizeof(drift::Color));
            std::fill(destination + sourceWidth, destination + original.width, row[sourceWidth - 1]);
        }
        for (int y = sourceHeight; y < original.height; ++y)
            std::memcpy(original.pixels + size_t(y) * original.width,
                original.pixels + size_t(sourceHeight - 1) * original.width,
                original.width * sizeof(drift::Color));
        const int scale8 = int(std::ceil(std::max(double(width) / sourceWidth,
            double(height) / sourceHeight) * 8));
        const int left = int(std::floor((width - double(sourceWidth) * scale8 / 8) * .5));
        const int top = int(std::floor((height - double(sourceHeight) * scale8 / 8) * .5));
        SetStretchBltMode(reference.dc, COLORONCOLOR);
        if (!StretchBlt(reference.dc, left, top, original.width * scale8 / 8,
            original.height * scale8 / 8, original.dc, 0, 0,
            original.width, original.height, SRCCOPY)) return false;
        GdiFlush();
        if (std::memcmp(partial.pixels, reference.pixels, bytes) != 0) {
            std::printf("Mismatch %dx%d frame %d\n", width, height, frame);
            return false;
        }
        // A newly invalidated region must reconstruct from the retained DIB.
        if (frame == 12) {
            std::memset(partial.pixels, 0x5a, bytes);
            tiles.repaint(partial.dc);
            GdiFlush();
            if (std::memcmp(partial.pixels, reference.pixels, bytes) != 0) return false;
        }
    }
    tiles.close();
    tiles.close();
    return tiles.open(nullptr, width, height, false, sourceWidth, sourceHeight);
}

bool runSmooth(int width, int height, int sourceWidth = drift::SW, int sourceHeight = drift::SH) {
    Surface output(width, height);
    if (!output.valid()) return false;
    drift::Tiles tiles;
    if (!tiles.open(nullptr, width, height, true, sourceWidth, sourceHeight)) return false;
    std::vector<drift::Color> source(size_t(sourceWidth) * sourceHeight, 0x00123456u);
    const size_t bytes = size_t(width) * height * sizeof(drift::Color);
    std::memset(output.pixels, 0xa5, bytes);
    if (!drift::TilesTestAccess::draw(tiles, output.dc, source.data())) return false;
    for (size_t i = 0; i < size_t(width) * height; ++i)
        if ((output.pixels[i] & 0xffffffu) != 0x00123456u) return false;
    for (int y = 0; y < sourceHeight; ++y)
        for (int x = 0; x < sourceWidth; ++x)
            source[size_t(y) * sourceWidth + x] = x < sourceWidth / 2 ? 0u : 0xffffffu;
    SetStretchBltMode(output.dc, BLACKONWHITE);
    SetBrushOrgEx(output.dc, 3, 5, nullptr);
    if (!drift::TilesTestAccess::draw(tiles, output.dc, source.data())) return false;
    POINT origin{};
    if (GetStretchBltMode(output.dc) != BLACKONWHITE ||
        !GetBrushOrgEx(output.dc, &origin) || origin.x != 3 || origin.y != 5) return false;
    bool interpolated = false;
    if (width >= sourceWidth * 2) {
        for (int x = 0; x < width; ++x) {
            const auto color = output.pixels[size_t(height / 2) * width + x] & 0xffffffu;
            interpolated = interpolated || (color != 0u && color != 0xffffffu);
        }
        if (!interpolated) {
            std::puts("Smooth enlargement has no interpolated colors.");
            return false;
        }
    }
    // A two-axis linear field checks centered cover mapping, the outermost
    // samples, and strip seams against an independently calculated reference.
    for (int y = 0; y < sourceHeight; ++y)
        for (int x = 0; x < sourceWidth; ++x)
            source[size_t(y) * sourceWidth + x] =
                (unsigned(x * 255 / (sourceWidth - 1)) << 16) |
                unsigned(y * 255 / (sourceHeight - 1));
    if (!drift::TilesTestAccess::draw(tiles, output.dc, source.data())) return false;
    const double scale = std::max(double(width) / sourceWidth, double(height) / sourceHeight);
    for (int y = 0; y < height; ++y) {
        const double sy = std::clamp((y + .5 - height * .5) / scale +
            sourceHeight * .5 - .5, 0., double(sourceHeight - 1));
        const int expectedBlue = int(sy * 255 / (sourceHeight - 1));
        for (int x = 0; x < width; ++x) {
            const double sx = std::clamp((x + .5 - width * .5) / scale +
                sourceWidth * .5 - .5, 0., double(sourceWidth - 1));
            const int expectedRed = int(sx * 255 / (sourceWidth - 1));
            const auto color = output.pixels[size_t(y) * width + x];
            if (std::abs(int((color >> 16) & 255u) - expectedRed) > 2 ||
                std::abs(int(color & 255u) - expectedBlue) > 2 ||
                (color & 0xff00u) != 0) return false;
        }
    }
    std::vector<drift::Color> retained(output.pixels, output.pixels + size_t(width) * height);
    std::memset(output.pixels, 0x5a, bytes);
    tiles.repaint(output.dc);
    if (std::memcmp(output.pixels, retained.data(), bytes) != 0) return false;
    tiles.close();
    if (drift::TilesTestAccess::draw(tiles, output.dc, source.data())) return false;
    if (!tiles.open(nullptr, width, height) || !tiles.open(nullptr, width, height, true, sourceWidth, sourceHeight)) return false;
    return drift::TilesTestAccess::draw(tiles, output.dc, source.data());
}
}

int main() {
    const DWORD before = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    drift::Tiles invalid;
    if (invalid.open(nullptr, 0, 1) || invalid.draw(nullptr)) return 1;
    const int sizes[][2] = {{480,300}, {1920,1080}, {1365,767}, {321,199},
        {97,61}, {3840,2160}, {800,601}, {1,1}};
    for (const auto& size : sizes) if (!run(size[0], size[1])) return 2;
    const int smoothSizes[][2] = {{1600,1000}, {1920,1080}, {3840,2160}, {801,601},
        {321,199}, {97,61}, {1,1}};
    for (const auto& size : smoothSizes) if (!runSmooth(size[0], size[1])) return 4;
    if (!run(1920, 1080, 1280, 800) || !run(321, 199, 127, 79)) return 7;
    // Sect uses its own 1280x800 canvas; cover crop, interpolation, strip seams,
    // retained repaint and reopen must all use that canvas rather than SW/SH.
    if (!runSmooth(3840, 2160, 1280, 800) ||
        !runSmooth(801, 601, 1280, 800)) return 5;
    if (invalid.open(nullptr, 1, 1, true, -1, 800) ||
        invalid.open(nullptr, 1, 1, true, 1280, -1)) return 6;
    GdiFlush();
    const DWORD after = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    if (after > before) {
        std::printf("GDI object leak: %lu -> %lu\n", before, after);
        return 3;
    }
    std::puts("Tiles: pixel repaint, smooth interpolation and boundaries, reopen and GDI lifetime pass.");
    return 0;
}
