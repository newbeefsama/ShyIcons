#pragma once

// Keep the legacy clipping worker in a separate process. Its desktop guard
// retains a process handle and can undo the mask even after a crash.
int shyMain(HINSTANCE,const wchar_t*);
namespace raid {
struct Worker {
    HANDLE child=nullptr;
    DWORD pid=0;
    int mode=0;
    bool stopping=false;
    HWND ownedWindow(const wchar_t* cls)const{
        if(!child)return nullptr;
        HWND h=FindWindowW(cls,nullptr);
        DWORD id=0;
        if(h)GetWindowThreadProcessId(h,&id);
        return id==pid?h:nullptr;
    }
    void stop(){
        if(!child)return;
        stopping=true;
        if(HWND h=ownedWindow(L"ZiLingShyIcons"))PostMessageW(h,WM_CLOSE,0,0);
    }
    // A non-zero exit status leaves only this optional feature disabled.
    DWORD update(bool want,int desired){
        if(child && WaitForSingleObject(child,0)==WAIT_OBJECT_0){
            DWORD rc=0;GetExitCodeProcess(child,&rc);
            CloseHandle(child);child=nullptr;pid=0;
            if(want && !stopping && rc)return rc;
        }
        if(!want || (child&&stopping)){stop();return 0;}
        if(child){
            if(mode!=desired){
                auto h=ownedWindow(L"ZiLingShyIcons");
                if(h&&PostMessageW(h,WM_APP+82,desired,0))mode=desired;
            }
            return 0;
        }
        wstring exe(32768,0);
        DWORD n=GetModuleFileNameW(nullptr,exe.data(),DWORD(exe.size()));
        if(!n||n>=exe.size())return 9;
        exe.resize(n);
        wstring line=L"\""+exe+L"\" /shy "+to_wstring(GetCurrentProcessId())+L" "+to_wstring(desired);
        PROCESS_INFORMATION pi{};
        STARTUPINFOW start{};start.cb=sizeof(start);
        if(!CreateProcessW(exe.c_str(),line.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&start,&pi))return 9;
        CloseHandle(pi.hThread);
        child=pi.hProcess;pid=pi.dwProcessId;mode=desired;stopping=false;
        return 0;
    }
    void finish(){
        if(!child)return;
        stop();WaitForSingleObject(child,1200);CloseHandle(child);child=nullptr;
    }
} worker;
}
