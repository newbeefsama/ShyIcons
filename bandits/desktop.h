#pragma once
#include <shlobj.h>
#include <shlwapi.h>
#include <exdisp.h>
#include <vector>

// Snapshot only. Never select, mask, move or open an item.
inline std::vector<POINT> desktopSpawns(int width, int height, HWND& list) {
    list = nullptr;
    std::vector<POINT> points;
    IShellWindows* windows = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellWindows, nullptr, CLSCTX_ALL,
                                IID_PPV_ARGS(&windows)))) return points;
    VARIANT location = {}, empty = {};
    location.vt = VT_I4;
    location.lVal = CSIDL_DESKTOP;
    long hwnd = 0;
    IDispatch* dispatch = nullptr;
    windows->FindWindowSW(&location, &empty, SWC_DESKTOP, &hwnd,
                          SWFO_NEEDDISPATCH, &dispatch);
    windows->Release();
    if (!dispatch) return points;
    IShellBrowser* browser = nullptr;
    IUnknown_QueryService(dispatch, SID_STopLevelBrowser, IID_PPV_ARGS(&browser));
    dispatch->Release();
    if (!browser) return points;
    IShellView* shell = nullptr;
    browser->QueryActiveShellView(&shell);
    browser->Release();
    if (!shell) return points;
    HWND parent = nullptr;
    shell->GetWindow(&parent);
    list = parent ? FindWindowExW(parent, nullptr, L"SysListView32", nullptr) : nullptr;
    IFolderView2* view = nullptr;
    shell->QueryInterface(IID_PPV_ARGS(&view));
    shell->Release();
    if (!view) return points;

    IShellFolder* folder = nullptr;
    POINT origin = {}, gap = {};
    int count = 0;
    if (list && IsWindowVisible(list) && ClientToScreen(list, &origin) &&
        SUCCEEDED(view->GetSpacing(&gap)) && gap.x > 0 &&
        SUCCEEDED(view->ItemCount(SVGIO_ALLVIEW, &count)) &&
        SUCCEEDED(view->GetFolder(IID_PPV_ARGS(&folder))) && folder) {
        int radius = int(gap.x * .313 + .5);
        for (int i = 0; i < count; ++i) {
            PITEMID_CHILD id = nullptr;
            if (FAILED(view->Item(i, &id)) || !id) continue;
            PCUITEMID_CHILD item = id;
            SFGAOF flags = SFGAO_FOLDER | SFGAO_LINK | SFGAO_FILESYSTEM;
            POINT p = {};
            if (SUCCEEDED(folder->GetAttributesOf(1, &item, &flags)) &&
                ((flags & SFGAO_LINK) || ((flags & SFGAO_FOLDER) && (flags & SFGAO_FILESYSTEM))) &&
                SUCCEEDED(view->GetItemPosition(id, &p))) {
                p.x += origin.x + radius;
                p.y += origin.y + radius;
                if (p.x >= 0 && p.x < width && p.y >= 0 && p.y < height)
                    points.push_back(p);
            }
            CoTaskMemFree(id);
        }
        folder->Release();
    }
    view->Release();
    return points;
}
