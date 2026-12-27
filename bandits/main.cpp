#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <vector>
#include "desktop.h"

using namespace std;
using namespace Gdiplus;
#include "scene.h"
#include "tray.h"
#include "worker.h"
using namespace raid;

namespace {
constexpr wchar_t hostName[]=L"CyberBandits.Desktop.Host";
constexpr UINT showStatus=WM_APP+20;
constexpr UINT setFeature=WM_APP+21;
Tray tray;
HWND layer=nullptr;
bool resizeNeeded=false;

double seconds(){
    return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();
}
bool down(int key){return (GetAsyncKeyState(key)&0x8000)!=0;}
bool busy(){
    for(int key:{VK_LBUTTON,VK_RBUTTON,VK_MBUTTON,VK_XBUTTON1,VK_XBUTTON2,
                 VK_SHIFT,VK_CONTROL,VK_MENU,VK_LWIN,VK_RWIN,VK_ESCAPE})
        if(down(key))return true;
    return false;
}
LRESULT CALLBACK surfaceProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_NCHITTEST)return HTTRANSPARENT;
    if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    return DefWindowProcW(h,m,w,l);
}
LRESULT CALLBACK hostProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==tray.restart && m){
        tray.install(h,GetModuleHandleW(nullptr));resizeNeeded=true;return 0;
    }
    switch(m){
    case Tray::message:
        if(l==WM_LBUTTONDBLCLK)tray.toggle();
        if(l==WM_RBUTTONUP)tray.menu();
        return 0;
    case showStatus:tray.menu();return 0;
    case WM_HOTKEY:
        if(w==1)tray.toggle();
        if(w==2)PostMessageW(h,WM_CLOSE,0,0);
        return 0;
    case setFeature:
        if(w==1)tray.icons=(l!=0);
        else if(w==2)tray.bandits=(l!=0);
        else return 0;
        tray.saveSettings();tray.update();return 1;
    case WM_DISPLAYCHANGE:case WM_SETTINGCHANGE:resizeNeeded=true;return 0;
    case WM_ENDSESSION:if(!w)return 0;[[fallthrough]];
    case WM_CLOSE:DestroyWindow(h);return 0;
    case WM_DESTROY:
        UnregisterHotKey(h,1);UnregisterHotKey(h,2);
        tray.remove();PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,m,w,l);
}

struct Desktop {
    HWND icons=nullptr,root=nullptr;
    RECT work{};
    int width=GetSystemMetrics(SM_CXSCREEN),height=GetSystemMetrics(SM_CYSCREEN);
    float scale=1;
    Desktop(){
        SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
        scale=clamp(min(GetDpiForSystem()/96.f,min(width/700.f,height/550.f)),.75f,2.4f);
    }
    vector<POINT> scan(){
        auto homes=desktopSpawns(width,height,icons);
        root=icons?GetAncestor(icons,GA_ROOT):nullptr;
        return homes;
    }
    bool alive()const{return IsWindow(icons)&&IsWindow(root)&&IsWindowVisible(icons);}
    bool foreground()const{
        HWND fg=GetForegroundWindow();
        return fg && (fg==root || fg==GetShellWindow() || fg==icons);
    }
    bool covered()const{
        HWND fg=GetForegroundWindow();
        if(!fg || foreground() || !IsWindowVisible(fg) || IsIconic(fg))return false;
        RECT r{};
        if(!GetWindowRect(fg,&r))return false;
        return r.left<=work.left+2 && r.top<=work.top+2 && r.right>=work.right-2 && r.bottom>=work.bottom-2;
    }
    bool accepts(raid::Cursor p)const{
        POINT point{p.x,p.y};
        if(!foreground()||!PtInRect(&work,point)||busy())return false;
        HWND hit=WindowFromPoint(point);
        if(hit!=icons){
            // ShyIcons temporarily clips its original shortcut rectangles.
            // Accept only this worker's holes and only on the shell desktop.
            if(!worker.child || GetPropW(GetParent(icons),L"Ziling.ShyIcons.Cutout.v1")!=(HANDLE)(ULONG_PTR)worker.pid)
                return false;
            HWND behind=GetAncestor(hit,GA_ROOT);
            if(behind!=root&&behind!=GetShellWindow()&&behind!=GetDesktopWindow())return false;
        }
        GUITHREADINFO thread{};thread.cbSize=sizeof(thread);
        if(!GetGUIThreadInfo(0,&thread) || thread.hwndCapture || thread.hwndMenuOwner ||
           (thread.flags&(GUI_INMENUMODE|GUI_INMOVESIZE|GUI_POPUPMENUMODE|GUI_SYSTEMMENUMODE)))return false;
        if(thread.hwndFocus && IsChild(icons,thread.hwndFocus))return false;
        CURSORINFO cursor{};cursor.cbSize=sizeof(cursor);
        return GetCursorInfo(&cursor) && cursor.flags==CURSOR_SHOWING;
    }
    bool place(){
        if(!root || !IsWindow(root))return false;
        HWND under=worker.ownedWindow(L"ShySurface");
        if(!under||!IsWindowVisible(under))under=root;
        if(IsWindowVisible(layer) && !IsIconic(layer) && GetWindow(layer,GW_HWNDNEXT)==under)
            return true;
        HWND above=GetWindow(under,GW_HWNDPREV);
        if(above==layer)above=GetWindow(layer,GW_HWNDPREV);
        if(IsIconic(layer))ShowWindow(layer,SW_SHOWNOACTIVATE);
        // Immediately above the shell's desktop, underneath application windows.
        return SetWindowPos(layer,above?above:HWND_TOP,0,0,0,0,
            SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW|SWP_NOOWNERZORDER);
    }
};

// A single reusable premultiplied surface. While the gang is near home only
// upload the part of the screen that contains the five residents.
struct Frame {
    HDC dc=CreateCompatibleDC(nullptr);
    HBITMAP image=nullptr;
    HGDIOBJ old=nullptr;
    BYTE* bits=nullptr;
    int w,h;
    Frame(int width,int height):w(width),h(height){
        BITMAPINFO info{};
        auto& hd=info.bmiHeader;
        hd.biSize=sizeof(hd);hd.biWidth=w;hd.biHeight=-h;
        hd.biPlanes=1;hd.biBitCount=32;hd.biCompression=BI_RGB;
        image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&bits,nullptr,0);
        if(image)old=SelectObject(dc,image);
    }
    ~Frame(){if(old)SelectObject(dc,old);if(image)DeleteObject(image);DeleteDC(dc);}
    bool paint(Colony& group,Scene& scene,const Encounter& e,double now,raid::Cursor p){
        int x=0,y=0,r=w,b=h;
        if(!e.visible()){
            x=w;y=h;r=b=0;
            int margin=int(82*group.s);
            for(const auto& bot:group.m){
                x=min(x,int(bot.feet.X)-margin);r=max(r,int(bot.feet.X)+margin);
                y=min(y,int(bot.feet.Y)-margin);b=max(b,int(bot.feet.Y)+margin);
            }
            x=max(0,x);y=max(0,y);r=min(w,r);b=min(h,b);
        }
        SIZE size{r-x,b-y};POINT dst{x,y},zero{};
        if(!bits || size.cx<1 || size.cy<1)return false;
        {
            Bitmap canvas(size.cx,size.cy,w*4,PixelFormat32bppPARGB,bits);
            Graphics g(&canvas);
            g.Clear(Color(0,0,0,0));
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            g.TranslateTransform(float(-x),float(-y));
            if(e.visible())scene.render(g,e,now,p);
            else group.draw(g,now);
            g.Flush(FlushIntentionSync);
        }
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        return UpdateLayeredWindow(layer,nullptr,&dst,&size,dc,&zero,0,&blend,ULW_ALPHA);
    }
};

void idle(DWORD ms){
    MsgWaitForMultipleObjectsEx(0,nullptr,ms,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
}
void hideLayer(){if(IsWindowVisible(layer))ShowWindow(layer,SW_HIDE);}

int run(HWND host){
    double retryAt=0;
    int retries=0;
    while(IsWindow(host)){
        resizeNeeded=false;
        Desktop desk;
        auto icons=desk.scan();
        Frame frame(desk.width,desk.height);
        if(!frame.bits)return 3;
        float s=desk.scale;
        Colony group(desk.width,desk.height,s,unsigned(GetTickCount64()));
        group.assign(icons);
        group.settle(seconds(),false,true);
        Scene scene(desk.width,desk.height,s);
        Encounter fight;
        double refresh=seconds()+15,checkOrder=0;
        unsigned revision=tray.revision;
        while(IsWindow(host)&&!resizeNeeded){
            MSG msg{};
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT)return 0;
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            if(!IsWindow(host)||resizeNeeded)break;
            double now=seconds();
            if(down(VK_ESCAPE) && (desk.foreground() || fight.visible()))return 0;
            if(!IsWindow(desk.icons)||!IsWindow(desk.root)){
                worker.stop();hideLayer();idle(1200);break;
            }
            if(!tray.icons){retries=0;retryAt=0;}
            DWORD status=worker.update(tray.icons&&!tray.settings.paused&&now>=retryAt,tray.shape);
            if((status==4||status==6)&&retries<3){
                retryAt=now+1.25*(++retries);status=0;
            }
            if(worker.child && !worker.stopping && now>retryAt+8)retries=0;
            if(status){
                tray.icons=false;
                tray.update();
                tray.data.uFlags=NIF_INFO;
                wcscpy(tray.data.szInfoTitle,L"胆小图标已暂停");
                swprintf(tray.data.szInfo,256,L"无法接入桌面（%lu）。请确认旧版已退出、桌面图标可见，然后在托盘重新勾选。",status);
                Shell_NotifyIconW(NIM_MODIFY,&tray.data);
                tray.data.uFlags=NIF_TIP|NIF_ICON|NIF_MESSAGE;
            }
            if(revision!=tray.revision){
                revision=tray.revision;
                if(fight.visible())group.settle(now,false);
                fight.cancel(now);
            }
            bool hidden=!tray.bandits||!desk.alive()||desk.covered()||down(VK_SHIFT);
            if(!hidden && !tray.settings.paused && !fight.visible() && now>=refresh){
                auto fresh=desk.scan();
                if(!desk.alive()){hideLayer();idle(1100);break;}
                group.assign(fresh);
                now=seconds();refresh=now+15;
            }
            if(tray.settings.paused||hidden){
                if(fight.visible())group.settle(now,false);
                fight.cancel(now);
                hideLayer();
                if(!tray.settings.paused&&tray.bandits)group.advance(now);
                idle(desk.foreground()?35:180);continue;
            }
            POINT sample{};
            if(!GetCursorPos(&sample)){
                if(fight.visible())group.settle(now,false);
                fight.cancel(now);hideLayer();idle(160);continue;
            }
            raid::Cursor p{int(sample.x),int(sample.y)};
            bool was=fight.visible();
            if(!was)group.advance(now);
            bool allowed=desk.accepts(p);
            auto wanted=fight.tick(now,p,s,allowed,tray.settings,group.ready(now));
            if(!was && fight.visible())scene.reset(group);
            if(was && !fight.visible())group.settle(now,fight.escaped);
            if(!same(wanted,p)){
                // Never overwrite new motion, a drag or a switch to another
                // application while the frame was being prepared.
                POINT latest{};
                if(!IsWindowVisible(layer)||IsIconic(layer)||!desk.accepts(wanted)||!desk.accepts(p)){
                    fight.cancel(now);group.settle(now,false);
                }else if(!busy() && seconds()-now<.006 && GetCursorPos(&latest) &&
                         latest.x==p.x && latest.y==p.y && SetCursorPos(wanted.x,wanted.y)){
                    fight.previous=p=wanted;
                }
            }
            if(!frame.paint(group,scene,fight,now,p)){hideLayer();idle(200);break;}
            if(now>=checkOrder || !IsWindowVisible(layer)||IsIconic(layer)){
                if(!desk.place()){
                    if(fight.visible())group.settle(now,false);
                    fight.cancel(now);hideLayer();idle(160);continue;
                }
                checkOrder=now+.65;
            }
            if(fight.visible()){
                if(FAILED(DwmFlush()))idle(12);
                else if(seconds()-now<.004)idle(4);
            }else{
                bool moving=false;
                for(auto& bot:group.m)if(bot.run>.01f || bot.activity==4)moving=true;
                idle(moving?26:44);
            }
        }
        hideLayer();
    }
    return 0;
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR arg,int){
    SetProcessDPIAware();
    wstring mode(arg);
    if(mode.rfind(L"/shy ",0)==0||mode.rfind(L"/watch ",0)==0||mode==L"/shy-test")
        return shyMain(instance,arg);
    if(FAILED(CoInitialize(nullptr)))return 1;
    int feature=(mode==L"/icons-on" || mode==L"/icons-off")?1:
                (mode==L"/bandits-on" || mode==L"/bandits-off")?2:0;
    bool enabled=mode==L"/icons-on"||mode==L"/bandits-on";
    if(mode==L"/enable-startup" || mode==L"/disable-startup"){
        bool ok=setStartup(mode==L"/enable-startup");
        CoUninitialize();return ok?0:8;
    }
    HANDLE lock=CreateMutexW(nullptr,FALSE,L"Local\\CyberBandits.Desktop.2");
    if(!lock||GetLastError()==ERROR_ALREADY_EXISTS){
        HWND old=FindWindowW(hostName,nullptr);
        if(old&&mode.empty())PostMessageW(old,showStatus,0,0);
        if(old&&mode==L"/quit")PostMessageW(old,WM_CLOSE,0,0);
        if(old&&feature)PostMessageW(old,setFeature,feature,enabled);
        if(lock)CloseHandle(lock);
        CoUninitialize();return 0;
    }
    if(mode==L"/quit"){CloseHandle(lock);CoUninitialize();return 0;}
    GdiplusStartupInput input;
    ULONG_PTR token{};
    if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 2;
    WNDCLASSW cls{};cls.hInstance=instance;cls.lpfnWndProc=hostProc;cls.lpszClassName=hostName;
    RegisterClassW(&cls);
    HWND host=CreateWindowExW(WS_EX_TOOLWINDOW,hostName,L"捣乱 Windows",WS_POPUP,0,0,0,0,nullptr,nullptr,instance,nullptr);
    cls.lpszClassName=L"CyberBandits.Desktop.Scene";cls.lpfnWndProc=surfaceProc;RegisterClassW(&cls);
    layer=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
        cls.lpszClassName,L"赛博强盗 · 桌面",WS_POPUP,0,0,0,0,nullptr,nullptr,instance,nullptr);
    tray.readSettings();
    if(feature){
        if(feature==1)tray.icons=enabled;else tray.bandits=enabled;
        tray.saveSettings();
    }
    int result=4;
    if(host&&layer){
        bool registered=false;
        for(int i=0;i<30 && !registered;i++){
            registered=tray.install(host,instance);
            if(!registered)Sleep(500);
        }
        if(registered){
            RegisterHotKey(host,1,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_F8);
            RegisterHotKey(host,2,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_F9);
            result=run(host);
        }
    }
    worker.finish();
    DestroyWindow(layer);
    if(IsWindow(host))DestroyWindow(host);
    GdiplusShutdown(token);CloseHandle(lock);CoUninitialize();
    return result;
}
