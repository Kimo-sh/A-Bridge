#include "abridge/adb_guest_runtime.h"
#include "abridge/android_emulator_discovery.h"
#include "abridge/android_emulator_launcher.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
namespace abridge { namespace {
RuntimeResult fail(const std::string& c,const std::string& m){return {false,c,m};}
#ifdef _WIN32
std::wstring wide(const std::string& s){
 if(s.empty())return {};
 int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),static_cast<int>(s.size()),nullptr,0);
 if(n<=0)return {}; std::wstring o(static_cast<std::size_t>(n),L'\0');
 if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),static_cast<int>(s.size()),o.data(),n)!=n)return {};
 return o;
}
std::wstring quote(const std::wstring& s){
 std::wstring o=L"\"";std::size_t slash=0;
 for(wchar_t c:s){if(c==L'\\'){++slash;continue;}if(c==L'\"'){o.append(slash*2+1,L'\\');o.push_back(c);slash=0;continue;}o.append(slash,L'\\');slash=0;o.push_back(c);}
 o.append(slash*2,L'\\');o.push_back(L'\"');return o;
}
struct Proc{bool launched=false;DWORD code=ERROR_GEN_FAILURE;std::string out,err;};
Proc execute(const std::filesystem::path& exe,const std::vector<std::string>& args,DWORD timeout){
 Proc r;SECURITY_ATTRIBUTES sa{sizeof(SECURITY_ATTRIBUTES),nullptr,TRUE};HANDLE rd=nullptr,wr=nullptr;
 if(!CreatePipe(&rd,&wr,&sa,0)){r.err="Could not create ADB output pipe.";return r;}SetHandleInformation(rd,HANDLE_FLAG_INHERIT,0);
 std::wstring cmd=quote(exe.wstring());
 for(const auto& a:args){auto w=wide(a);if(w.empty()&&!a.empty()){CloseHandle(rd);CloseHandle(wr);r.err="Invalid UTF-8 argument.";return r;}cmd.push_back(L' ');cmd+=quote(w);}
 std::vector<wchar_t> buf(cmd.begin(),cmd.end());buf.push_back(L'\0');
 STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;si.hStdOutput=wr;si.hStdError=wr;si.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
 PROCESS_INFORMATION pi{};BOOL ok=CreateProcessW(exe.c_str(),buf.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,exe.parent_path().c_str(),&si,&pi);CloseHandle(wr);
 if(!ok){CloseHandle(rd);r.err="Could not start ADB (Win32 error "+std::to_string(GetLastError())+").";return r;}
 r.launched=true;ULONGLONG deadline=GetTickCount64()+timeout;bool done=false;
 bool process_done=false;
 while(!done){DWORD avail=0;BOOL pipe_ok=PeekNamedPipe(rd,nullptr,0,nullptr,&avail,nullptr);
  if(pipe_ok&&avail){char b[4096];DWORD got=0;if(ReadFile(rd,b,static_cast<DWORD>(std::min<std::size_t>(sizeof(b),avail)),&got,nullptr)&&got){const auto room=r.out.size()<1024*1024?1024*1024-r.out.size():0;const auto keep=std::min<std::size_t>(got,room);if(keep)r.out.append(b,keep);}}
  DWORD w=WaitForSingleObject(pi.hProcess,50);if(w==WAIT_OBJECT_0)process_done=true;else if(w==WAIT_FAILED||(!process_done&&GetTickCount64()>=deadline)){TerminateProcess(pi.hProcess,ERROR_TIMEOUT);WaitForSingleObject(pi.hProcess,3000);r.err="ADB command timed out.";process_done=true;}
  if(process_done){DWORD remaining=0;if(!PeekNamedPipe(rd,nullptr,0,nullptr,&remaining,nullptr)||remaining==0)done=true;}
 }
 GetExitCodeProcess(pi.hProcess,&r.code);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);CloseHandle(rd);return r;
}
bool adb_path(std::filesystem::path& p,std::string& why){auto d=discover_android_emulator();if(!d.adb_found){why=d.detail;return false;}p=d.adb_executable;return true;}
bool one_emulator(const std::string& listing,std::string& serial,std::string& why){
 unsigned n=0;std::size_t pos=0;while(pos<=listing.size()){auto end=listing.find_first_of("\r\n",pos);auto line=listing.substr(pos,end==std::string::npos?end:end-pos);if(line.rfind("emulator-",0)==0){auto tab=line.find('\t');if(tab!=std::string::npos&&line.substr(tab+1)=="device"){serial=line.substr(0,tab);++n;}}if(end==std::string::npos)break;pos=end+1;}
 if(n==1)return true;why=n==0?"No online Android emulator is connected through ADB.":"Multiple online emulators are connected; leave only the intended guest connected.";return false;
}
bool package_ok(const std::string& p){
 if(p.empty()||p.size()>255)return false;bool start=true;
 for(unsigned char c:p){if(c=='.'){if(start)return false;start=true;}
  else if(start){if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='_'))return false;start=false;}
  else if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'))return false;}
 return !start;
}
RuntimeResult checked(const Proc& p,const std::string& what){if(!p.launched)return fail("adb_launch_failed",p.err);if(p.code!=0)return fail("adb_command_failed",what+" failed: "+p.out);return {true,"ok",what+" completed inside the Android guest."};}
#endif
} // namespace
AdbGuestRuntimeBackend::AdbGuestRuntimeBackend(std::string name):avd_name_(std::move(name)){}
GuestRuntimeInfo AdbGuestRuntimeBackend::query() const{
#ifdef _WIN32
 std::filesystem::path adb;std::string why,serial;if(!adb_path(adb,why))return {"android-emulator-adb","Windows x64",GuestRuntimeState::unavailable,false,false,why};
 auto d=execute(adb,{"devices"},10000);if(!d.launched||d.code!=0||!one_emulator(d.out,serial,why))return {"android-emulator-adb","Windows x64",GuestRuntimeState::stopped,true,false,d.launched?why:d.err};
 return {"android-emulator-adb","Windows x64",GuestRuntimeState::running,true,true,"One Android emulator is online: "+serial};
#else
 return {"android-emulator-adb","unsupported",GuestRuntimeState::unavailable,false,false,"ADB runtime control is Windows x64 only."};
#endif
}
RuntimeResult AdbGuestRuntimeBackend::start(){
#ifdef _WIN32
 if(avd_name_.empty())return fail("invalid_argument","An exact AVD name is required.");
 auto r=start_android_emulator(avd_name_);if(!r.boot_completed)return fail("emulator_start_failed",r.detail);return {true,"ok","Android guest booted; ADB serial "+r.serial};
#else
 return fail("unsupported_platform","ADB runtime control is Windows x64 only.");
#endif
}
RuntimeResult AdbGuestRuntimeBackend::stop(){
#ifdef _WIN32
 std::filesystem::path adb;std::string why,serial;if(!adb_path(adb,why))return fail("sdk_unavailable",why);
 auto d=execute(adb,{"devices"},10000);if(!d.launched||d.code!=0)return fail("adb_failed",d.err.empty()?d.out:d.err);
 if(!one_emulator(d.out,serial,why))return fail("guest_selection_failed",why);
 return checked(execute(adb,{"-s",serial,"emu","kill"},15000),"Stopping Android emulator");
#else
 return fail("unsupported_platform","ADB runtime control is Windows x64 only.");
#endif
}
RuntimeResult AdbGuestRuntimeBackend::install_apk(const std::string& apk){
#ifdef _WIN32
 if(apk.empty())return fail("invalid_argument","APK path must not be empty.");
 std::error_code ec;auto path=std::filesystem::absolute(apk,ec);if(ec||!std::filesystem::is_regular_file(path,ec)||ec)return fail("invalid_apk_path","APK path must be an existing regular file.");
 std::filesystem::path adb;std::string why,serial;if(!adb_path(adb,why))return fail("sdk_unavailable",why);
 auto d=execute(adb,{"devices"},10000);if(!d.launched||d.code!=0)return fail("adb_failed",d.err.empty()?d.out:d.err);
 if(!one_emulator(d.out,serial,why))return fail("guest_selection_failed",why);
 return checked(execute(adb,{"-s",serial,"install","-r",path.string()},180000),"APK installation");
#else
 (void)apk;return fail("unsupported_platform","ADB runtime control is Windows x64 only.");
#endif
}
RuntimeResult AdbGuestRuntimeBackend::launch_app(const std::string& pkg){
#ifdef _WIN32
 if(!package_ok(pkg))return fail("invalid_package","Invalid Android package identifier.");
 std::filesystem::path adb;std::string why,serial;if(!adb_path(adb,why))return fail("sdk_unavailable",why);
 auto d=execute(adb,{"devices"},10000);if(!d.launched||d.code!=0)return fail("adb_failed",d.err.empty()?d.out:d.err);
 if(!one_emulator(d.out,serial,why))return fail("guest_selection_failed",why);
 return checked(execute(adb,{"-s",serial,"shell","monkey","-p",pkg,"1"},30000),"Application launch");
#else
 (void)pkg;return fail("unsupported_platform","ADB runtime control is Windows x64 only.");
#endif
}

RuntimeResult AdbGuestRuntimeBackend::list_apps() const {
#ifdef _WIN32
 std::filesystem::path adb; std::string why,serial;
 if(!adb_path(adb,why)) return fail("sdk_unavailable",why);
 auto d=execute(adb,{"devices"},10000);
 if(!d.launched||d.code!=0) return fail("adb_failed",d.err.empty()?d.out:d.err);
 if(!one_emulator(d.out,serial,why)) return fail("guest_selection_failed",why);
 const auto result=execute(adb,{"-s",serial,"shell","pm","list","packages","-3"},30000);
 if(!result.launched) return fail("adb_launch_failed",result.err);
 if(result.code!=0) return fail("adb_command_failed","Package listing failed: "+result.out);
 return {true,"ok",result.out.empty()?"No third-party applications were reported.":result.out};
#else
 return fail("unsupported_platform","ADB runtime control is Windows x64 only.");
#endif
}

RuntimeResult AdbGuestRuntimeBackend::app_info(const std::string& pkg) const {
#ifdef _WIN32
 if(!package_ok(pkg)) return fail("invalid_package","Invalid Android package identifier.");
 std::filesystem::path adb; std::string why,serial;
 if(!adb_path(adb,why)) return fail("sdk_unavailable",why);
 auto d=execute(adb,{"devices"},10000);
 if(!d.launched||d.code!=0) return fail("adb_failed",d.err.empty()?d.out:d.err);
 if(!one_emulator(d.out,serial,why)) return fail("guest_selection_failed",why);
 const auto result=execute(adb,{"-s",serial,"shell","dumpsys","package",pkg},30000);
 if(!result.launched) return fail("adb_launch_failed",result.err);
 if(result.code!=0) return fail("adb_command_failed","Package inspection failed: "+result.out);
 if(result.out.find("Unable to find package")!=std::string::npos)
  return fail("package_not_found","The requested package is not installed in this Android guest.");
 return {true,"ok",result.out.empty()?"Android returned no package details.":result.out};
#else
 (void)pkg; return fail("unsupported_platform","ADB runtime control is Windows x64 only.");
#endif
}

} // namespace abridge
