#pragma once
#include "head.h"
#include <sstream>

namespace shy {
HWND iconPane=nullptr;
const wchar_t *marker=L"Ziling.ShyIcons.Cutout.v1";
vector<size_t> covered;
bool masked=false;
HANDLE guardian=nullptr;

bool isPane(HWND pane){
 wchar_t cls[80]={};
 return GetClassNameW(pane,cls,80)&&!wcscmp(cls,L"SHELLDLL_DefView");
}
bool availablePane(){
 if(!isPane(iconPane)||GetPropW(iconPane,marker))return false;
 HRGN temp=CreateRectRgn(0,0,0,0);
 if(!temp)return false;
 int r=GetWindowRgn(iconPane,temp);DeleteObject(temp);
 return r==ERROR;  // A pre-existing custom region belongs to someone else.
}
bool releaseRegion(HWND pane,DWORD owner){
 if(!isPane(pane)||GetPropW(pane,marker)!=(HANDLE)(ULONG_PTR)owner)return true;
 if(!SetWindowRgn(pane,nullptr,TRUE))return false;
 if(GetPropW(pane,marker)==(HANDLE)(ULONG_PTR)owner)RemovePropW(pane,marker);
 return true;
}
bool unmask(){
 if(masked&&!releaseRegion(iconPane,GetCurrentProcessId()))return false;
 masked=false;covered.clear();return true;
}

// The guardian can only remove its worker's own temporary region. It never
// touches icon positions or the desktop when the worker exits cleanly.
int watch(const wstring& args){
 wistringstream in(args.substr(7));DWORD pid=0;ULONG_PTR value=0;
 if(!(in>>pid>>value)||!pid||!isPane((HWND)value))return 1;
 HANDLE process=OpenProcess(SYNCHRONIZE,FALSE,pid);
 if(!process)return 2;
 HANDLE ready=OpenEventW(EVENT_MODIFY_STATE,FALSE,(L"Local\\ShyIconsReady"+to_wstring(pid)).c_str());
 bool ok=ready&&SetEvent(ready);
 if(ready)CloseHandle(ready);
 if(ok)ok=WaitForSingleObject(process,INFINITE)==WAIT_OBJECT_0;
 CloseHandle(process);
 if(!ok)return 3;
 for(int k=0;k<8;++k){
  if(releaseRegion((HWND)value,pid))return 0;
  Sleep(50);
 }
 return 4;
}
bool arm(){
 iconPane=GetParent(listwin);
 if(!availablePane())return false;
 wstring exe(32768,L'\0');
 DWORD n=GetModuleFileNameW(nullptr,exe.data(),DWORD(exe.size()));
 if(!n||n>=exe.size())return false;
 exe.resize(n);
 auto pid=to_wstring(GetCurrentProcessId());
 HANDLE ready=CreateEventW(nullptr,TRUE,FALSE,(L"Local\\ShyIconsReady"+pid).c_str());
 if(!ready)return false;
 if(GetLastError()==ERROR_ALREADY_EXISTS){CloseHandle(ready);return false;}
 wstring cmd=L"\""+exe+L"\" /watch "+pid+L" "+to_wstring((ULONG_PTR)iconPane);
 STARTUPINFOW si={};si.cb=sizeof(si);PROCESS_INFORMATION pi={};
 bool ok=CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi);
 if(ok){
  guardian=pi.hProcess;CloseHandle(pi.hThread);
  HANDLE handles[]={ready,guardian};
  ok=WaitForMultipleObjects(2,handles,FALSE,3000)==WAIT_OBJECT_0;
 }
 CloseHandle(ready);
 return ok;
}
} // namespace shy
