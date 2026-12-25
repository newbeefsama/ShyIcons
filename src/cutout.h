#pragma once
#include "head.h"
#include <sstream>
HWND iconPane=nullptr;
const wchar_t *marker=L"Ziling.ShyIcons.Cutout.v1";
vector<size_t> covered;
bool masked=false;
void unmask(){
 if(masked&&IsWindow(iconPane)&&GetPropW(iconPane,marker)==(HANDLE)(ULONG_PTR)GetCurrentProcessId()){
  if(!SetWindowRgn(iconPane,nullptr,TRUE))return;
  RemovePropW(iconPane,marker);
 }
 masked=false;covered.clear();
}
// Separate process only restores our temporary clipping region on unexpected exit.
int watch(wstring args){
 wistringstream in(args.substr(7));DWORD pid=0;ULONG_PTR value=0;in>>pid>>value;
 HANDLE process=OpenProcess(SYNCHRONIZE,FALSE,pid);
 HWND pane=(HWND)value;
 if(!process)return 2;
 HANDLE ready=OpenEventW(EVENT_MODIFY_STATE,FALSE,(L"Local\\ShyIconsReady"+to_wstring(pid)).c_str());
 if(!ready)return 3;
 SetEvent(ready);CloseHandle(ready);
 if(WaitForSingleObject(process,INFINITE)==WAIT_OBJECT_0&&IsWindow(pane)&&GetPropW(pane,marker)==(HANDLE)(ULONG_PTR)pid){
  SetWindowRgn(pane,nullptr,TRUE);RemovePropW(pane,marker);
 }
 return 0;
}
bool arm(){
 iconPane=GetParent(listwin);
 wchar_t cls[80]={};GetClassNameW(iconPane,cls,80);
 if(wcscmp(cls,L"SHELLDLL_DefView"))return false;
 HRGN temp=CreateRectRgn(0,0,0,0);int r=GetWindowRgn(iconPane,temp);DeleteObject(temp);
 if(r||GetPropW(iconPane,marker))return false;
 wchar_t exe[MAX_PATH];GetModuleFileNameW(nullptr,exe,MAX_PATH);
 auto pid=to_wstring(GetCurrentProcessId());
 HANDLE ready=CreateEventW(nullptr,TRUE,FALSE,(L"Local\\ShyIconsReady"+pid).c_str());
 wstring cmd=L"\""+wstring(exe)+L"\" /watch "+pid+L" "+to_wstring((ULONG_PTR)iconPane);
 STARTUPINFOW si={sizeof(si)};PROCESS_INFORMATION pi={};
 if(!CreateProcessW(exe,cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))return false;
 bool ok=WaitForSingleObject(ready,3000)==WAIT_OBJECT_0;
 CloseHandle(ready);CloseHandle(pi.hProcess);CloseHandle(pi.hThread);return ok;
}

