#pragma once
// The tray belongs to the controller. This hidden host keeps the original
// window class so the controller can stop a worker without touching Explorer.
namespace shy {
UINT restartMsg=0;
bool modeChanged=false;
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==restartMsg&&restartMsg)msg=WM_CLOSE;
 switch(msg){
 case WM_APP+82:
  if((wp==1||wp==2)&&rangeMode!=int(wp)){
   rangeMode=int(wp);modeChanged=true;
  }
  return 0;
 case WM_ENDSESSION:if(!wp)return 0;[[fallthrough]];
 case WM_DISPLAYCHANGE:case WM_CLOSE:
  DestroyWindow(h);return 0;
 case WM_DESTROY:
  restore();PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,msg,wp,lp);
}
} // namespace shy
