#include "cutout.h"
#include "physics.h"
#include <gdiplus.h>
#include <commoncontrols.h>
#include <memory>
#include <chrono>
#include <dwmapi.h>
using namespace Gdiplus;
using Clock=chrono::steady_clock;
double ms(){return chrono::duration<double,milli>(Clock::now().time_since_epoch()).count();}
struct Surface{
 HDC dc=CreateCompatibleDC(nullptr);HBITMAP bmp,old;DWORD *bits=nullptr;int w,h;
 bool init(int width,int height){
  w=width;h=height;
  BITMAPINFO b={};b.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
  bmp=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&bits,nullptr,0);
  if(!bmp)return false;
  old=(HBITMAP)SelectObject(dc,bmp);return true;
 }
 ~Surface(){if(bits){SelectObject(dc,old);DeleteObject(bmp);}DeleteDC(dc);}
} frame;
vector<unique_ptr<Bitmap>> sprites;
int side,sw,sh,pad;
vector<vector<DWORD>> pixels;
inline DWORD mixPixel(DWORD a,DWORD b,unsigned t){
 const DWORD mask=0xff00ff;
 return (((a&mask)*(256-t)+(b&mask)*t)>>8&mask)|
        ((((a>>8)&mask)*(256-t)+((b>>8)&mask)*t)&0xff00ff00);
}
POINT origin;void stamp(int k,int l,int t,int r,int b){
 auto&i=icons[k];auto&v=motion[i.path];
 double x=i.pos.x+v.rx+origin.x+side*.5,y=i.pos.y+v.ry+origin.y+side*.5;
 double theta=clamp((i.pos.x-i.home.x)*.052+v.vx*.008,-13.,13.)*.01745329252;
 int co=lround(cos(theta)*65536),si=lround(sin(theta)*65536);
 int left=max(l,int(x)-sw/2-26),right=min(r,int(x)+sw/2+27);
 for(int j=max(t,int(y)-side/2-22);j<min(b,int(y)+sh-side/2+18);j++){
  int u=lround((left-x)*co+(j-y)*si)+(pad+side/2)*65536;
  int v0=lround((j-y)*co-(left-x)*si)+(3+side/2)*65536;
  auto dst=frame.bits+j*frame.w+left;
  for(int z=left;z<right;z++,u+=co,v0-=si,dst++){
   unsigned a=unsigned(u)>>16,c=unsigned(v0)>>16;
   if(a>=unsigned(sw-1)||c>=unsigned(sh-1))continue;
   auto f=&pixels[k][c*sw+a];
   if(!(*f|f[1]|f[sw]|f[sw+1]))continue;
   unsigned tx=(u>>8)&255;
   DWORD src=mixPixel(mixPixel(f[0],f[1],tx),mixPixel(f[sw],f[sw+1],tx),(v0>>8)&255);
   unsigned alpha=src>>24;
   if(alpha)*dst=alpha==255?src:src+mixPixel(*dst,0,alpha+1);
  }
 }
}

bool cache(){
 side=round(gap.x*.626);sw=gap.x;sh=gap.y;pad=(sw-side)/2;
 LOGFONTW lf={};SystemParametersInfoW(SPI_GETICONTITLELOGFONT,sizeof(lf),&lf,0);
 Font font(frame.dc,&lf);
 StringFormat fmt;fmt.SetAlignment(StringAlignmentCenter);fmt.SetTrimming(StringTrimmingEllipsisCharacter);
 fmt.SetFormatFlags(StringFormatFlagsLineLimit);
 SolidBrush white(Color(255,255,255,255)),black(Color(120,0,0,0));
 sprites.clear();sprites.resize(icons.size());
 IImageList* images=nullptr;
 SHGetImageList(SHIL_JUMBO,__uuidof(IImageList),(void**)&images);
 for(size_t k=0;k<icons.size();k++){
  auto&i=icons[k];if(!i.movable)continue;
  SHFILEINFOW info={};
  if(!SHGetFileInfoW(i.path.c_str(),0,&info,sizeof(info),SHGFI_SYSICONINDEX|SHGFI_DISPLAYNAME)){i.movable=false;continue;}
  HICON icon=nullptr;
  if(images)images->GetIcon(info.iIcon,ILD_TRANSPARENT,&icon);
  if(!icon)SHGetFileInfoW(i.path.c_str(),0,&info,sizeof(info),SHGFI_ICON|SHGFI_LARGEICON|SHGFI_DISPLAYNAME),icon=info.hIcon;
  if(!icon){i.movable=false;continue;}
  ICONINFO ii={};GetIconInfo(icon,&ii);BITMAP bm={};
  GetObject(ii.hbmColor,sizeof(bm),&bm);
  int n=bm.bmWidth?bm.bmWidth:side;
  Surface src;if(!src.init(n,n))return false;
  DrawIconEx(src.dc,0,0,icon,n,n,0,nullptr,DI_NORMAL);GdiFlush();
  DestroyIcon(icon);DeleteObject(ii.hbmColor);DeleteObject(ii.hbmMask);
  int extent=0;
  for(int y=0;y<n;y++)for(int x=0;x<n;x++)if(src.bits[y*n+x]>>24)extent=max(extent,max(x,y)+1);
  if(!extent){i.movable=false;continue;}
  if(extent<n/2)n=extent;
  Bitmap image(src.w,src.h,src.w*4,PixelFormat32bppPARGB,(BYTE*)src.bits);
  sprites[k]=make_unique<Bitmap>(sw,sh,PixelFormat32bppPARGB);
  Graphics g(sprites[k].get());g.Clear(Color(0,0,0,0));g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
  g.DrawImage(&image,Rect(pad,3,side,side),0,0,n,n,UnitPixel);
  g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
  wstring name=fs::path(i.path).stem().wstring();
  RectF box(1,side+5,sw-2,sh-side-6);
  for(int j=-1;j<=1;j++)for(int l=0;l<=2;l++){
   RectF b=box;b.Offset(j,l);g.DrawString(name.c_str(),-1,&font,b,&fmt,&black);
  }
  g.DrawString(name.c_str(),-1,&font,box,&fmt,&white);
 }
 if(images)images->Release();
 pixels.clear();pixels.resize(icons.size());
 for(size_t k=0;k<sprites.size();k++)if(sprites[k]){
  BitmapData data={};Rect rc(0,0,sw,sh);
  if(sprites[k]->LockBits(&rc,ImageLockModeRead,PixelFormat32bppPARGB,&data)!=Ok)return false;
  pixels[k].resize(sw*sh);
  for(int j=0;j<sh;j++)memcpy(pixels[k].data()+j*sw,(BYTE*)data.Scan0+j*data.Stride,sw*4);
  sprites[k]->UnlockBits(&data);
 }
 return true;
}
void refresh(){restore();if(!scan()||!cache())paused=true;}

int painted=0;bool sleeping=false;POINT previous={-1,-1};
int maskChanges=0;
bool maskHomes(const vector<size_t>& ids){
 if(masked&&covered==ids)return true;
 RECT bounds;GetWindowRect(iconPane,&bounds);
 HRGN region=CreateRectRgn(0,0,bounds.right-bounds.left,bounds.bottom-bounds.top);
 if(!region)return false;
 for(auto k:ids){
  POINT pt=icons[k].home;
  int x=pt.x+origin.x-pad-bounds.left,y=pt.y+origin.y-3-bounds.top;
  HRGN cut=CreateRectRgn(x,y,x+sw,y+sh);
  int ok=CombineRgn(region,region,cut,RGN_DIFF);DeleteObject(cut);
  if(!ok){DeleteObject(region);return false;}
 }
 if(!masked&&!SetPropW(iconPane,marker,(HANDLE)(ULONG_PTR)GetCurrentProcessId())){DeleteObject(region);return false;}
 masked=true;
 if(!SetWindowRgn(iconPane,region,TRUE)){DeleteObject(region);unmask();return false;}
 covered=ids;maskChanges++;return true;
}
bool draw(bool show){
 int l=frame.w,r=0,t=frame.h,b=0;
 vector<size_t> active;
 for(size_t k=0;k<icons.size();k++){
  auto&i=icons[k];if(!i.movable||same(i.pos,i.home))continue;
  active.push_back(k);
  for(auto p:{i.home,i.pos}){
   int x=p.x+origin.x-pad,y=p.y+origin.y-3;
   l=min(l,x-18);t=min(t,y-18);r=max(r,x+sw+18);b=max(b,y+sh+18);
  }
 }
 if(active.empty()){unmask();if(show&&IsWindowVisible(layer))ShowWindow(layer,SW_HIDE);return true;}
 l=max(0,l);t=max(0,t);r=min(frame.w,r);b=min(frame.h,b);
 if(l>=r||t>=b)return false;
 for(int y=t;y<b;y++)memset(frame.bits+y*frame.w+l,0,4*(r-l));
 for(auto k:active)stamp(k,l,t,r,b);
 POINT src={l,t},dst={l,t};SIZE size={r-l,b-t};BLENDFUNCTION blend={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
 if(!UpdateLayeredWindow(layer,nullptr,&dst,&size,frame.dc,&src,0,&blend,ULW_ALPHA))return false;
 if(show&&!maskHomes(active))return false;
 painted++;
 if(show&&!IsWindowVisible(layer)){
  HWND root=GetAncestor(listwin,GA_ROOT),above=GetWindow(root,GW_HWNDPREV);
  if(above==layer)above=GetWindow(layer,GW_HWNDPREV);
  SetWindowPos(layer,above?above:HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
 }
 return true;
}
#include "tray.h"
double releaseAt=0;
LRESULT CALLBACK surfaceProc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
 if(msg==WM_LBUTTONDOWN||msg==WM_RBUTTONDOWN||msg==WM_MBUTTONDOWN){
  restore();releaseAt=ms()+1700;return 0;
 }
 return DefWindowProcW(h,msg,wp,lp);
}
bool desktopHit(HWND hit,POINT p){
 if(hit==listwin||hit==layer)return true;
 if(!masked)return false;
 HWND root=GetAncestor(hit,GA_ROOT);
 if(root==GetAncestor(listwin,GA_ROOT))return true;
 wchar_t name[80]={};GetClassNameW(root,name,80);
 if(wcscmp(name,L"WorkerW")&&root!=GetDesktopWindow())return false;
 for(auto k:covered){
  auto q=icons[k].home;
  int dx=p.x-q.x-origin.x+pad,dy=p.y-q.y-origin.y+3;
  if(dx>=0&&dx<sw&&dy>=0&&dy<sh)return true;
 }
 return false;
}
int test(bool visible){
 ofstream out(visible?"sync-test.txt":"layer-test.txt");int holes=0,ordered=0;double startSync=ms();
 vector<double> costs;int changed=0,live=0;
 for(auto&v:sprites)if(v)live++;
 for(int k=0;k<260;k++){
  POINT m={gap.x*3+min(k,90)*gap.x/18,gap.y*4};
  if(k>=150)m={-5000,-5000};
  double start=ms();step(m,10000+k*16,.016);
  if(!draw(visible)){out<<"error "<<GetLastError();return 3;}
  if(visible&&k<150){
   if(k==48&&masked){
    HRGN g=CreateRectRgn(0,0,0,0);GetWindowRgn(iconPane,g);
    for(auto id:covered){
     auto p=icons[id].home;int x=p.x+origin.x+side/2,y=p.y+origin.y+side/2;
     if(!PtInRegion(g,x,y)&&!frame.bits[y*frame.w+x]){
      holes++;
      HWND under=WindowFromPoint({x,y});
      if(desktopHit(under,{x,y}))out<<"desktop ";
     }
    }
    DeleteObject(g);
   }
   DwmFlush();
   if(IsWindowVisible(layer)&&GetWindow(layer,GW_HWNDNEXT)==GetAncestor(listwin,GA_ROOT))ordered++;
  }
  if(k==149)out<<"sync_ms "<<ms()-startSync<<" ordered "<<ordered<<" ";
  if(k<90)costs.push_back(ms()-start);
 }
 sort(costs.begin(),costs.end());
 for(auto&i:icons){POINT p;if(FAILED(view->GetItemPosition(i.id,&p))||!same(p,i.home))changed++;}
 int nonempty=0;
 for(auto&tile:pixels)if(!tile.empty()&&any_of(tile.begin(),tile.begin()+sw*side,[](DWORD c){return c>>24;}))nonempty++;
 out<<"mask_updates "<<maskChanges<<" holes "<<holes<<" restored "<<!masked<<" nonempty "<<nonempty<<" sprites "<<live<<" submitted "<<painted<<" median_ms "<<costs[45]<<" p95_ms "<<costs[85]<<" max_ms "<<costs.back()<<" changed "<<changed<<" away "<<moved()<<endl;
 return !live||!painted||changed||moved();
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR arg,int){
 SetProcessDPIAware();if(wstring(arg).find(L"/watch ")==0)return watch(arg);CoInitialize(nullptr);
 HANDLE lock=CreateMutexW(nullptr,FALSE,L"Local\\ZiLingShyIcon2026");
 if(!lock||GetLastError()==ERROR_ALREADY_EXISTS){
  HWND old=FindWindowW(L"ZiLingShyIcons",nullptr);if(old&&!*arg)PostMessageW(old,WM_CLOSE,0,0);return 0;
 }
 GdiplusStartupInput input;ULONG_PTR token;if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 2;
 if(!connectDesktop()||!scan())return 4;
 SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);MapWindowPoints(0,listwin,(POINT*)&work,2);
 ClientToScreen(listwin,&origin);
 int w=GetSystemMetrics(SM_CXSCREEN),h=GetSystemMetrics(SM_CYSCREEN);
 if(!frame.init(w,h)||!cache())return 6;
 WNDCLASSW c={};c.hInstance=inst;c.lpszClassName=L"ZiLingShyIcons";c.lpfnWndProc=proc;RegisterClassW(&c);
 host=CreateWindowW(c.lpszClassName,L"胆小图标",0,0,0,0,0,0,0,inst,0);
 c.lpszClassName=L"ShySurface";c.lpfnWndProc=surfaceProc;c.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&c);
 layer=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,c.lpszClassName,L"",WS_POPUP,0,0,0,0,0,0,inst,0);
 if(!layer||!host||!arm())return 7;
 if(wstring(arg)==L"/test"||wstring(arg)==L"/sync")return test(wstring(arg)==L"/sync");
 tray.cbSize=sizeof(tray);tray.hWnd=host;tray.uID=1;tray.uCallbackMessage=WM_APP+2;
 tray.hIcon=LoadIconW(0,IDI_INFORMATION);tray.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;wcscpy(tray.szTip,L"胆小图标");
 if(!Shell_NotifyIconW(NIM_ADD,&tray))return 5;
 tip();restartMsg=RegisterWindowMessageW(L"TaskbarCreated");
 RegisterHotKey(host,1,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_F8);RegisterHotKey(host,2,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_F9);
 double last=0,inspect=0;MSG msg={};bool active=false;
 while(IsWindow(host)){
  while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessage(&msg);}
  if(!IsWindow(host)||!IsWindow(listwin))break;
  POINT p;GetCursorPos(&p);HWND hit=WindowFromPoint(p);
  double now=ms();
  bool desktop=!paused&&now>=releaseAt&&desktopHit(hit,p)&&IsWindowVisible(listwin)
   &&!(GetAsyncKeyState(VK_SHIFT)&0x8000)&&!(GetAsyncKeyState(VK_LBUTTON)&0x8000)&&!(GetAsyncKeyState(VK_RBUTTON)&0x8000);
  if(desktop){
   if(now>inspect){
    inspect=now+2500;int n=0;
    bool dirty=FAILED(view->ItemCount(SVGIO_ALLVIEW,&n))||n!=(int)icons.size();
    for(auto&i:icons){POINT q;if(dirty||FAILED(view->GetItemPosition(i.id,&q))||!same(q,i.home)){dirty=true;break;}}
    if(dirty){refresh();continue;}
   }
   ScreenToClient(listwin,&p);
   static int quiet=0;
   if(!active||!same(p,previous)||!IsWindowVisible(layer)){quiet=0;sleeping=false;}
   previous=p;
   if(!sleeping){
   vector<POINT> prior;for(auto&i:icons)prior.push_back(i.pos);
   step(p,(ULONGLONG)now,clamp((now-last)*.001,.003,.024));last=now;
   bool changed=false;for(size_t k=0;k<icons.size();k++)if(!same(icons[k].pos,prior[k])){changed=true;break;}
   quiet=changed?0:quiet+1;
   sleeping=quiet>12&&rangeMode==1;
   if(!draw(true)){restore();paused=true;tip();}
   }
  }else if(active)restore();
  active=desktop;
  if(active&&!sleeping&&moved()&&SUCCEEDED(DwmFlush()))continue;
  MsgWaitForMultipleObjectsEx(0,nullptr,active?12:50,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
 }
 unmask();DestroyWindow(layer);sprites.clear();GdiplusShutdown(token);CloseHandle(lock);return 0;
}


