// Optional 16:10 raised-desktop color smoke test. No screenshots are saved.
#include <windows.h>
#include <dwmapi.h>
#include <cstdio>
#include <cmath>
#include "scenes.h"
using namespace drift;
static World world;
int main(int argc, char**argv) {
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  int s=argc>1?atoi(argv[1]):0;
  if(!validScene(s) || !world.reset(Scene(s)))return 1;
  world.render(.65,100);
  HWND prog=FindWindowW(L"Progman",nullptr);
  HWND h=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TOPMOST,L"STATIC",L"",WS_POPUP,100,200,480,300,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
  HTHUMBNAIL t=nullptr;
  if(FAILED(DwmRegisterThumbnail(h,prog,&t)))return 1;
  SIZE size{}; DwmQueryThumbnailSourceSize(t,&size);
  if(size.cx*world.height() != size.cy*world.width()){std::puts("Visual check requires a 16:10 desktop");return 4;}
  DWM_THUMBNAIL_PROPERTIES p{};
  p.dwFlags=DWM_TNP_VISIBLE|DWM_TNP_OPACITY|DWM_TNP_RECTDESTINATION;
  p.opacity=255;p.fVisible=TRUE;p.rcDestination={0,0,480,300};
  if(FAILED(DwmUpdateThumbnailProperties(t,&p)))return 2;
  ShowWindow(h,SW_SHOWNOACTIVATE);UpdateWindow(h);
  DwmFlush();Sleep(450);
  HDC dc=GetDC(nullptr);HDC tmp=CreateCompatibleDC(dc);
  HBITMAP bm=CreateCompatibleBitmap(dc,480,300);
  auto prev=SelectObject(tmp,bm);
  BitBlt(tmp,0,0,480,300,dc,100,200,SRCCOPY|CAPTUREBLT);
  int good=0,count=0;
  for(int y=10;y<290;y+=8)for(int x=23;x<470;x+=7){
    COLORREF v=GetPixel(tmp,x,y);int sx=(2*x+1)*world.width()/(2*480),sy=(2*y+1)*world.height()/(2*300);
    auto c=world.frame[sy*world.width()+sx];
    int d=abs(int(GetRValue(v))-int(c>>16))+abs(int(GetGValue(v))-int((c>>8)&255))+abs(int(GetBValue(v))-int(c&255));
    if(d<38)++good;
    ++count;
  }
  printf("DWM top-level %ldx%ld, scene=%d, color matches=%d/%d (%.1f%%)\n",size.cx,size.cy,s,good,count,100.*good/count);
  SelectObject(tmp,prev);DeleteObject(bm);DeleteDC(tmp);ReleaseDC(nullptr,dc);
  DwmUnregisterThumbnail(t);DestroyWindow(h);
  return good*100>count*65?0:3;
}
