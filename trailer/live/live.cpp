#define NOMINMAX
#include "live_icons.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <cmath>
#include <algorithm>
using namespace std;
using namespace Gdiplus;
#include "../../bandits/scene.h"

namespace studio {
constexpr int W=1920,H=1080;
shy::Surface screen,wall;
double clockS(){return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_ERASEBKGND:return 1;
    case WM_NCHITTEST:return HTTRANSPARENT;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);
        BitBlt(dc,0,0,W,H,screen.dc,0,0,SRCCOPY);EndPaint(h,&ps);return 0;}
    case WM_PRINT:case WM_PRINTCLIENT:
        if(w)BitBlt((HDC)w,0,0,W,H,screen.dc,0,0,SRCCOPY);
        return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
using raid::Cursor;
struct Key {double t;int x,y;};
Cursor trace(double t){
    static const Key k[]={
        {0,1270,648},{2.5,1208,510},{4,1013,467},{6.3,800,540},{8.5,696,371},{10,995,503},
        {11,977,438},{12.7,408,101},{14.45,408,101},{15.15,649,373},{16.5,227,395},{17.3,415,630},
        {18.2,622,837},{19.1,728,505},{20.35,400,247},{21.3,201,493},{22.0,518,700},{23.1,680,359},{24.4,1160,600},
        {26,1420,489},{30,1412,499},{32.6,1300,520},{34.1,1104,564},{35,1234,440},{36,1136,527},
        {37.5,1128,521},{38,1140,506},{39.1,1362,563},{39.72,1248,503},{39.89,1636,373},{41.45,1540,378},
        {42.5,1205,517},{44.7,1400,540},{46,900,453},{47.2,362,505},{48.7,594,631},
        {49.7,454,364},{50.25,521,422},{51.4,730,497},{52.31,708,525},{52.45,1018,608},
        {53.5,1207,474},{54.8,540,505},{56,675,385},{57,1096,472},{60,1138,499}
    };
    for(size_t j=1;j<size(k);j++)if(t<=k[j].t){
        auto a=k[j-1],b=k[j];float f=raid::smooth(float((t-a.t)/(b.t-a.t)));
        return {int(lround(a.x+f*(b.x-a.x))),int(lround(a.y+f*(b.y-a.y)))};
    }
    return {1138,499};
}
struct Live {
    raid::Colony crew{W,H,1.58f,245u};
    raid::Scene scene{W,H,1.58f};
    raid::Encounter event;
    raid::Options preset;
    Cursor previous{},shown{};
    HCURSOR arrow=LoadCursorW(nullptr,IDC_ARROW);
    int part=0;double age=0;
    void start(double now,int round){
        part=round;
        event=raid::Encounter{};
        vector<POINT> homes={{696,238},{550,504},{696,772},{404,638},{258,370}};
        crew.assign(homes);crew.settle(now,false,true);
        // Keep the five actors in view for the wide team introduction.
        for(int i=0;i<5;i++){
            int who[]={1,4,2,3,3};
            PointF spots[]={{907,488},{1094,647},{1280,508},{1446,630},{1545,630}};
            auto& bot=crew.m[i];
            crew.plan(i,spots[i],bot.emerge,who[i],10);
            bot.face=i==4?-1:1;
        }
    }
    void show(double t,double dt){
        if(t>=24.05&&part==0)start(t,1);
        if(t>=43.0&&part==1)start(t,2);
        Cursor script=trace(t);
        if(event.phase==raid::Phase::Tug){
            shown.x+=script.x-previous.x;
            shown.y+=script.y-previous.y;
        }else{
            float blend=event.phase==raid::Phase::Retreat?1-expf(-float(dt)*8.f):1.f;
            shown.x+=lround((script.x-shown.x)*blend);
            shown.y+=lround((script.y-shown.y)*blend);
        }
        previous=script;
        if(part){
            double rally=part==1?34.62:47.08;
            bool before=event.visible();
            if(!before)crew.advance(t);
            shown=event.tick(t,shown,crew.s,true,preset,t>=rally&&crew.ready(t));
            event.previous=shown;
            if(!before && event.visible()){scene.reset(crew);cout<<"raid "<<t<<endl;}
            if(before && !event.visible()){crew.settle(t,event.escaped);cout<<"return "<<t<<" escape "<<event.escaped<<endl;}
        }
        BitBlt(screen.dc,0,0,W,H,wall.dc,0,0,SRCCOPY);
        POINT pointer{shown.x,shown.y};
        int mode=t<14.38?0:t<18.35?1:t<24?2:t<46?0:2;
        take::drawIcons(screen.dc,pointer,t,dt,mode);
        if(part){
            Graphics g(screen.dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
            if(event.visible())scene.render(g,event,t,shown);else crew.draw(g,t);
            g.Flush(FlushIntentionSync);
        }
        DrawIconEx(screen.dc,pointer.x,pointer.y,arrow,52,52,0,nullptr,DI_NORMAL);
        GdiFlush();
    }
};

int record(HINSTANCE inst,double until){
    if(!wall.init(W,H)||!screen.init(W,H)||!take::initIcons(W,H))return 2;
    {
        wchar_t sys[512]{};GetWindowsDirectoryW(sys,512);
        Bitmap wallpaper((wstring(sys)+L"\\Web\\Wallpaper\\Windows\\img19.jpg").c_str());
        if(wallpaper.GetLastStatus()!=Ok)return 3;
        Graphics g(wall.dc);g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        g.DrawImage(&wallpaper,0,0,W,H);
    }
    WNDCLASSW c{};c.lpszClassName=L"ShyIconsCaptureView";c.hInstance=inst;c.lpfnWndProc=proc;
    RegisterClassW(&c);
    HWND h=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,c.lpszClassName,L"ShyIcons-Live-Stage",
        WS_POPUP,(GetSystemMetrics(SM_CXSCREEN)-W)/2,(GetSystemMetrics(SM_CYSCREEN)-H)/2,W,H,nullptr,nullptr,inst,nullptr);
    if(!h)return 4;
    Live live;live.show(0,.01);
    SetWindowPos(h,HWND_BOTTOM,0,0,W,H,SWP_NOACTIVATE|SWP_SHOWWINDOW|SWP_NOMOVE);
    HDC dc=GetDC(h);
    BitBlt(dc,0,0,W,H,screen.dc,0,0,SRCCOPY);
    cout<<"window ready "<<(UINT_PTR)h<<endl;
    double boot=clockS();
    while(GetFileAttributesW(L"go.signal")==INVALID_FILE_ATTRIBUTES && clockS()-boot<12){
        MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE))DispatchMessageW(&m);
        Sleep(8);
    }
    double epoch=clockS(),last=-.01;
    int frames=0;ofstream out("cadence.csv");
    while(IsWindow(h)){
        MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE))DispatchMessageW(&m);
        double t=clockS()-epoch;
        if(t>=until)break;
        double dt=t-last;
        if(dt<.012){Sleep(1);continue;}
        last=t;
        live.show(t,dt);
        if(!BitBlt(dc,0,0,W,H,screen.dc,0,0,SRCCOPY))return 6;
        GdiFlush();
        out<<t<<","<<dt<<","<<live.shown.x<<","<<live.shown.y<<","<<int(live.event.phase)<<","<<live.event.strain<<"\n";
        ++frames;
    }
    cout<<"presented "<<frames<<" frames in "<<clockS()-epoch<<" s"<<endl;
    ReleaseDC(h,dc);DestroyWindow(h);take::doneIcons();return 0;
}
}
int main(int argc,char** argv){
    SetProcessDPIAware();CoInitialize(nullptr);GdiplusStartupInput input;ULONG_PTR token;
    GdiplusStartup(&token,&input,nullptr);
    timeBeginPeriod(1);
    int result=studio::record(GetModuleHandleW(nullptr),argc>1?atof(argv[1]):61.5);
    timeEndPeriod(1);
    GdiplusShutdown(token);CoUninitialize();return result;
}
