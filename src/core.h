#include "head.h"
#include <map>
#include <set>
#include <fstream>
#include <iomanip>
struct Icon{PITEMID_CHILD id;POINT home,pos;wstring path;bool movable;ULONGLONG wait;};
vector<Icon> icons;
POINT gap;
RECT work;
bool same(POINT a,POINT b){return a.x==b.x&&a.y==b.y;}
bool scan(){
 for(auto&i:icons)CoTaskMemFree(i.id);
 icons.clear();
 int n=0;
 if(view->GetAutoArrange()!=S_FALSE||FAILED(view->GetSpacing(&gap))||gap.x<=0||gap.y<=0||FAILED(view->ItemCount(SVGIO_ALLVIEW,&n)))return false;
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
bool vacant(POINT p,Icon&self){
 for(auto&j:icons)if(&self!=&j&&abs(p.x-j.pos.x)<gap.x*0.8&&abs(p.y-j.pos.y)<gap.y*0.8)return false;
 return true;
}
bool moveTo(Icon&i,POINT p){
 POINT cur;
 if(!i.movable||FAILED(view->GetItemPosition(i.id,&cur))||!same(cur,i.pos))return false;
 PCUITEMID_CHILD id=i.id;
 if(FAILED(view->SelectAndPositionItems(1,&id,&p,SVSI_POSITIONITEM)))return false;
 if(FAILED(view->GetItemPosition(id,&cur)))return false;
 i.pos=cur;return same(cur,p);
}
