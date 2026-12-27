#pragma once
#include "head.h"
#include <map>
namespace shy {
struct Icon{PITEMID_CHILD id;POINT home,pos;wstring path;bool movable;ULONGLONG wait;};
vector<Icon> icons;
POINT gap;
RECT work;
bool same(POINT a,POINT b){return a.x==b.x&&a.y==b.y;}
void clearIcons(){
 for(auto&i:icons)CoTaskMemFree(i.id);
 icons.clear();
}
bool scan(){
 clearIcons();
 int n=0;
 if(FAILED(view->GetSpacing(&gap))||gap.x<16||gap.y<16||gap.x>1024||gap.y>1024||
    FAILED(view->ItemCount(SVGIO_ALLVIEW,&n)))return false;
 IShellFolder *folder=nullptr;if(FAILED(view->GetFolder(IID_PPV_ARGS(&folder))))return false;
 for(int k=0;k<n;k++){
  PITEMID_CHILD id=nullptr;POINT p={};
  if(FAILED(view->Item(k,&id))||!id)continue;
  if(FAILED(view->GetItemPosition(id,&p))){CoTaskMemFree(id);continue;}
  STRRET sr;wchar_t file[2048]={};
  if(SUCCEEDED(folder->GetDisplayNameOf(id,SHGDN_FORPARSING,&sr)))StrRetToBufW(&sr,id,file,2048);
  auto ext=PathFindExtensionW(file);bool ok=(!_wcsicmp(ext,L".lnk")||!_wcsicmp(ext,L".url"))&&PathFileExistsW(file)&&!PathIsDirectoryW(file);
  icons.push_back({id,p,p,file,ok,0});
 }
 folder->Release();return (int)icons.size()==n;
}
} // namespace shy
