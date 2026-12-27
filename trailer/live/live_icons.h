#pragma once
#include "../../src/layer.cpp"
#include <cstring>

// Only the capture's own memory DC and the sibling desk folder are touched.
// No Explorer view, actual desktop, system input, windows or hooks are needed.
namespace take {
namespace links {
struct Entry {
    const wchar_t* name;
    const wchar_t* app;
    int index;
    const wchar_t* library=L"imageres.dll";
};
// Native executable icons (library == nullptr) and standard Windows resources.
inline constexpr Entry entries[]={
    {L"此电脑",       L"explorer.exe",104},
    {L"记事本",       L"notepad.exe",0,nullptr},
    {L"计算器",       L"calc.exe",0,nullptr},
    {L"文件夹",       L"explorer.exe",3},
    {L"会议纪要",     L"notepad.exe",341},

    {L"回收站",       L"explorer.exe",49},
    {L"参考图片",     L"explorer.exe",108},
    {L"月度报表",     L"calc.exe",358},
    {L"项目资料",     L"explorer.exe",169},
    {L"季度汇报",     L"notepad.exe",350},

    {L"下载",         L"explorer.exe",175},
    {L"终端",         L"WindowsPowerShell\\v1.0\\powershell.exe",312},
    {L"排期表",       L"calc.exe",339},
    {L"设计素材",     L"explorer.exe",9},
    {L"加班申请",     L"notepad.exe",340},

    {L"控制面板",     L"control.exe",109},
    {L"备忘录",       L"notepad.exe",345},
    {L"压缩包",       L"explorer.exe",165},
    {L"数据看板",     L"calc.exe",348},
    {L"带薪休假",     L"explorer.exe",328},

    {L"音量",         L"sndvol.exe",0,nullptr},
    {L"视频剪辑",     L"explorer.exe",178},
    {L"模型",         L"explorer.exe",187},
    {L"预算清单",     L"calc.exe",359},
    {L"报销材料",     L"explorer.exe",3},

    {L"时钟",         L"control.exe",249,L"shell32.dll"},
    {L"相册",         L"explorer.exe",190},
    {L"任务管理器",   L"Taskmgr.exe",144},
    {L"合同归档",     L"explorer.exe",54},
    {L"最终版",       L"notepad.exe",341},

    {L"随手记",       L"notepad.exe",247},
    {L"音乐",         L"explorer.exe",103},
    {L"共享盘",       L"explorer.exe",68},
    {L"工作台",       L"explorer.exe",227},
    {L"真最终版",     L"notepad.exe",340}
};
static_assert(sizeof(entries)/sizeof(*entries)==35);

struct NativeLink {
    IShellLinkW* shell=nullptr;
    IPersistFile* storage=nullptr;
    NativeLink()=default;
    NativeLink(const NativeLink&)=delete;
    NativeLink& operator=(const NativeLink&)=delete;
    ~NativeLink(){
        if(storage)storage->Release();
        if(shell)shell->Release();
    }
    bool open(){
        return SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,
                                          IID_PPV_ARGS(&shell))) &&
               SUCCEEDED(shell->QueryInterface(IID_PPV_ARGS(&storage)));
    }
};

inline bool ensure(const std::wstring& path,const std::wstring& target,
                   const std::wstring& library,int index) {
    if(GetFileAttributesW(target.c_str())==INVALID_FILE_ATTRIBUTES)return false;
    DWORD attributes=GetFileAttributesW(path.c_str());
    if(attributes==INVALID_FILE_ATTRIBUTES) {
        if(GetLastError()!=ERROR_FILE_NOT_FOUND)return false;
        NativeLink writer;
        if(!writer.open() || FAILED(writer.shell->SetPath(target.c_str())) ||
           FAILED(writer.shell->SetIconLocation(library.c_str(),index)) ||
           FAILED(writer.storage->Save(path.c_str(),TRUE)))return false;
    }else if(attributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))return false;
    // Load the actual saved .lnk anew. Do not follow a moved link or replace
    // any unrelated file left in the staging directory.
    NativeLink reader;
    if(!reader.open()||FAILED(reader.storage->Load(path.c_str(),STGM_READ)))return false;
    wchar_t result[MAX_PATH]={};
    int actual=-1;
    return reader.shell->GetPath(result,MAX_PATH,nullptr,SLGP_RAWPATH)==S_OK &&
           !_wcsicmp(result,target.c_str()) &&
           reader.shell->GetIconLocation(result,MAX_PATH,&actual)==S_OK &&
           !_wcsicmp(result,library.c_str()) && actual==index;
}

inline int lastMode=-1;
inline bool ready=false;
inline double prior=-1;
inline void reset(){
    shy::motion.clear();
    for(auto& icon:shy::icons){icon.pos=icon.home;icon.wait=0;}
}
} // namespace links

inline void doneIcons(){
    links::ready=false;
    links::lastMode=-1;
    links::prior=-1;
    shy::sprites.clear();
    shy::pixels.clear();
    shy::motion.clear();
    shy::clearIcons();
}

inline bool initIcons(int w,int h){
    doneIcons();
    if(w<760||h<990)return false;
    wchar_t exe[32768]={},sys[MAX_PATH]={},win[MAX_PATH]={};
    DWORD len=GetModuleFileNameW(nullptr,exe,32768);
    if(!len||len>=32768||!GetSystemDirectoryW(sys,MAX_PATH)||!GetWindowsDirectoryW(win,MAX_PATH))return false;
    using std::filesystem::path;
    const path desk=path(exe).parent_path()/L"desk";
    if(!CreateDirectoryW(desk.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return false;
    DWORD attr=GetFileAttributesW(desk.c_str());
    if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)||(attr&FILE_ATTRIBUTE_REPARSE_POINT))return false;
    if(!shy::frame.bits&&!shy::frame.init(w,h))return false;
    if(shy::frame.w!=w||shy::frame.h!=h)return false;
    shy::gap={112,120};   // cache() yields a 70px icon, with the caption below.
    shy::origin={};
    shy::work={26,13,w-20,h-27};
    int i=0;
    for(const auto& item:links::entries){
        const path file=desk/(std::wstring(item.name)+L".lnk");
        const path target=path(!_wcsicmp(item.app,L"explorer.exe")?win:sys)/item.app;
        const path resource=item.library?path(sys)/item.library:target;
        if(!links::ensure(file.native(),target.native(),resource.native(),item.index))return false;
        const POINT topLeft={112+146*(i%5)-35,102+134*(i/5)-35};
        shy::icons.push_back({nullptr,topLeft,topLeft,file.native(),true,0});
        ++i;
    }
    if(!shy::cache())return false;
    for(size_t j=0;j<shy::icons.size();++j){
        const auto& pixels=shy::pixels[j];
        if(!shy::icons[j].movable||pixels.empty())return false;
        auto opaque=std::count_if(pixels.begin(),pixels.begin()+shy::sw*(shy::side+3),
                                  [](DWORD c){return (c>>24)>64;});
        if(opaque<80)return false;
    }
    links::ready=true;
    return true;
}

inline void drawIcons(HDC dc,POINT p,double seconds,double dt,int mode){
    if(!dc||!links::ready)return;
    if((mode==0&&links::lastMode!=0)||seconds<links::prior)links::reset();
    links::lastMode=mode;
    links::prior=seconds;
    if((mode==1||mode==2)&&dt>0){
        shy::rangeMode=mode;
        double delta=std::min(dt,.096);
        int steps=std::max(1,int(std::ceil(delta/.020)));
        for(int i=1;i<=steps;++i){
            double t=std::max(0.,seconds-delta*(steps-i)/steps);
            shy::step(p,10000+ULONGLONG(t*1000),delta/steps);
        }
    }
    auto& surface=shy::frame;
    int right=0;
    for(const auto& icon:shy::icons)
        right=std::max(right,int(icon.pos.x)+shy::sw+28);
    right=std::min(right,surface.w);
    GdiFlush();
    for(int y=0;y<surface.h;++y)
        std::memset(surface.bits+y*surface.w,0,sizeof(DWORD)*right);
    for(int i=0;i<int(shy::icons.size());++i)
        shy::stamp(i,0,0,right,surface.h);
    const BLENDFUNCTION blend={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    AlphaBlend(dc,0,0,right,surface.h,surface.dc,0,0,right,surface.h,blend);
}
} // namespace take
