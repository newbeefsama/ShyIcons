#pragma once
#include <windows.h>
#include <shlobj.h>
#include <string>

namespace raid {
enum class StartupState { Absent, Ours, Conflict, Error };

namespace startup_detail {
struct Paths {
    std::wstring exe, directory, link;
    bool load() {
        exe.resize(32768);
        DWORD length=GetModuleFileNameW(nullptr,exe.data(),DWORD(exe.size()));
        if(!length || length>=exe.size())return false;
        exe.resize(length);
        auto slash=exe.find_last_of(L"\\/");
        if(slash==std::wstring::npos)return false;
        directory=exe.substr(0,slash==2?3:slash);
        PWSTR folder=nullptr;
        HRESULT result=SHGetKnownFolderPath(FOLDERID_Startup,0,nullptr,&folder);
        if(SUCCEEDED(result) && folder)link=folder;
        CoTaskMemFree(folder);
        if(link.empty())return false;
        link+=L"\\捣乱 Windows.lnk";
        return true;
    }
};

struct Shortcut {
    IShellLinkW* shell=nullptr;
    IPersistFile* file=nullptr;
    Shortcut()=default;
    Shortcut(const Shortcut&)=delete;
    Shortcut& operator=(const Shortcut&)=delete;
    ~Shortcut(){
        if(file)file->Release();
        if(shell)shell->Release();
    }
    bool open(){
        return SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,
                                          IID_PPV_ARGS(&shell))) &&
               SUCCEEDED(shell->QueryInterface(IID_PPV_ARGS(&file)));
    }
};

// Inspect the saved target directly. Do not resolve missing targets or search
// for moved programs: a shortcut belonging to a different copy must survive.
inline StartupState inspect(const Paths& p,bool* configured=nullptr){
    DWORD attrs=GetFileAttributesW(p.link.c_str());
    if(attrs==INVALID_FILE_ATTRIBUTES)
        return GetLastError()==ERROR_FILE_NOT_FOUND ? StartupState::Absent : StartupState::Error;
    if(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))return StartupState::Conflict;
    Shortcut shortcut;
    if(!shortcut.open())return StartupState::Error;
    if(FAILED(shortcut.file->Load(p.link.c_str(),STGM_READ)))return StartupState::Conflict;
    std::wstring buffer(32768,L'\0');
    auto* shell=shortcut.shell;
    if(shell->GetPath(buffer.data(),int(buffer.size()),nullptr,SLGP_RAWPATH)!=S_OK ||
       CompareStringOrdinal(buffer.c_str(),-1,p.exe.c_str(),-1,TRUE)!=CSTR_EQUAL)
        return StartupState::Conflict;
    if(configured){
        *configured=shell->GetArguments(buffer.data(),int(buffer.size()))==S_OK &&
            std::wstring(buffer.c_str())==L"/background" &&
            shell->GetWorkingDirectory(buffer.data(),int(buffer.size()))==S_OK &&
            CompareStringOrdinal(buffer.c_str(),-1,p.directory.c_str(),-1,TRUE)==CSTR_EQUAL;
    }
    return StartupState::Ours;
}

inline bool save(const Paths& p,StartupState original){
    Shortcut shortcut;
    if(!shortcut.open())return false;
    auto* shell=shortcut.shell;
    if(FAILED(shell->SetPath(p.exe.c_str())) ||
       FAILED(shell->SetArguments(L"/background")) ||
       FAILED(shell->SetWorkingDirectory(p.directory.c_str())) ||
       FAILED(shell->SetDescription(L"捣乱 Windows · 登录后在通知区域运行")))return false;

    // Stage a complete file before switching it into place. If the name was
    // vacant, MoveFileEx must never replace a file created in the meantime.
    GUID id{};
    wchar_t tag[40]{};
    if(FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id,tag,40))return false;
    const std::wstring temp=p.link+L"."+tag+L".lnk";
    DWORD flags=original==StartupState::Ours?MOVEFILE_REPLACE_EXISTING:0;
    bool saved=SUCCEEDED(shortcut.file->Save(temp.c_str(),FALSE)) &&
               inspect(p)==original && MoveFileExW(temp.c_str(),p.link.c_str(),flags);
    if(!saved)DeleteFileW(temp.c_str());
    return saved;
}
} // namespace startup_detail

inline StartupState startupState(){
    startup_detail::Paths p;
    return p.load()?startup_detail::inspect(p):StartupState::Error;
}

inline bool setStartup(bool enable){
    startup_detail::Paths p;
    if(!p.load())return false;
    bool configured=false;
    StartupState state=startup_detail::inspect(p,&configured);
    if(state==StartupState::Conflict || state==StartupState::Error)return false;
    if(!enable){
        if(state==StartupState::Absent)return true;
        return DeleteFileW(p.link.c_str()) && startup_detail::inspect(p)==StartupState::Absent;
    }
    if(configured)return true;
    if(!startup_detail::save(p,state))return false;
    return startup_detail::inspect(p,&configured)==StartupState::Ours && configured;
}
} // namespace raid
