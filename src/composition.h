#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <dcomp.h>
#include <wrl/client.h>
#include "smooth.h"

namespace drift {
// Single-threaded: the host owns the HWND and retries open after device loss.
class Composition final {
public:
    Composition() = default;
    ~Composition() { close(); }
    Composition(const Composition&) = delete;
    Composition& operator=(const Composition&) = delete;
    // Zero source dimensions select the existing pixel/smooth canvas defaults.
    HRESULT open(HWND hwnd, int targetWidth, int targetHeight,bool smooth,int sourceW=0,int sourceH=0);
    HRESULT draw(const Color* pixels);
    void close();

private:
    UINT width_=W,height_=H;
    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_;
    Microsoft::WRL::ComPtr<IDXGISwapChain1> swap_;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> output_;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> upload_;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> input_;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> pixel_;
    Microsoft::WRL::ComPtr<IDCompositionDevice> composition_;
    Microsoft::WRL::ComPtr<IDCompositionTarget> target_;
    Microsoft::WRL::ComPtr<IDCompositionVisual> visual_;
};
} // namespace drift
