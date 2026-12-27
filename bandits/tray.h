#pragma once
#include "startup.h"

namespace raid {
struct Tray {
    static constexpr UINT message=WM_APP+17;
    NOTIFYICONDATAW data{};
    Options settings;
    UINT restart=0;
    bool open=false,bandits=true,icons=false;
    int shape=1;
    HWND owner=nullptr;
    unsigned revision=0;
    wstring config;
    void readSettings(){
        PWSTR dir=nullptr;
        if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&dir))){
            config=wstring(dir)+L"\\CyberBandits";
            CoTaskMemFree(dir);
            CreateDirectoryW(config.c_str(),nullptr);
            config+=L"\\settings.ini";
            const bool visual=GetPrivateProfileIntW(L"Desktop",L"Force",1,config.c_str())==0;
            int f=GetPrivateProfileIntW(L"Desktop",L"ForceV2",visual?0:2,config.c_str());
            int r=GetPrivateProfileIntW(L"Desktop",L"Rest",12,config.c_str());
            icons=GetPrivateProfileIntW(L"Desktop",L"Icons",0,config.c_str())!=0;
            bandits=GetPrivateProfileIntW(L"Desktop",L"Bandits",1,config.c_str())!=0;
            shape=GetPrivateProfileIntW(L"Desktop",L"Shape",1,config.c_str())==2?2:1;
            if(f>=0 && f<=3)settings.force=f;
            if(r==6||r==12||r==24)settings.rest=r;
        }
    }
    void saveSettings(){
        if(config.empty())return;
        WritePrivateProfileStringW(L"Desktop",L"Icons",icons?L"1":L"0",config.c_str());
        WritePrivateProfileStringW(L"Desktop",L"Bandits",bandits?L"1":L"0",config.c_str());
        WritePrivateProfileStringW(L"Desktop",L"Shape",to_wstring(shape).c_str(),config.c_str());
        WritePrivateProfileStringW(L"Desktop",L"ForceV2",to_wstring(settings.force).c_str(),config.c_str());
        WritePrivateProfileStringW(L"Desktop",L"Rest",to_wstring(settings.rest).c_str(),config.c_str());
    }

    void info(){
        const wchar_t* mode[]={L"纯动画",L"轻阻力",L"明显阻力",L"拔河"};
        swprintf(data.szTip,128,L"捣乱 Windows · %ls · %ls\n右键设置 · 双击%ls · Shift 让路",
            icons?L"胆小图标":L"图标关闭",
            settings.paused?L"已暂停":(bandits?mode[settings.force]:L"强盗关闭"),settings.paused?L"继续":L"暂停");
    }
    bool install(HWND window,HINSTANCE instance){
        owner=window;
        data.cbSize=sizeof(data);data.hWnd=owner;data.uID=1;data.uCallbackMessage=message;
        data.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;
        data.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));
        if(!data.hIcon)data.hIcon=LoadIconW(nullptr,IDI_INFORMATION);
        info();
        restart=RegisterWindowMessageW(L"TaskbarCreated");
        return Shell_NotifyIconW(NIM_ADD,&data);
    }
    void remove(){if(data.hWnd)Shell_NotifyIconW(NIM_DELETE,&data);}
    void update(){
        ++revision;
        info();
        Shell_NotifyIconW(NIM_MODIFY,&data);
    }
    void toggle(){settings.paused=!settings.paused;update();}
    HMENU makeMenu(bool startup,bool editable){

        HMENU popup=CreatePopupMenu(), level=CreatePopupMenu(), interval=CreatePopupMenu();
        AppendMenuW(popup,MF_STRING|(icons?MF_CHECKED:0),4,L"胆小图标");
        AppendMenuW(popup,MF_STRING|(bandits?MF_CHECKED:0),5,L"赛博强盗");
        AppendMenuW(popup,MF_SEPARATOR,0,nullptr);
        AppendMenuW(level,MF_STRING,10,L"只看动画");
        AppendMenuW(level,MF_STRING,11,L"轻轻拽住");
        AppendMenuW(level,MF_STRING,12,L"明显阻力");
        AppendMenuW(level,MF_STRING,13,L"拔河");
        CheckMenuRadioItem(level,10,13,10+settings.force,MF_BYCOMMAND);
        AppendMenuW(interval,MF_STRING,26,L"6 秒");
        AppendMenuW(interval,MF_STRING,32,L"12 秒");
        AppendMenuW(interval,MF_STRING,44,L"24 秒");
        CheckMenuRadioItem(interval,26,44,20+settings.rest,MF_BYCOMMAND);
        HMENU style=CreatePopupMenu();
        AppendMenuW(style,MF_STRING,6,L"局部回弹");
        AppendMenuW(style,MF_STRING,7,L"全员大逃亡");
        CheckMenuRadioItem(style,6,7,5+shape,MF_BYCOMMAND);
        AppendMenuW(popup,MF_POPUP,(UINT_PTR)style,L"图标动作");
        AppendMenuW(popup,MF_POPUP,(UINT_PTR)level,L"鼠标阻力");
        AppendMenuW(popup,MF_POPUP,(UINT_PTR)interval,L"每轮休息");
        AppendMenuW(popup,MF_SEPARATOR,0,nullptr);
        AppendMenuW(popup,MF_STRING,1,settings.paused?L"继续全部":L"暂停全部");
        UINT flags=startup?MF_CHECKED:MF_UNCHECKED;
        if(!editable)flags|=MF_GRAYED;
        AppendMenuW(popup,MF_STRING|flags,3,L"登录 Windows 时自动运行");
        AppendMenuW(popup,MF_SEPARATOR,0,nullptr);
        AppendMenuW(popup,MF_STRING,2,L"退出捣乱 Windows\tEsc");
        return popup;
    }
    void menu(){
        if(open)return;
        open=true;
        auto state=startupState();
        bool startup=state==StartupState::Ours;
        HMENU popup=makeMenu(startup,startup||state==StartupState::Absent);
        POINT p{};GetCursorPos(&p);
        SetForegroundWindow(owner);
        int cmd=TrackPopupMenu(popup,TPM_RETURNCMD|TPM_RIGHTBUTTON|TPM_NONOTIFY,p.x,p.y,0,owner,nullptr);
        DestroyMenu(popup);
        PostMessageW(owner,WM_NULL,0,0);
        open=false;
        if(cmd==2){PostMessageW(owner,WM_CLOSE,0,0);return;}
        if(cmd==1)settings.paused=!settings.paused;
        if(cmd==3 && !setStartup(!startup)){
            MessageBoxW(owner,L"无法更改个人启动文件夹中的快捷方式。",L"捣乱 Windows",MB_OK|MB_ICONWARNING);
        }
        if(cmd==4)icons=!icons;
        if(cmd==5)bandits=!bandits;
        if(cmd==6||cmd==7)shape=cmd-5;
        if(cmd>=10&&cmd<=13)settings.force=cmd-10;
        if(cmd==26||cmd==32||cmd==44)settings.rest=cmd-20;
        if(cmd>=4)saveSettings();
        update();
    }
};
}
