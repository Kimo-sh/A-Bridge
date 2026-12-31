#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <memory>
#include <iterator>
#include <sstream>

#pragma comment(lib, "winhttp.lib")

namespace {
constexpr int ID_CHAT_INPUT=2101, ID_CHAT_SEND=2102, ID_CHAT_OUTPUT=2103;
constexpr UINT WM_CHAT_DONE=WM_APP+20;
struct ChatResult { std::string text; bool ok=false; };
struct Message { std::string role, content; };
HWND g_chat=nullptr, g_input=nullptr, g_output=nullptr, g_send=nullptr, g_chat_status=nullptr;
std::atomic_bool g_chat_busy{false};
std::vector<Message> g_history;

std::string utf8_from_wide(const std::wstring& value) {
    if(value.empty()) return {};
    int n=WideCharToMultiByte(CP_UTF8,0,value.data(),(int)value.size(),nullptr,0,nullptr,nullptr);
    if(n<=0) return {};
    std::string out((size_t)n,'\0');
    WideCharToMultiByte(CP_UTF8,0,value.data(),(int)value.size(),out.data(),n,nullptr,nullptr);
    return out;
}
std::wstring wide_from_utf8(const std::string& value) {
    if(value.empty()) return {};
    int n=MultiByteToWideChar(CP_UTF8,0,value.data(),(int)value.size(),nullptr,0);
    if(n<=0) return L"Invalid UTF-8 response.";
    std::wstring out((size_t)n,L'\0');
    MultiByteToWideChar(CP_UTF8,0,value.data(),(int)value.size(),out.data(),n);
    return out;
}
std::string json_escape(const std::string& s) {
    std::string o;
    for(unsigned char c:s) {
        switch(c) {
        case '"': o+="\\\""; break;
        case '\\': o+="\\\\"; break;
        case '\n': o+="\\n"; break;
        case '\r': o+="\\r"; break;
        case '\t': o+="\\t"; break;
        default: if(c>=0x20) o+=(char)c;
        }
    }
    return o;
}
bool extract_content(const std::string& json,std::string& out) {
    const std::string key="\"content\":\"";
    auto p=json.find(key);
    if(p==std::string::npos) return false;
    p+=key.size();
    bool esc=false;
    for(;p<json.size();++p) {
        char c=json[p];
        if(esc) {
            switch(c) {
            case 'n': out+='\n'; break; case 'r': out+='\r'; break;
            case 't': out+='\t'; break; case '"': out+='"'; break;
            case '\\': out+='\\'; break; case '/': out+='/'; break;
            default: out+=c; break;
            }
            esc=false;
        } else if(c=='\\') esc=true;
        else if(c=='"') return true;
        else out+=c;
    }
    return false;
}
std::string build_request() {
    std::ostringstream body;
    body << "{\"model\":\"nvidia/nemotron-3-ultra-550b-a55b\",\"stream\":false,"
         << "\"temperature\":0.4,\"max_tokens\":1200,\"messages\":["
         << "{\"role\":\"system\",\"content\":\"You are Wizky Assistant. Help with Android APK compatibility, ADB, emulator management, and Windows troubleshooting. Reply in the user's language. Do not claim to execute actions on the user's computer.\"}";
    for(const auto& m:g_history)
        body << ",{\"role\":\"" << m.role << "\",\"content\":\"" << json_escape(m.content) << "\"}";
    body << "]}";
    return body.str();
}
ChatResult call_nvidia(const std::string& key,const std::string& body) {
    ChatResult result;
    HINTERNET session=WinHttpOpen(L"Wizky Nemotron Assistant/0.1",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0);
    if(!session) { result.text="WinHTTP initialization failed."; return result; }
    WinHttpSetTimeouts(session,10000,10000,20000,90000);
    HINTERNET connect=WinHttpConnect(session,L"integrate.api.nvidia.com",INTERNET_DEFAULT_HTTPS_PORT,0);
    HINTERNET request=connect?WinHttpOpenRequest(connect,L"POST",L"/v1/chat/completions",
        nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE):nullptr;
    if(!request) { result.text="Could not open NVIDIA HTTPS endpoint."; if(connect)WinHttpCloseHandle(connect); WinHttpCloseHandle(session); return result; }
    std::wstring auth=L"Authorization: Bearer ";
    auth+=std::wstring(key.begin(),key.end());
    auth+=L"\r\nContent-Type: application/json\r\nAccept: application/json\r\n";
    BOOL sent=WinHttpSendRequest(request,auth.c_str(),(DWORD)-1,
        (LPVOID)body.data(),(DWORD)body.size(),(DWORD)body.size(),0);
    BOOL received=sent && WinHttpReceiveResponse(request,nullptr);
    DWORD status=0, status_size=sizeof(status);
    if(received) WinHttpQueryHeaders(request,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX,&status,&status_size,WINHTTP_NO_HEADER_INDEX);
    std::string response;
    if(received && status>=200 && status<300) {
        DWORD available=0;
        while(WinHttpQueryDataAvailable(request,&available) && available) {
            std::vector<char> buf(available);
            DWORD read=0;
            if(!WinHttpReadData(request,buf.data(),available,&read) || !read) break;
            response.append(buf.data(),read);
        }
        result.ok=extract_content(response,result.text);
        if(!result.ok) result.text="NVIDIA returned an unexpected response. Check model access and API limits.";
    } else {
        result.text=received ? ("NVIDIA API returned HTTP "+std::to_string(status)+". Check API key, model access, or quota.")
                             : "Network request failed. Check your internet connection.";
    }
    WinHttpCloseHandle(request); WinHttpCloseHandle(connect); WinHttpCloseHandle(session);
    return result;
}
void append_output(const std::wstring& line) {
    int len=GetWindowTextLengthW(g_output);
    SendMessageW(g_output,EM_SETSEL,len,len);
    SendMessageW(g_output,EM_REPLACESEL,FALSE,(LPARAM)line.c_str());
    SendMessageW(g_output,EM_SCROLLCARET,0,0);
}
void send_message(HWND hwnd) {
    if(g_chat_busy.load()) return;
    wchar_t input[6000]{};
    GetWindowTextW(g_input,input,(int)std::size(input));
    std::wstring prompt(input);
    if(prompt.empty()) return;
    char key[4096]{};
    DWORD keylen=GetEnvironmentVariableA("NVIDIA_API_KEY",key,(DWORD)sizeof(key));
    if(!keylen || keylen>=sizeof(key)) {
        SetWindowTextW(g_chat_status,L"Set NVIDIA_API_KEY in Windows environment variables, then restart Wizky.");
        return;
    }
    std::string user=utf8_from_wide(prompt);
    g_history.push_back({"user",user});
    SetWindowTextW(g_input,L"");
    append_output(L"\r\nYou: "+prompt+L"\r\n");
    SetWindowTextW(g_chat_status,L"Contacting NVIDIA Nemotron...");
    EnableWindow(g_send,FALSE);
    g_chat_busy.store(true);
    const std::string body=build_request(), api_key(key);
    std::thread([hwnd,body,api_key] {
        auto* result=new ChatResult(call_nvidia(api_key,body));
        if(!PostMessageW(hwnd,WM_CHAT_DONE,0,(LPARAM)result)) delete result;
    }).detach();
}
LRESULT CALLBACK chat_proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE:
        g_output=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"Wizky AI Assistant — NVIDIA Nemotron\r\n",
            WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL,
            12,12,700,390,hwnd,(HMENU)(INT_PTR)ID_CHAT_OUTPUT,nullptr,nullptr);
        g_input=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_AUTOVSCROLL,
            12,412,590,70,hwnd,(HMENU)(INT_PTR)ID_CHAT_INPUT,nullptr,nullptr);
        g_send=CreateWindowW(L"BUTTON",L"Send",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,
            612,412,100,70,hwnd,(HMENU)(INT_PTR)ID_CHAT_SEND,nullptr,nullptr);
        g_chat_status=CreateWindowW(L"STATIC",L"API key is read from NVIDIA_API_KEY; it is not saved by Wizky.",
            WS_CHILD|WS_VISIBLE,12,490,700,28,hwnd,nullptr,nullptr,nullptr);
        return 0;
    case WM_COMMAND:
        if(LOWORD(wp)==ID_CHAT_SEND) { send_message(hwnd); return 0; }
        break;
    case WM_CHAT_DONE: {
        std::unique_ptr<ChatResult> result((ChatResult*)lp);
        g_chat_busy.store(false); EnableWindow(g_send,TRUE);
        if(result->ok) {
            g_history.push_back({"assistant",result->text});
            append_output(L"\r\nWizky AI: "+wide_from_utf8(result->text)+L"\r\n");
            SetWindowTextW(g_chat_status,L"Connected to NVIDIA Nemotron.");
        } else {
            append_output(L"\r\nError: "+wide_from_utf8(result->text)+L"\r\n");
            SetWindowTextW(g_chat_status,L"Request failed.");
        }
        return 0;
    }
    case WM_SIZE:
        if(g_output) MoveWindow(g_output,12,12,LOWORD(lp)-24,HIWORD(lp)-130,TRUE);
        if(g_input) MoveWindow(g_input,12,HIWORD(lp)-106,LOWORD(lp)-132,70,TRUE);
        if(g_send) MoveWindow(g_send,LOWORD(lp)-112,HIWORD(lp)-106,100,70,TRUE);
        if(g_chat_status) MoveWindow(g_chat_status,12,HIWORD(lp)-30,LOWORD(lp)-24,22,TRUE);
        return 0;
    case WM_CLOSE:
        if(g_chat_busy.load()) { SetWindowTextW(g_chat_status,L"Wait for the current request to finish."); return 0; }
        DestroyWindow(hwnd); g_chat=nullptr; g_history.clear(); return 0;
    case WM_DESTROY: g_chat=nullptr; return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
}
void show_ai_assistant(HWND owner) {
    if(g_chat && IsWindow(g_chat)) { ShowWindow(g_chat,SW_SHOW); SetForegroundWindow(g_chat); return; }
    const wchar_t cls[]=L"WizkyNemotronAssistant";
    WNDCLASSW wc{}; wc.lpfnWndProc=chat_proc; wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpszClassName=cls; wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32513));
    wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    RegisterClassW(&wc);
    g_chat=CreateWindowExW(0,cls,L"Wizky — AI Assistant (Nemotron)",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,740,570,
        owner,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(g_chat) { ShowWindow(g_chat,SW_SHOW); UpdateWindow(g_chat); }
}
