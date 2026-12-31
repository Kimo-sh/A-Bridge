#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include "abridge/adb_guest_runtime.h"
#include "abridge/ai_assistant_win32.h"
#include <string>
#include <vector>
#include <algorithm>
#include <iterator>
#include <thread>
#include <functional>
#include <atomic>
#include <exception>

namespace {
constexpr int ID_LIST=1001, ID_REFRESH=1002, ID_INSTALL=1003, ID_LAUNCH=1004, ID_STOP=1005, ID_INFO=1006, ID_AI_CHAT=1007;
constexpr UINT WM_APP_OPERATION_DONE=WM_APP+1;
enum class Operation { Refresh, Install, Launch, Inspect, Stop };
struct OperationResult { Operation operation; abridge::RuntimeResult result; };
HWND g_list=nullptr, g_status=nullptr;
std::atomic_bool g_worker_active{false};
HWND g_buttons[6]{};
std::vector<std::string> g_packages;

void layout_controls(HWND hwnd) {
    RECT client{};
    if(!GetClientRect(hwnd,&client)) return;
    const int width=client.right-client.left;
    const int height=client.bottom-client.top;
    constexpr int margin=12, gap=8, button_height=30, status_height=24;
    const int button_y=height-margin-status_height-gap-button_height;
    const int usable=std::max(0,width-2*margin-gap*5);
    const int button_width=usable/6;
    if(g_list) {
        MoveWindow(g_list,margin,margin,std::max(100,width-2*margin),
            std::max(100,button_y-2*margin),TRUE);
        ListView_SetColumnWidth(g_list,0,std::max(200,width-2*margin-24));
    }
    for(int i=0;i<6;++i) {
        if(!g_buttons[i]) continue;
        const int x=margin+i*(button_width+gap);
        const int w=(i==5)?std::max(80,width-margin-x):button_width;
        MoveWindow(g_buttons[i],x,button_y,w,button_height,TRUE);
    }
    if(g_status) MoveWindow(g_status,margin,height-margin-status_height,
        std::max(100,width-2*margin),status_height,TRUE);
}
std::wstring widen(const std::string& s) {
    if(s.empty()) return {};
    const int n=MultiByteToWideChar(CP_UTF8,0,s.data(),static_cast<int>(s.size()),nullptr,0);
    if(n<=0) return L"(invalid text)";
    std::wstring out(static_cast<std::size_t>(n),L'\0');
    MultiByteToWideChar(CP_UTF8,0,s.data(),static_cast<int>(s.size()),out.data(),n);
    return out;
}
void status(const std::string& s) { SetWindowTextW(g_status,widen(s).c_str()); }
void set_busy(bool busy) {
    for(HWND button:g_buttons) if(button) EnableWindow(button,busy?FALSE:TRUE);
    if(g_list) EnableWindow(g_list,busy?FALSE:TRUE);
}
void run_async(HWND hwnd, Operation operation, std::function<abridge::RuntimeResult()> work) {
    bool expected=false;
    if(!g_worker_active.compare_exchange_strong(expected,true)) return;
    set_busy(true);
    status("Working... The window remains responsive.");
    try {
        std::thread([hwnd,operation,work=std::move(work)]() mutable {
            OperationResult* payload=nullptr;
            try {
                payload=new OperationResult{operation,work()};
            } catch(const std::exception& e) {
                payload=new OperationResult{operation,{false,"worker_exception",e.what()}};
            } catch(...) {
                payload=new OperationResult{operation,{false,"worker_exception","Unknown background operation error."}};
            }
            if(!PostMessageW(hwnd,WM_APP_OPERATION_DONE,0,reinterpret_cast<LPARAM>(payload))) {
                delete payload;
                g_worker_active.store(false);
            }
        }).detach();
    } catch(...) {
        g_worker_active.store(false);
        set_busy(false);
        status("Could not start the background operation.");
    }
}
std::vector<std::string> parse_packages(const std::string& output) {
    std::vector<std::string> packages;
    std::size_t p=0;
    while(p<output.size()) {
        const auto e=output.find_first_of("\r\n",p);
        const auto line=output.substr(p,e==std::string::npos?e:e-p);
        if(line.rfind("package:",0)==0) {
            const auto name=line.substr(8);
            if(!name.empty()) packages.push_back(name);
        }
        if(e==std::string::npos) break;
        p=e+1;
    }
    std::sort(packages.begin(),packages.end());
    packages.erase(std::unique(packages.begin(),packages.end()),packages.end());
    return packages;
}
std::string selected() {
    const int i=ListView_GetNextItem(g_list,-1,LVNI_SELECTED);
    return i>=0 && static_cast<std::size_t>(i)<g_packages.size()?g_packages[static_cast<std::size_t>(i)]:std::string{};
}
void refresh_async(HWND hwnd) {
    run_async(hwnd,Operation::Refresh,[] {
        abridge::AdbGuestRuntimeBackend backend;
        return backend.list_apps();
    });
}
void install(HWND hwnd) {
    wchar_t path[32768]{};
    OPENFILENAMEW ofn{}; ofn.lStructSize=sizeof(ofn); ofn.hwndOwner=hwnd;
    ofn.lpstrFilter=L"Android package (*.apk)\0*.apk\0All files (*.*)\0*.*\0";
    ofn.lpstrFile=path; ofn.nMaxFile=static_cast<DWORD>(std::size(path));
    ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&ofn)) return;
    const auto n=WideCharToMultiByte(CP_UTF8,0,path,-1,nullptr,0,nullptr,nullptr);
    if(n<=1) { status("Invalid APK path encoding."); return; }
    std::string utf8(static_cast<std::size_t>(n),'\0');
    WideCharToMultiByte(CP_UTF8,0,path,-1,utf8.data(),n,nullptr,nullptr);
    utf8.resize(static_cast<std::size_t>(n-1));
    run_async(hwnd,Operation::Install,[pathUtf8=std::move(utf8)] {
        abridge::AdbGuestRuntimeBackend backend;
        return backend.install_apk(pathUtf8);
    });
}
void handle_operation(HWND hwnd, OperationResult* payload) {
    const auto operation=payload->operation;
    const auto result=std::move(payload->result);
    delete payload;
    g_worker_active.store(false);
    set_busy(false);
    if(operation==Operation::Refresh) {
        ListView_DeleteAllItems(g_list); g_packages.clear();
        if(!result.success) {
            status("Cannot list apps: "+result.code+" — "+result.message);
            return;
        }
        g_packages=parse_packages(result.message);
        for(std::size_t i=0;i<g_packages.size();++i) {
            LVITEMW item{}; item.mask=LVIF_TEXT; item.iItem=static_cast<int>(i);
            const auto name=widen(g_packages[i]); item.pszText=const_cast<wchar_t*>(name.c_str());
            ListView_InsertItem(g_list,&item);
        }
        status("Installed third-party apps: "+std::to_string(g_packages.size())+". Exactly one online emulator is required.");
        return;
    }
    if(operation==Operation::Inspect) {
        if(!result.success) { status("Details failed: "+result.code+" — "+result.message); return; }
        std::string details=result.message;
        constexpr std::size_t max_dialog_bytes=12000;
        if(details.size()>max_dialog_bytes) details.resize(max_dialog_bytes),details+="\n\n[Output truncated by Wizky.]";
        const auto text=widen(details);
        MessageBoxW(hwnd,text.c_str(),L"Wizky — Android package details",MB_OK|MB_ICONINFORMATION);
        status("Package details retrieved successfully.");
        return;
    }
    const char* action=operation==Operation::Install?"Install":operation==Operation::Launch?"Launch":"Stop";
    status(std::string(action)+": "+(result.success?"success — ":"failed — ")+result.code+" "+result.message);
    if(operation==Operation::Install && result.success) refresh_async(hwnd);
}
LRESULT CALLBACK window_proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE: {
        INITCOMMONCONTROLSEX icc{sizeof(icc),ICC_LISTVIEW_CLASSES}; InitCommonControlsEx(&icc);
        g_list=CreateWindowExW(WS_EX_CLIENTEDGE,WC_LISTVIEWW,L"",WS_CHILD|WS_VISIBLE|LVS_REPORT|LVS_SINGLESEL,
            12,12,660,360,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_LIST)),nullptr,nullptr);
        LVCOLUMNW col{}; col.mask=LVCF_TEXT|LVCF_WIDTH; col.pszText=const_cast<wchar_t*>(L"Android package"); col.cx=630;
        ListView_InsertColumn(g_list,0,&col);
        g_buttons[0]=CreateWindowW(L"BUTTON",L"Refresh",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,12,382,105,30,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_REFRESH)),nullptr,nullptr);
        g_buttons[1]=CreateWindowW(L"BUTTON",L"Install APK",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,125,382,105,30,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_INSTALL)),nullptr,nullptr);
        g_buttons[2]=CreateWindowW(L"BUTTON",L"Launch selected",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,238,382,130,30,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_LAUNCH)),nullptr,nullptr);
        g_buttons[3]=CreateWindowW(L"BUTTON",L"App details",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,376,382,105,30,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_INFO)),nullptr,nullptr);
        g_buttons[4]=CreateWindowW(L"BUTTON",L"Stop emulator",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,489,382,120,30,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_STOP)),nullptr,nullptr);
        g_buttons[5]=CreateWindowW(L"BUTTON",L"AI Assistant",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,615,382,105,30,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_AI_CHAT)),nullptr,nullptr);
        g_status=CreateWindowW(L"STATIC",L"Connect one Android emulator, then press Refresh.",WS_CHILD|WS_VISIBLE,12,420,660,42,hwnd,nullptr,nullptr,nullptr);
        layout_controls(hwnd);
        refresh_async(hwnd); return 0;
    }
    case WM_COMMAND:
        switch(LOWORD(wp)) {
        case ID_REFRESH: refresh_async(hwnd); return 0;
        case ID_AI_CHAT: show_ai_assistant(hwnd); return 0;
        case ID_INSTALL: install(hwnd); return 0;
        case ID_LAUNCH: {
            const auto pkg=selected(); if(pkg.empty()) { status("Select an application first."); return 0; }
            run_async(hwnd,Operation::Launch,[pkg] {
                abridge::AdbGuestRuntimeBackend backend;
                return backend.launch_app(pkg);
            });
            return 0;
        }
        case ID_INFO: {
            const auto pkg=selected(); if(pkg.empty()) { status("Select an application first."); return 0; }
            run_async(hwnd,Operation::Inspect,[pkg] {
                abridge::AdbGuestRuntimeBackend backend;
                return backend.app_info(pkg);
            });
            return 0;
        }
        case ID_STOP: {
            if(MessageBoxW(hwnd,L"Stop the connected Android emulator?",L"Wizky",MB_YESNO|MB_ICONWARNING)!=IDYES) return 0;
            run_async(hwnd,Operation::Stop,[] {
                abridge::AdbGuestRuntimeBackend backend;
                return backend.stop();
            });
            return 0;
        }}
        break;
    case WM_NOTIFY: {
        const auto* header=reinterpret_cast<const NMHDR*>(lp);
        if(header && header->idFrom==ID_LIST && header->code==LVN_ITEMACTIVATE) {
            const auto pkg=selected();
            if(pkg.empty()) { status("Select an application first."); return 0; }
            run_async(hwnd,Operation::Launch,[pkg] {
                abridge::AdbGuestRuntimeBackend backend;
                return backend.launch_app(pkg);
            });
            return 0;
        }
        break;
    }
    case WM_APP_OPERATION_DONE:
        handle_operation(hwnd,reinterpret_cast<OperationResult*>(lp));
        return 0;
    case WM_SIZE:
        layout_controls(hwnd);
        return 0;
    case WM_GETMINMAXINFO: {
        auto* limits=reinterpret_cast<MINMAXINFO*>(lp);
        limits->ptMinTrackSize.x=790;
        limits->ptMinTrackSize.y=510;
        return 0;
    }
    case WM_CLOSE:
        if(g_worker_active.load()) {
            status("Please wait for the current operation to finish before closing.");
            return 0;
        }
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE, PWSTR,int show) {
    const wchar_t cls[]=L"WizkyAppManagerWindow";
    WNDCLASSW wc{}; wc.lpfnWndProc=window_proc; wc.hInstance=instance; wc.lpszClassName=cls;
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512)); wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
    if(!RegisterClassW(&wc)) return 1;
    HWND hwnd=CreateWindowExW(0,cls,L"Wizky — Android App Manager",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,790,510,nullptr,nullptr,instance,nullptr);
    if(!hwnd) return 1;
    ShowWindow(hwnd,show); UpdateWindow(hwnd);
    MSG msg{}; while(GetMessageW(&msg,nullptr,0,0)>0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return static_cast<int>(msg.wParam);
}
