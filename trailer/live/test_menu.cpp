#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <string>
#include <vector>
#include "../../bandits/encounter.h"
using namespace std;
#include "../../bandits/tray.h"

namespace {
// A hidden owner and a native Windows popup, both on this one thread.
// No tray registration, system setting queries, commands or input synthesis.
struct Shot {
    HMENU menu{};
    int w{},h{};
    vector<DWORD> rgb;
    bool save(const wchar_t* name) {
        if (rgb.empty()) return false;
        const CLSID png = {0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
        Gdiplus::Bitmap bmp(w,h,w*4,PixelFormat32bppRGB,(BYTE*)rgb.data());
        return bmp.Save(name,&png,nullptr)==Gdiplus::Ok;
    }
};

BOOL CALLBACK inspect(HWND popup,LPARAM data){
    Shot& shot=*reinterpret_cast<Shot*>(data);
    DWORD pid=0;
    if(GetWindowThreadProcessId(popup,&pid)!=GetCurrentThreadId()||pid!=GetCurrentProcessId())return TRUE;
    wchar_t cls[32]={};
    if(!GetClassNameW(popup,cls,32)||wcscmp(cls,L"#32768")||!IsWindowVisible(popup))return TRUE;
    RECT box{};
    if(!GetWindowRect(popup,&box))return TRUE;
    const int count=GetMenuItemCount(shot.menu);
    if(count<=0)return TRUE;
    for (int i=0;i<count;++i) {
        RECT item{};
        if(!GetMenuItemRect(nullptr,shot.menu,i,&item)||item.left<box.left||item.top<box.top||
           item.right>box.right||item.bottom>box.bottom||IsRectEmpty(&item))return TRUE;
    }
    const int w=box.right-box.left,h=box.bottom-box.top;
    if(w<=0||h<=0||w>1400||h>1400)return TRUE;
    BITMAPINFO b{};
    b.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
    HDC mem=CreateCompatibleDC(nullptr);
    if(!mem)return TRUE;
    DWORD* bits=nullptr;
    HBITMAP image=CreateDIBSection(mem,&b,DIB_RGB_COLORS,(void**)&bits,nullptr,0);
    if(image){
        HGDIOBJ old=SelectObject(mem,image);
        // Ask this specific popup to paint into a private, memory-only bitmap.
        if(PrintWindow(popup,mem,0)){
            GdiFlush();
            shot.w=w;shot.h=h;
            shot.rgb.assign(bits,bits+w*h);
        }
        SelectObject(mem,old);
        DeleteObject(image);
    }
    DeleteDC(mem);
    return FALSE;
}

void CALLBACK capture(HWND owner,UINT,UINT_PTR timer,DWORD){
    KillTimer(owner,timer);
    auto shot=GetWindowLongPtrW(owner,GWLP_USERDATA);
    if(shot)EnumThreadWindows(GetCurrentThreadId(),inspect,shot);
    EndMenu();
}

bool run(HWND owner,bool both){
    raid::Tray t;
    t.icons=both;
    t.bandits=true;
    Shot shot;
    shot.menu=t.makeMenu(false,true);
    if(!shot.menu)return false;
    SetWindowLongPtrW(owner,GWLP_USERDATA,(LONG_PTR)&shot);
    if(SetTimer(owner,1,65,capture)){
        TrackPopupMenu(shot.menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_NOANIMATION|TPM_RIGHTBUTTON,
                       32,32,0,owner,nullptr);
        KillTimer(owner,1);
    }
    SetWindowLongPtrW(owner,GWLP_USERDATA,0);
    DestroyMenu(shot.menu);
    return shot.save(both?L"m-both.png":L"m-single.png");
}
}

int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR,int){
    SetProcessDPIAware();
    Gdiplus::GdiplusStartupInput cfg;
    ULONG_PTR token{};
    if(Gdiplus::GdiplusStartup(&token,&cfg,nullptr)!=Gdiplus::Ok)return 1;
    HWND owner=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"STATIC",L"FilmMenuOwner",
                               WS_POPUP,0,0,1,1,nullptr,nullptr,inst,nullptr);
    int status=2;
    if(owner){
        status=run(owner,false)?0:4;
        if(!run(owner,true))status|=8;
        DestroyWindow(owner);
    }
    Gdiplus::GdiplusShutdown(token);
    return status;
}
