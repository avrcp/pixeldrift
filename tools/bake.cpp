#include "art.h"
#include <windows.h>
#include <wincodec.h>
#include <compressapi.h>
#include <wrl/client.h>
#include <cstdio>
#include <string>
#include <vector>

using Microsoft::WRL::ComPtr;

namespace {
bool bake(IWICImagingFactory* factory, const wchar_t* source, const std::wstring& target,
          UINT width, UINT height, bool portrait) {
    ComPtr<IWICBitmapDecoder> decoder;
    HRESULT hr = factory->CreateDecoderFromFilename(source, nullptr, GENERIC_READ,
        WICDecodeMetadataCacheOnLoad, &decoder);
    ComPtr<IWICBitmapFrameDecode> frame;
    if (SUCCEEDED(hr)) hr = decoder->GetFrame(0, &frame);
    ComPtr<IWICBitmapScaler> scaler;
    if (SUCCEEDED(hr)) hr = factory->CreateBitmapScaler(&scaler);
    if (SUCCEEDED(hr)) hr = scaler->Initialize(frame.Get(), width, height, WICBitmapInterpolationModeFant);
    ComPtr<IWICFormatConverter> converter;
    if (SUCCEEDED(hr)) hr = factory->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr)) hr = converter->Initialize(scaler.Get(), portrait ? GUID_WICPixelFormat32bppPBGRA :
        GUID_WICPixelFormat32bppBGR, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom);
    const UINT stride = width * 4;
    const UINT size = stride * height;
    std::vector<unsigned char> pixels(size);
    if (SUCCEEDED(hr)) hr = converter->CopyPixels(nullptr, stride, size, pixels.data());
    if (FAILED(hr)) {
        std::fwprintf(stderr, L"WIC failed for %ls: 0x%08lX\n", source, static_cast<unsigned long>(hr));
        return false;
    }
    if (!portrait) for (UINT i = 3; i < size; i += 4) pixels[i] = 0;
    // Reversible per-channel horizontal differences, independently for each row.
    for (UINT y = 0; y < height; ++y) {
        auto* row = pixels.data() + static_cast<size_t>(y) * stride;
        for (UINT x = stride; x-- > 4;) row[x] = static_cast<unsigned char>(row[x] - row[x - 4]);
    }
    COMPRESSOR_HANDLE compressor = nullptr;
    if (!CreateCompressor(COMPRESS_ALGORITHM_XPRESS_HUFF, nullptr, &compressor)) return false;
    SIZE_T capacity = 0;
    const BOOL query = Compress(compressor, pixels.data(), pixels.size(), nullptr, 0, &capacity);
    if ((!query && GetLastError() != ERROR_INSUFFICIENT_BUFFER) || !capacity) {
        CloseCompressor(compressor);
        return false;
    }
    std::vector<unsigned char> packed(capacity);
    SIZE_T written = 0;
    const BOOL ok = Compress(compressor, pixels.data(), pixels.size(), packed.data(), packed.size(), &written);
    CloseCompressor(compressor);
    if (!ok) return false;
    FILE* file = nullptr;
    if (_wfopen_s(&file, target.c_str(), L"wb") != 0 || !file) return false;
    const bool saved = std::fwrite(packed.data(), 1, written, file) == written;
    const int closed = std::fclose(file);
    std::wprintf(L"%ls: %u -> %zu bytes\n", source, size, written);
    return saved && closed == 0;
}
}

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) {
        std::fwprintf(stderr, L"Usage: bake.exe output-directory (run from project root)\n");
        return 1;
    }
    const HRESULT initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(initialized)) return 1;
    int result = 1;
    {
        ComPtr<IWICImagingFactory> factory;
        const HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(&factory));
        if (SUCCEEDED(hr)) {
            const std::wstring directory(argv[1]);
            if (bake(factory.Get(), L"src\\assets\\sect.png", directory + L"\\sect.bin", drift::SectWidth, drift::SectHeight, false) &&
                bake(factory.Get(), L"src\\assets\\qinglan.png", directory + L"\\portrait.bin", drift::PortraitSize, drift::PortraitSize, true) &&
                bake(factory.Get(), L"src\\assets\\chibi.png", directory + L"\\chibi.bin", drift::ChibiSize, drift::ChibiSize, true)) result = 0;
        }
    }
    CoUninitialize();
    return result;
}
