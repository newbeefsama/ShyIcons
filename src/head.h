#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#include <windows.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <exdisp.h>
#include <cstdio>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
namespace shy {
using namespace std;
IFolderView2 *view;
HWND listwin;
bool connectDesktop(){
 IShellWindows* sw=nullptr;IShellBrowser* sb=nullptr;IShellView* sv=nullptr;IDispatch* d=nullptr;
 VARIANT v={};v.vt=VT_I4;v.lVal=CSIDL_DESKTOP;VARIANT empty={};long h=0;
 if(SUCCEEDED(CoCreateInstance(CLSID_ShellWindows,0,CLSCTX_ALL,IID_PPV_ARGS(&sw)))){
 sw->FindWindowSW(&v,&empty,SWC_DESKTOP,&h,SWFO_NEEDDISPATCH,&d);sw->Release();}
 if(!d)return false;
 IUnknown_QueryService(d,SID_STopLevelBrowser,IID_PPV_ARGS(&sb));d->Release();if(!sb)return false;
 sb->QueryActiveShellView(&sv);sb->Release();if(!sv)return false;
 HWND w=0;sv->GetWindow(&w);listwin=w?FindWindowExW(w,0,L"SysListView32",0):nullptr;
 sv->QueryInterface(IID_PPV_ARGS(&view));sv->Release();return view&&listwin;
}
} // namespace shy
