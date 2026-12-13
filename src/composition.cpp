#include "composition.h"
#include "blit_vs.h"
#include "blit_ps.h"

namespace drift {
using Microsoft::WRL::ComPtr;

HRESULT Composition::open(HWND hwnd, int targetWidth, int targetHeight,bool smooth,int sourceW,int sourceH) {
    close();
    width_=sourceW>0?UINT(sourceW):UINT(smooth?SW:W);
    height_=sourceH>0?UINT(sourceH):UINT(smooth?SH:H);
    if (!IsWindow(hwnd) || targetWidth <= 0 || targetHeight <= 0 || sourceW < 0 || sourceH < 0)
        return E_INVALIDARG;

    // Keep failure cleanup in one place, including partially created graphs.
    const HRESULT result = [&]() -> HRESULT {
        HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE,
            nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0,
            D3D11_SDK_VERSION, &device_, nullptr, &context_);
        if (FAILED(hr)) return hr;
        ComPtr<IDXGIDevice1> dxgi;
        hr = device_.As(&dxgi);
        if (FAILED(hr)) return hr;
        hr = dxgi->SetMaximumFrameLatency(1);
        if (FAILED(hr)) return hr;
        ComPtr<IDXGIAdapter> adapter;
        hr = dxgi->GetAdapter(&adapter);
        if (FAILED(hr)) return hr;
        ComPtr<IDXGIFactory2> factory;
        hr = adapter->GetParent(IID_PPV_ARGS(&factory));
        if (FAILED(hr)) return hr;

        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width = width_;
        desc.Height = height_;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount = 2;
        desc.Scaling = DXGI_SCALING_STRETCH;
        desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
        hr = factory->CreateSwapChainForComposition(device_.Get(), &desc,
            nullptr, &swap_);
        if (FAILED(hr)) return hr;
        ComPtr<ID3D11Texture2D> backBuffer;
        hr = swap_->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
        if (FAILED(hr)) return hr;
        hr = device_->CreateRenderTargetView(backBuffer.Get(), nullptr, &output_);
        if (FAILED(hr)) return hr;

        D3D11_TEXTURE2D_DESC texture{};
        texture.Width = width_;
        texture.Height = height_;
        texture.MipLevels = 1;
        texture.ArraySize = 1;
        texture.Format = desc.Format;
        texture.SampleDesc.Count = 1;
        texture.Usage = D3D11_USAGE_DEFAULT;
        texture.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        hr = device_->CreateTexture2D(&texture, nullptr, &upload_);
        if (FAILED(hr)) return hr;
        hr = device_->CreateShaderResourceView(upload_.Get(), nullptr, &input_);
        if (FAILED(hr)) return hr;
        hr = device_->CreateVertexShader(g_blit_vs, sizeof(g_blit_vs),
            nullptr, &vertex_);
        if (FAILED(hr)) return hr;
        hr = device_->CreatePixelShader(g_blit_ps, sizeof(g_blit_ps),
            nullptr, &pixel_);
        if (FAILED(hr)) return hr;

        hr = DCompositionCreateDevice(dxgi.Get(), IID_PPV_ARGS(&composition_));
        if (FAILED(hr)) return hr;
        hr = composition_->CreateTargetForHwnd(hwnd, TRUE, &target_);
        if (FAILED(hr)) return hr;
        hr = composition_->CreateVisual(&visual_);
        if (FAILED(hr)) return hr;
        hr = visual_->SetContent(swap_.Get());
        if (FAILED(hr)) return hr;
        hr = visual_->SetBitmapInterpolationMode(smooth ? DCOMPOSITION_BITMAP_INTERPOLATION_MODE_LINEAR :
            DCOMPOSITION_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
        if (FAILED(hr)) return hr;
        const float scale = std::max(float(targetWidth) / width_,
            float(targetHeight) / height_);
        const D2D_MATRIX_3X2_F matrix{
            scale, 0.f, 0.f, scale,
            (float(targetWidth) - width_ * scale) * .5f,
            (float(targetHeight) - height_ * scale) * .5f};
        hr = visual_->SetTransform(matrix);
        if (FAILED(hr)) return hr;
        hr = target_->SetRoot(visual_.Get());
        if (FAILED(hr)) return hr;
        return composition_->Commit();
    }();
    if (FAILED(result)) close();
    return result;
}

HRESULT Composition::draw(const Color* pixels) {
    if (!pixels) return E_INVALIDARG;
    if (!swap_) return E_UNEXPECTED;
    // Upload only the small shader input; never write a flip back buffer directly.
    context_->UpdateSubresource(upload_.Get(), 0, nullptr, pixels,
        UINT(width_ * sizeof(Color)), 0);
    ID3D11RenderTargetView* output = output_.Get();
    context_->OMSetRenderTargets(1, &output, nullptr);
    const D3D11_VIEWPORT viewport{0.f, 0.f, float(width_), float(height_), 0.f, 1.f};
    context_->RSSetViewports(1, &viewport);
    context_->IASetInputLayout(nullptr);
    context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context_->VSSetShader(vertex_.Get(), nullptr, 0);
    context_->PSSetShader(pixel_.Get(), nullptr, 0);
    ID3D11ShaderResourceView* input = input_.Get();
    context_->PSSetShaderResources(0, 1, &input);
    context_->Draw(3, 0);
    // Present unbinds the flip back buffer; bind it again on the next frame.
    return swap_->Present(1, 0);
}

void Composition::close() {
    if (target_) target_->SetRoot(nullptr);
    if (visual_) visual_->SetContent(nullptr);
    if (composition_) composition_->Commit();
    visual_.Reset();
    target_.Reset();
    composition_.Reset();
    if (context_) {
        context_->ClearState();
        context_->Flush();
    }
    pixel_.Reset();
    vertex_.Reset();
    input_.Reset();
    upload_.Reset();
    output_.Reset();
    swap_.Reset();
    context_.Reset();
    device_.Reset();
}
} // namespace drift
