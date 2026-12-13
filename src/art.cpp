#include "art.h"
#include <windows.h>
#include <compressapi.h>
#include <memory>
#include <new>

namespace drift {
namespace {
bool unpack(int id, std::uint32_t* dest, int width, int height) {
    if (!dest) return false;
    const HMODULE module = GetModuleHandleW(nullptr);
    const HRSRC resource = FindResourceW(module, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!resource) return false;
    const DWORD bytes = SizeofResource(module, resource);
    const HGLOBAL loaded = LoadResource(module, resource);
    const void* data = loaded ? LockResource(loaded) : nullptr;
    if (!data || !bytes) return false;
    DECOMPRESSOR_HANDLE decoder = nullptr;
    if (!CreateDecompressor(COMPRESS_ALGORITHM_XPRESS_HUFF, nullptr, &decoder)) return false;
    const SIZE_T expected = static_cast<SIZE_T>(width) * static_cast<SIZE_T>(height) * 4;
    SIZE_T actual = 0;
    const BOOL ok = Decompress(decoder, data, bytes, dest, expected, &actual);
    CloseDecompressor(decoder);
    if (!ok || actual != expected) return false;
    auto* pixels = reinterpret_cast<unsigned char*>(dest);
    const SIZE_T stride = static_cast<SIZE_T>(width) * 4;
    for (int y = 0; y < height; ++y) {
        auto* row = pixels + static_cast<SIZE_T>(y) * stride;
        for (SIZE_T x = 4; x < stride; ++x)
            row[x] = static_cast<unsigned char>(row[x] + row[x - 4]);
    }
    return true;
}
template<int Id,int Size>
struct SpriteResource {
    std::unique_ptr<std::uint32_t[]> pixels;
    SpriteResource() : pixels(new (std::nothrow) std::uint32_t[Size * Size]) {
        if (pixels && !unpack(Id, pixels.get(), Size, Size)) pixels.reset();
    }
};
}

bool loadSect(std::uint32_t* dest) { return unpack(201, dest, SectWidth, SectHeight); }

const std::uint32_t* portrait() {
    static const SpriteResource<202,PortraitSize> image;
    return image.pixels.get();
}
const std::uint32_t* chibi() {
    static const SpriteResource<203,ChibiSize> image;
    return image.pixels.get();
}
}
