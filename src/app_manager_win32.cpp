#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <commdlg.h>
#include "abridge/adb_guest_runtime.h"
#include <string>
#include <vector>
#include <algorithm>
#include <cwctype>
#include <iterator>
#include <thread>
#include <functional>
#include <atomic>
#include <exception>

namespace {
constexpr int ID_LIST=1001, ID_REFRESH=1002, ID_INSTALL=1003, ID_LAUNCH=1004, ID_STOP=1005, ID_INFO=1006;
constexpr UINT WM_APP_OPERATION_DONE=WM_APP+1;
enum class Operation { Refresh, Install, Launch, Inspect, Stop };
struct OperationResult { Operation operation; abridge::RuntimeResult result; };
HWND g_list=nullptr, g_status=nullptr, g_title=nullptr, g_subtitle=nullptr, g_section=nullptr, g_dropzone=nullptr, g_sidebar_label=nullptr;
HBRUSH g_background=nullptr, g_sidebar_brush=nullptr; HFONT g_font=nullptr, g_heading_font=nullptr, g_button_font=nullptr;
constexpr COLORREF C_BG=RGB(15,23,42), C_TEXT=RGB(226,232,240), C_MUTED=RGB(148,163,184);
std::atomic_bool g_worker_active{false};
HWND g_buttons[6]{};
std::vector<std::string> g_packages;

void layout_controls(HWND hwnd) {
    RECT client{};
    if(!GetClientRect(hwnd,&client)) return;
    const int width=client.right-client.left;
    const int height=client.bottom-client.top;
    constexpr int main_left=224, right_margin=28;
    if(g_sidebar_label) MoveWindow(g_sidebar_label,22,28,150,42,TRUE);
    for(int i=0;i<6;++i) if(g_buttons[i]) MoveWindow(g_buttons[i],18,94+i*58,160,44,TRUE);
    if(g_title) MoveWindow(g_title,main_left,24,std::max(240,width-main_left-right_margin),42,TRUE);
    if(g_subtitle) MoveWindow(g_subtitle,main_left,68,std::max(240,width-main_left-right_margin),24,TRUE);
    if(g_dropzone) MoveWindow(g_dropzone,main_left,112,std::max(240,width-main_left-right_margin),72,TRUE);
    if(g_section) MoveWindow(g_section,main_left,202,std::max(240,width-main_left-right_margin),28,TRUE);
    if(g_list) { MoveWindow(g_list,main_left,236,std::max(240,width-main_left-right_margin),std::max(120,height-326),TRUE); ListView_SetColumnWidth(g_list,0,std::max(200,width-main_left-right_margin-24)); }
    if(g_status) MoveWindow(g_status,main_left,height-64,std::max(240,width-main_left-right_margin),36,TRUE);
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
std::string wide_to_utf8(const std::wstring& value) {
    if(value.empty()) return {};
    const int n=WideCharToMultiByte(CP_UTF8,0,value.data(),static_cast<int>(value.size()),nullptr,0,nullptr,nullptr);
    if(n<=0) return {};
    std::string out(static_cast<std::size_t>(n),'\0');
    if(WideCharToMultiByte(CP_UTF8,0,value.data(),static_cast<int>(value.size()),out.data(),n,nullptr,nullptr)<=0) return {};
    return out;
}
bool is_apk_path(const std::wstring& path) {
    const auto dot=path.find_last_of(L'.');
    if(dot==std::wstring::npos) return false;
    std::wstring ext=path.substr(dot);
    std::transform(ext.begin(),ext.end(),ext.begin(),[](wchar_t c){ return static_cast<wchar_t>(std::towlower(c)); });
    return ext==L".apk";
}
void install_paths(HWND hwnd,std::vector<std::string> paths) {
    if(paths.empty()) { status("No valid APK files were selected. Drop .apk files here."); return; }
    if(paths.size()>20) { status("Please install no more than 20 APK files at a time."); return; }
    run_async(hwnd,Operation::Install,[paths=std::move(paths)] {
        abridge::AdbGuestRuntimeBackend backend;
        abridge::RuntimeResult aggregate{true,"install_batch",""};
        std::size_t succeeded=0,failed=0;
        for(const auto& path:paths) {
            const auto result=backend.install_apk(path);
            if(result.success) ++succeeded; else ++failed;
            aggregate.message += (result.success?"[OK] ":"[FAILED] ")+path+" — "+result.code+" "+result.message+"\n";
        }
        aggregate.success=failed==0;
        aggregate.code="install_batch";
        aggregate.message="Installed "+std::to_string(succeeded)+" of "+std::to_string(paths.size())+" APK file(s).\n"+aggregate.message;
        return aggregate;
    });
}
void install(HWND hwnd) {
    wchar_t path[32768]{};
    OPENFILENAMEW ofn{}; ofn.lStructSize=sizeof(ofn); ofn.hwndOwner=hwnd;
    ofn.lpstrFilter=L"Android package (*.apk)\0*.apk\0All files (*.*)\0*.*\0";
    ofn.lpstrFile=path; ofn.nMaxFile=static_cast<DWORD>(std::size(path));
    ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_ALLOWMULTISELECT|OFN_EXPLORER;
    if(!GetOpenFileNameW(&ofn)) return;
    std::vector<std::string> paths;
    const wchar_t* cursor=path;
    const std::wstring first(cursor);
    cursor+=first.size()+1;
    if(*cursor==L'\0') {
        if(is_apk_path(first)) paths.push_back(wide_to_utf8(first));
    } else {
        const std::wstring directory=first;
        while(*cursor) {
            std::wstring full=directory+L"\\"+cursor;
            if(is_apk_path(full)) paths.push_back(wide_to_utf8(full));
            cursor+=wcslen(cursor)+1;
        }
    }
    install_paths(hwnd,std::move(paths));
}
void handle_drop_files(HWND hwnd,HDROP drop) {
    std::vector<std::string> paths;
    const UINT count=DragQueryFileW(drop,0xFFFFFFFF,nullptr,0);
    if(count>20) {
        DragFinish(drop);
        status("Please drop no more than 20 APK files at a time.");
        return;
    }
    for(UINT i=0;i<count;++i) {
        const UINT length=DragQueryFileW(drop,i,nullptr,0);
        if(length==0 || length>=32768) continue;
        std::wstring path(static_cast<std::size_t>(length)+1,L'\0');
        if(DragQueryFileW(drop,i,path.data(),length+1)==0) continue;
        path.resize(length);
        if(is_apk_path(path)) {
            auto utf8=wide_to_utf8(path);
            if(!utf8.empty()) paths.push_back(std::move(utf8));
        }
    }
    DragFinish(drop);
    if(paths.empty()) { status("No .apk files found. Drop one or more APK files onto Wizky."); return; }
    install_paths(hwnd,std::move(paths));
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
    if(operation==Operation::Install) {
        std::string summary=result.message;
        constexpr std::size_t max_summary_bytes=12000;
        if(summary.size()>max_summary_bytes) summary.resize(max_summary_bytes),summary+="\\n\\n[Output truncated by Wizky.]";
        const auto text=widen(summary);
        MessageBoxW(hwnd,text.c_str(),L"Wizky — APK installation",result.success?MB_OK|MB_ICONINFORMATION:MB_OK|MB_ICONWARNING);
        status(result.success?"APK installation completed.":"One or more APK installations failed.");
        refresh_async(hwnd);
        return;
    }
    const char* action=operation==Operation::Launch?"Launch":"Stop";
    status(std::string(action)+": "+(result.success?"success — ":"failed — ")+result.code+" "+result.message);
}
LRESULT CALLBACK window_proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_DRAWITEM: {
        const auto* item=reinterpret_cast<const DRAWITEMSTRUCT*>(lp);
        if(item && item->CtlType==ODT_BUTTON) {
            const bool down=(item->itemState&ODS_SELECTED)!=0;
            const bool disabled=(item->itemState&ODS_DISABLED)!=0;
            const bool accent=item->CtlID==ID_INSTALL;
            const COLORREF color=disabled?RGB(51,65,85):(accent?(down?RGB(37,99,235):RGB(59,130,246)):(down?RGB(51,65,85):RGB(30,41,59)));
            HBRUSH brush=CreateSolidBrush(color); HPEN pen=CreatePen(PS_SOLID,1,color);
            HGDIOBJ oldBrush=SelectObject(item->hDC,brush), oldPen=SelectObject(item->hDC,pen);
            RoundRect(item->hDC,item->rcItem.left,item->rcItem.top,item->rcItem.right,item->rcItem.bottom,12,12);
            SelectObject(item->hDC,oldBrush); SelectObject(item->hDC,oldPen); DeleteObject(brush); DeleteObject(pen);
            wchar_t label[128]{}; GetWindowTextW(item->hwndItem,label,static_cast<int>(std::size(label)));
            SetBkMode(item->hDC,TRANSPARENT); SetTextColor(item->hDC,disabled?RGB(148,163,184):RGB(248,250,252));
            HGDIOBJ oldFont=SelectObject(item->hDC,g_button_font?g_button_font:GetStockObject(DEFAULT_GUI_FONT));
            RECT textRect=item->rcItem; DrawTextW(item->hDC,label,-1,&textRect,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            SelectObject(item->hDC,oldFont);
            if(item->itemState&ODS_FOCUS) DrawFocusRect(item->hDC,&item->rcItem);
            return TRUE;
        }
        break;
    }
    case WM_ERASEBKGND: { HDC dc=reinterpret_cast<HDC>(wp); RECT r{}; GetClientRect(hwnd,&r); FillRect(dc,&r,g_background?g_background:GetSysColorBrush(COLOR_WINDOW)); RECT side{0,0,196,r.bottom}; FillRect(dc,&side,g_sidebar_brush?g_sidebar_brush:GetSysColorBrush(COLOR_3DFACE)); return 1; }
    case WM_CTLCOLORSTATIC: { HDC dc=reinterpret_cast<HDC>(wp); SetBkMode(dc,TRANSPARENT); HWND c=reinterpret_cast<HWND>(lp); SetTextColor(dc,(c==g_title||c==g_section||c==g_sidebar_label)?C_TEXT:C_MUTED); return reinterpret_cast<INT_PTR>(g_background?g_background:GetSysColorBrush(COLOR_WINDOW)); }
    case WM_CREATE: {
        INITCOMMONCONTROLSEX icc{sizeof(icc),ICC_LISTVIEW_CLASSES}; InitCommonControlsEx(&icc);
        g_background=CreateSolidBrush(RGB(15,23,42));
        g_sidebar_brush=CreateSolidBrush(RGB(10,16,30));
        g_font=CreateFontW(-16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_SWISS,L"Segoe UI");
        g_heading_font=CreateFontW(-30,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_SWISS,L"Segoe UI");
        g_button_font=CreateFontW(-15,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_SWISS,L"Segoe UI");
        g_sidebar_label=CreateWindowW(L"STATIC",L"W I Z K Y",WS_CHILD|WS_VISIBLE,22,28,150,42,hwnd,nullptr,nullptr,nullptr);
        g_title=CreateWindowW(L"STATIC",L"My Android apps",WS_CHILD|WS_VISIBLE,224,24,600,42,hwnd,nullptr,nullptr,nullptr);
        g_subtitle=CreateWindowW(L"STATIC",L"APP CENTER  /  Manage, install and launch Android applications",WS_CHILD|WS_VISIBLE,224,68,760,24,hwnd,nullptr,nullptr,nullptr);
        g_dropzone=CreateWindowExW(0,L"STATIC",L"DROP APK FILES HERE\\nDrag and drop one or more APK files to install",WS_CHILD|WS_VISIBLE|SS_CENTER|SS_CENTERIMAGE|WS_BORDER,224,112,900,72,hwnd,nullptr,nullptr,nullptr);
        g_section=CreateWindowW(L"STATIC",L"Installed applications",WS_CHILD|WS_VISIBLE,224,202,600,28,hwnd,nullptr,nullptr,nullptr);
        g_list=CreateWindowExW(0,WC_LISTVIEWW,L"",WS_CHILD|WS_VISIBLE|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS,224,236,900,420,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_LIST)),nullptr,nullptr);
        ListView_SetExtendedListViewStyle(g_list,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
        ListView_SetBkColor(g_list,RGB(17,27,46)); ListView_SetTextBkColor(g_list,RGB(17,27,46)); ListView_SetTextColor(g_list,RGB(226,232,240));
        LVCOLUMNW col{}; col.mask=LVCF_TEXT|LVCF_WIDTH; col.pszText=const_cast<wchar_t*>(L"Android package"); col.cx=850; ListView_InsertColumn(g_list,0,&col);
        const wchar_t* labels[]={L"Home",L"Install APK",L"Refresh apps",L"Launch app",L"App details",L"Stop emulator"};
        const int ids[]={ID_REFRESH,ID_INSTALL,ID_REFRESH,ID_LAUNCH,ID_INFO,ID_STOP};
        for(int i=0;i<6;++i) { g_buttons[i]=CreateWindowW(L"BUTTON",labels[i],WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,18,94+i*58,160,44,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(ids[i])),nullptr,nullptr); SendMessageW(g_buttons[i],WM_SETFONT,reinterpret_cast<WPARAM>(g_button_font),TRUE); }
        g_status=CreateWindowW(L"STATIC",L"Connecting to Android emulator…",WS_CHILD|WS_VISIBLE,224,696,900,36,hwnd,nullptr,nullptr,nullptr);
        SendMessageW(g_title,WM_SETFONT,reinterpret_cast<WPARAM>(g_heading_font),TRUE);
        for(HWND c:{g_subtitle,g_section,g_status,g_dropzone,g_sidebar_label}) SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(g_font),TRUE);
        DragAcceptFiles(hwnd,TRUE);
        layout_controls(hwnd); refresh_async(hwnd); return 0;
    }
    case WM_COMMAND:
        switch(LOWORD(wp)) {
        case ID_REFRESH: refresh_async(hwnd); return 0;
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
    case WM_DROPFILES:
        if(g_worker_active.load()) { DragFinish(reinterpret_cast<HDROP>(wp)); status("Please wait for the current operation to finish before dropping more APKs."); return 0; }
        handle_drop_files(hwnd,reinterpret_cast<HDROP>(wp));
        return 0;
    case WM_APP_OPERATION_DONE:
        handle_operation(hwnd,reinterpret_cast<OperationResult*>(lp));
        return 0;
    case WM_SIZE:
        layout_controls(hwnd);
        return 0;
    case WM_GETMINMAXINFO: {
        auto* limits=reinterpret_cast<MINMAXINFO*>(lp);
        limits->ptMinTrackSize.x=980;
        limits->ptMinTrackSize.y=650;
        return 0;
    }
    case WM_CLOSE:
        if(g_worker_active.load()) {
            status("Please wait for the current operation to finish before closing.");
            return 0;
        }
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        DragAcceptFiles(hwnd,FALSE);
        if(g_background) DeleteObject(g_background);
        if(g_sidebar_brush) DeleteObject(g_sidebar_brush);
        if(g_font) DeleteObject(g_font);
        if(g_heading_font) DeleteObject(g_heading_font);
        if(g_button_font) DeleteObject(g_button_font);
        PostQuitMessage(0); return 0;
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
        CW_USEDEFAULT,CW_USEDEFAULT,1180,760,nullptr,nullptr,instance,nullptr);
    if(!hwnd) return 1;
    ShowWindow(hwnd,show); UpdateWindow(hwnd);
    MSG msg{}; while(GetMessageW(&msg,nullptr,0,0)>0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return static_cast<int>(msg.wParam);
}
