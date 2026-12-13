#pragma once
#include <windows.h>
#include <dcomp.h>
#include <wrl/client.h>
#include "smooth.h"

namespace drift {
// A small layered child supplies pixels. DWM scales a visual bound to that
// child. The application never creates a D3D device or a screen-sized DIB.
class Layer final {
    Microsoft::WRL::ComPtr<IDCompositionDevice> device;
    Microsoft::WRL::ComPtr<IDCompositionTarget> target;
    Microsoft::WRL::ComPtr<IDCompositionVisual> visual;
    HWND source=nullptr;
    HDC dc=nullptr;
    HBITMAP dib=nullptr;
    HGDIOBJ old=nullptr;
    void* bits=nullptr;
    int sourceWidth=W,sourceHeight=H;
public:
    Layer()=default;
    ~Layer(){close();}
    Layer(const Layer&)=delete;
    Layer& operator=(const Layer&)=delete;
    // Zero source dimensions select the existing pixel/smooth canvas defaults.
    bool open(HWND parent,int width,int height,bool smooth,int sourceW=0,int sourceH=0);
    bool draw(const Color* frame);
    void close();
};
} // namespace drift
