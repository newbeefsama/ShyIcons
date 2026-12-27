#include "cutout.h"
#include "physics.h"
#include <gdiplus.h>
#include <commoncontrols.h>
#include <memory>
#include <chrono>
#include <dwmapi.h>
#include "tray.h"
namespace shy {
using namespace Gdiplus;
using Clock=chrono::steady_clock;
double ms(){return chrono::duration<double,milli>(Clock::now().time_since_epoch()).count();}
struct Surface{
 HDC dc=nullptr;HBITMAP bmp=nullptr,old=nullptr;DWORD *bits=nullptr;int w,h;
 bool init(int width,int height){
  if(width<=0||height<=0||!(dc=CreateCompatibleDC(nullptr)))return false;
  w=width;h=height;
  BITMAPINFO b={};b.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB,0,0,0,0,0};
  bmp=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&bits,nullptr,0);
  if(!bmp)return false;
  old=(HBITMAP)SelectObject(dc,bmp);return old!=nullptr;
 }
 ~Surface(){if(old)SelectObject(dc,old);if(bmp)DeleteObject(bmp);if(dc)DeleteDC(dc);}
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
 side=min(int(round(gap.x*.626)),int(gap.y)-7);sw=gap.x;sh=gap.y;pad=(sw-side)/2;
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
  Surface src;if(!src.init(n,n)){
   DestroyIcon(icon);DeleteObject(ii.hbmColor);DeleteObject(ii.hbmMask);
   if(images)images->Release();
   return false;
  }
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
bool maskHomes(const vector<size_t>& ids){
 if(!guardian||WaitForSingleObject(guardian,0)!=WAIT_TIMEOUT)return false;
 if(masked){
  if(GetPropW(iconPane,marker)!=(HANDLE)(ULONG_PTR)GetCurrentProcessId())return false;
  if(covered==ids)return true;
 }else if(!availablePane())return false;
 RECT bounds;if(!GetWindowRect(iconPane,&bounds))return false;
 HRGN region=CreateRectRgn(0,0,bounds.right-bounds.left,bounds.bottom-bounds.top);
 if(!region)return false;
 for(auto k:ids){
  POINT pt=icons[k].home;
  int x=pt.x+origin.x-pad-bounds.left,y=pt.y+origin.y-3-bounds.top;
  HRGN cut=CreateRectRgn(x,y,x+sw,y+sh);
  if(!cut){DeleteObject(region);return false;}
  int ok=CombineRgn(region,region,cut,RGN_DIFF);DeleteObject(cut);
  if(!ok||ok==NULLREGION){DeleteObject(region);return false;}
 }
 if(!masked&&!SetPropW(iconPane,marker,(HANDLE)(ULONG_PTR)GetCurrentProcessId())){DeleteObject(region);return false;}
 masked=true;
 if(!SetWindowRgn(iconPane,region,TRUE)){DeleteObject(region);unmask();return false;}
 covered=ids;return true;
}
bool draw(){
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
 if(active.empty()){if(IsWindowVisible(layer))ShowWindow(layer,SW_HIDE);return unmask();}
 l=max(0,l);t=max(0,t);r=min(frame.w,r);b=min(frame.h,b);
 if(l>=r||t>=b)return false;
 for(int y=t;y<b;y++)memset(frame.bits+y*frame.w+l,0,4*(r-l));
 for(auto k:active)stamp(k,l,t,r,b);
 POINT src={l,t},dst={l,t};SIZE size={r-l,b-t};BLENDFUNCTION blend={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
 if(!UpdateLayeredWindow(layer,nullptr,&dst,&size,frame.dc,&src,0,&blend,ULW_ALPHA))return false;
 if(!maskHomes(active))return false;
 if(!IsWindowVisible(layer)){
  HWND root=GetAncestor(listwin,GA_ROOT),above=GetWindow(root,GW_HWNDPREV);
  if(above==layer)above=GetWindow(layer,GW_HWNDPREV);
  if(!SetWindowPos(layer,above?above:HWND_TOP,0,0,0,0,
                   SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW))return false;
 }
 return true;
}
LRESULT CALLBACK surfaceProc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==WM_NCHITTEST)return HTTRANSPARENT;
 if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
 return DefWindowProcW(h,msg,wp,lp);
}

bool desktopRoot(HWND root){
 if(!root)return false;
 if(root==GetAncestor(listwin,GA_ROOT)||root==GetDesktopWindow())return true;
 DWORD shell=0,other=0;
 GetWindowThreadProcessId(listwin,&shell);GetWindowThreadProcessId(root,&other);
 if(!shell||shell!=other)return false;
 wchar_t name[80]={};GetClassNameW(root,name,80);
 return !wcscmp(name,L"WorkerW")||!wcscmp(name,L"Progman");
}
bool desktopHit(HWND hit,POINT p){
 if(hit==listwin||hit==layer)return true;
 if(IsChild(listwin,hit))return false;
 if(!masked||!desktopRoot(GetAncestor(hit,GA_ROOT)))return false;
 // Explorer's list is deliberately absent at the original icon rectangle.
 for(auto k:covered){
  auto q=icons[k].home;
  int dx=p.x-q.x-origin.x+pad,dy=p.y-q.y-origin.y+3;
  if(dx>=0&&dx<sw&&dy>=0&&dy<sh)return true;
 }
 return false;
}
double releaseAt=0;
bool eligible(POINT& point,double now){
 for(int key:{VK_LBUTTON,VK_RBUTTON,VK_MBUTTON,VK_XBUTTON1,VK_XBUTTON2}){
  if(GetAsyncKeyState(key)&0x8000){
   releaseAt=now+GetDoubleClickTime()+120;
   return false;
  }
 }
 if(now<releaseAt||!IsWindowVisible(listwin)||!GetCursorPos(&point))return false;
 for(int key:{VK_SHIFT,VK_CONTROL,VK_MENU,VK_LWIN,VK_RWIN})
  if(GetAsyncKeyState(key)&0x8000)return false;
 HWND active=GetForegroundWindow();
 if(!desktopRoot(GetAncestor(active,GA_ROOT)))return false;
 GUITHREADINFO info={};info.cbSize=sizeof(info);
 if(!GetGUIThreadInfo(0,&info)||info.hwndCapture||
    (info.flags&(GUI_INMENUMODE|GUI_INMOVESIZE|GUI_POPUPMENUMODE|GUI_SYSTEMMENUMODE)))return false;
 if(info.hwndFocus&&IsChild(listwin,info.hwndFocus))return false;
 if(!desktopHit(WindowFromPoint(point),point)||!ScreenToClient(listwin,&point))return false;
 return PtInRect(&work,point)!=FALSE;
}

bool changedLayout(){
 int n=0;
 POINT spacing={},offset={};
 if(!ClientToScreen(listwin,&offset)||!same(origin,offset)||FAILED(view->GetSpacing(&spacing))||
    !same(gap,spacing)||FAILED(view->ItemCount(SVGIO_ALLVIEW,&n))||n!=(int)icons.size())return true;
 for(auto&i:icons){
  POINT q;
  if(FAILED(view->GetItemPosition(i.id,&q))||!same(q,i.home))return true;
 }
 return false;
}
bool refresh(){
 if(!restore()||!ClientToScreen(listwin,&origin)||
    !SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0))return false;
 OffsetRect(&work,-origin.x,-origin.y);
 return scan()&&cache();
}

// Deterministic offscreen test with a mock grid. No Explorer, windows,
// cutouts, control messages, links, input or watchdog processes.
int selfTest(){
 gap={80,90};origin={};work={0,0,1280,720};
 sw=gap.x;sh=gap.y;side=50;pad=15;
 if(!frame.init(work.right,work.bottom))return 20;
 for(int y=0;y<5;++y)for(int x=0;x<5;++x){
  POINT p={20+80*x,8+90*y};
  icons.push_back({nullptr,p,p,to_wstring(icons.size()),x!=4,0});
  pixels.emplace_back(sw*sh,0);
  for(int row=3;row<side+3;++row)for(int col=pad;col<side+pad;++col)
   pixels.back()[row*sw+col]=0xff60a0f0;
 }
 for(int mode:{1,2}){
  rangeMode=mode;
  bool animated=false;
  for(int k=0;k<470;++k){
   vector<POINT> prior;
   for(auto&i:icons)prior.push_back(i.pos);
   POINT m=k<140?POINT{72+k,145}:POINT{-8000,-8000};
   step(m,10000+k*16,.016);
   for(size_t j=0;j<icons.size();++j){
    auto&i=icons[j];
    if(!i.movable&&!same(i.pos,i.home))return 21;
    if(hypot(i.pos.x-prior[j].x,i.pos.y-prior[j].y)>16.)return 22;
    if(!same(i.pos,i.home)&&!animated){
     stamp(int(j),0,0,frame.w,frame.h);
     int center=(i.pos.y+side/2)*frame.w+i.pos.x+side/2;
     if(!(frame.bits[center]>>24))return 23;
     animated=true;
    }
   }
  }
  if(!animated||moved())return 24+mode;
  motion.clear();
 }
 return 0;
}

int worker(HINSTANCE inst,HANDLE parent){
 if(!connectDesktop())return 4;
 if(!frame.init(GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)))return 6;
 WNDCLASSW c={};c.hInstance=inst;c.lpszClassName=L"ZiLingShyIcons";c.lpfnWndProc=proc;
 if(!RegisterClassW(&c))return 7;
 host=CreateWindowW(c.lpszClassName,L"胆小图标",0,0,0,0,0,0,0,inst,0);
 c.lpszClassName=L"ShySurface";c.lpfnWndProc=surfaceProc;
 if(!RegisterClassW(&c))return 7;
 layer=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW,
                       c.lpszClassName,L"",WS_POPUP,0,0,0,0,0,0,inst,0);
 if(!layer||!host||!refresh())return 6;
 if(WaitForSingleObject(parent,0)!=WAIT_TIMEOUT)return 0;
 if(!arm())return 7;
 restartMsg=RegisterWindowMessageW(L"TaskbarCreated");
 HANDLE stop[]={parent,guardian};
 double last=0,inspect=ms()+2500,lastMove=0;
 bool active=false,sleeping=false,returning=false;
 int quiet=0;
 POINT previous={};
 MSG msg={};
 while(IsWindow(host)){
  while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
   if(msg.message==WM_QUIT)return 0;
   TranslateMessage(&msg);DispatchMessageW(&msg);
  }
  if(!IsWindow(host)||!IsWindow(layer)||!IsWindow(listwin)||GetParent(listwin)!=iconPane)break;
  if(WaitForMultipleObjects(2,stop,FALSE,0)!=WAIT_TIMEOUT)break;
  POINT p={};
  double now=ms();
  bool desktop=eligible(p,now);
  if(desktop){
   // Never wait on Explorer's COM calls with a live clipping region.
   if(now>=inspect && !masked){
    inspect=now+2500;
    if(changedLayout()){
     if(!refresh())return 6;
     active=false;continue;
    }
   }
   if(!active||!same(p,previous)||modeChanged){
    quiet=0;sleeping=false;returning=false;lastMove=now;
    modeChanged=false;
   }
   previous=p;
   // Let an idle pointer rest over a real, clickable icon.
   if(!returning&&now-lastMove>3400){
    returning=true;sleeping=false;quiet=0;
   }
   if(!sleeping){
    vector<POINT> prior;prior.reserve(icons.size());
    for(auto&i:icons)prior.push_back(i.pos);
    step(returning?POINT{-100000,-100000}:p,(ULONGLONG)now,clamp((now-last)*.001,.003,.024));
    last=now;
    bool changed=false;
    for(size_t k=0;k<icons.size();++k)if(!same(icons[k].pos,prior[k])){changed=true;break;}
    quiet=changed?0:quiet+1;
    sleeping=returning?!moved():(quiet>12&&rangeMode==1);
    if(!draw())return 8;
   }
  }else if(active){
   if(!restore())return 8;
   inspect=now+300;
  }
  active=desktop;
  if(active&&!sleeping&&moved()&&SUCCEEDED(DwmFlush()))continue;
  DWORD wait=active?(masked||!sleeping?12:35):70;
  DWORD status=MsgWaitForMultipleObjectsEx(2,stop,wait,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
  if(status!=WAIT_TIMEOUT&&status!=WAIT_OBJECT_0+2)break;
 }
 return 0;
}

int run(HINSTANCE instance,const wstring& args){
 if(args.rfind(L"/watch ",0)==0)return watch(args);
 if(args==L"/shy-test")return selfTest();
 wistringstream in(args);
 wstring command,extra;
 DWORD parentPid=0;
 if(!(in>>command>>parentPid>>rangeMode)||command!=L"/shy"||!parentPid||
    parentPid==GetCurrentProcessId()||(rangeMode!=1&&rangeMode!=2)||(in>>extra))return 1;
 HANDLE parent=OpenProcess(SYNCHRONIZE,FALSE,parentPid);
 if(!parent)return 1;
 HANDLE lock=CreateMutexW(nullptr,FALSE,L"Local\\ZiLingShyIcon2026");
 if(!lock||GetLastError()==ERROR_ALREADY_EXISTS){
  if(lock)CloseHandle(lock);
  CloseHandle(parent);
  return 3;
 }
 SetProcessDPIAware();
 int result=2;
 if(SUCCEEDED(CoInitialize(nullptr))){
  GdiplusStartupInput input;ULONG_PTR token;
  if(GdiplusStartup(&token,&input,nullptr)==Ok){
   result=worker(instance,parent);
   restore();
   if(IsWindow(host))DestroyWindow(host);
   if(IsWindow(layer))DestroyWindow(layer);
   if(guardian)CloseHandle(guardian);
   sprites.clear();clearIcons();
   if(view)view->Release();
   GdiplusShutdown(token);
  }
  CoUninitialize();
 }
 CloseHandle(parent);CloseHandle(lock);
 return result;
}
} // namespace shy

int shyMain(HINSTANCE instance,const wchar_t* args){
 return shy::run(instance,args?args:L"");
}
