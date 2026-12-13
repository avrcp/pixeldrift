#include "layer.h"
#include <dwmapi.h>
#include <cstring>

namespace drift {
bool Layer::open(HWND parent,int width,int height,bool smooth,int sourceW,int sourceH) {
    close();
    if(!IsWindow(parent) || width<=0 || height<=0 || sourceW<0 || sourceH<0) return false;
    sourceWidth=sourceW?sourceW:(smooth?SW:W);
    sourceHeight=sourceH?sourceH:(smooth?SH:H);
    source=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT,L"STATIC",L"",
        WS_CHILD|WS_VISIBLE,0,0,sourceWidth,sourceHeight,parent,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!source) return false;
    BOOL cloak=TRUE;
    if(FAILED(DwmSetWindowAttribute(source,DWMWA_CLOAK,&cloak,sizeof cloak))) return false;
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth=sourceWidth;
    bmi.bmiHeader.biHeight=-sourceHeight;
    bmi.bmiHeader.biPlanes=1;
    bmi.bmiHeader.biBitCount=32;
    bmi.bmiHeader.biCompression=BI_RGB;
    dc=CreateCompatibleDC(nullptr);
    if(!dc) return false;
    dib=CreateDIBSection(dc,&bmi,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!dib || !bits) return false;
    old=SelectObject(dc,dib);
    if(!old || old==HGDI_ERROR) return false;
    Microsoft::WRL::ComPtr<IUnknown> wrapper;
    const float scale=std::max(float(width)/sourceWidth,float(height)/sourceHeight);
    D2D_MATRIX_3X2_F m{scale,0.f,0.f,scale,(width-scale*sourceWidth)*.5f,(height-scale*sourceHeight)*.5f};
    return SUCCEEDED(DCompositionCreateDevice2(nullptr,IID_PPV_ARGS(&device))) &&
        SUCCEEDED(device->CreateTargetForHwnd(parent,TRUE,&target)) &&
        SUCCEEDED(device->CreateSurfaceFromHwnd(source,&wrapper)) &&
        SUCCEEDED(device->CreateVisual(&visual)) &&
        SUCCEEDED(visual->SetContent(wrapper.Get())) &&
        SUCCEEDED(visual->SetBitmapInterpolationMode(smooth?DCOMPOSITION_BITMAP_INTERPOLATION_MODE_LINEAR:
            DCOMPOSITION_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR)) &&
        SUCCEEDED(visual->SetTransform(m)) &&
        SUCCEEDED(target->SetRoot(visual.Get())) && SUCCEEDED(device->Commit());
}
bool Layer::draw(const Color* frame) {
    if(!frame || !bits || !source) return false;
    SIZE sz{sourceWidth,sourceHeight}; POINT origin{};
    std::memcpy(bits,frame,size_t(sourceWidth)*sourceHeight*sizeof(Color));
    return UpdateLayeredWindow(source,nullptr,nullptr,&sz,dc,&origin,0,nullptr,ULW_OPAQUE)!=FALSE;
}
void Layer::close() {
    if(target) target->SetRoot(nullptr);
    if(device) device->Commit();
    visual.Reset(); target.Reset(); device.Reset();
    if(dc && old && old!=HGDI_ERROR) SelectObject(dc,old);
    if(dib) DeleteObject(dib);
    if(dc) DeleteDC(dc);
    dc=nullptr; old=nullptr; dib=nullptr; bits=nullptr;
    if(source && IsWindow(source) && GetWindowThreadProcessId(source,nullptr)==GetCurrentThreadId())
        DestroyWindow(source);
    source=nullptr;
}
} // namespace drift
