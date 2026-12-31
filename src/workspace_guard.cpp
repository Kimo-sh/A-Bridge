#include "abridge/workspace_guard.h"
#include <atomic>
#include <algorithm>
#include <fstream>
#include <system_error>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
namespace wizky::agent {
namespace fs = std::filesystem;
namespace {
bool equal_component(const fs::path& a, const fs::path& b) {
#ifdef _WIN32
    return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_EQUAL;
#else
    return a == b;
#endif
}
bool contained_by(const fs::path& root, const fs::path& candidate) {
    auto r=root.begin(), c=candidate.begin();
    for(; r!=root.end(); ++r,++c) if(c==candidate.end() || !equal_component(*r,*c)) return false;
    return true;
}
bool has_symlink_component(const fs::path& root, const fs::path& candidate, std::string& error) {
    fs::path current=root;
    auto r=root.begin(), c=candidate.begin();
    for(; r!=root.end() && c!=candidate.end(); ++r,++c) {}
    for(; c!=candidate.end(); ++c) {
        current /= *c;
        std::error_code ec;
        const auto st=fs::symlink_status(current,ec);
        if(ec==std::errc::no_such_file_or_directory) continue;
        if(ec) { error="Cannot inspect workspace path."; return true; }
        if(fs::is_symlink(st)) { error="Symbolic links are not allowed in agent workspace paths."; return true; }
#ifdef _WIN32
        const DWORD attributes=GetFileAttributesW(current.c_str());
        if(attributes!=INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
            error="Reparse points, junctions, and symbolic links are not allowed in agent workspace paths.";
            return true;
        }
#endif
    }
    return false;
}
}
bool WorkspaceGuard::set_root(const fs::path& root, std::string& error) {
    root_.clear();
    error.clear(); std::error_code ec;
    const auto canonical=fs::canonical(root,ec);
    if(ec || !fs::is_directory(canonical,ec) || ec) { error="Choose an existing workspace directory."; return false; }
#ifdef _WIN32
    if(canonical.native().rfind(L"\\\\",0)==0 || GetDriveTypeW(canonical.root_path().c_str())==DRIVE_REMOTE) {
        error="Network and UNC workspaces are not allowed.";
        return false;
    }
#endif
    root_=canonical; return true;
}
bool WorkspaceGuard::resolve(const fs::path& relative, fs::path& resolved, std::string& error) const {
    error.clear();
    if(root_.empty()) { error="No workspace selected."; return false; }
    if(relative.empty() || relative.is_absolute() || relative.has_root_name() || relative.has_root_directory()) {
        error="Only non-empty relative paths are allowed."; return false;
    }
    for(const auto& part:relative) {
        const auto value=part.native();
        if(value==fs::path(".").native() || value==fs::path("..").native() ||
           value.find(static_cast<fs::path::value_type>(':'))!=fs::path::string_type::npos) {
            error="Path traversal and drive-qualified paths are not allowed."; return false;
        }
    }
    const auto requested = root_ / relative;
    if(has_symlink_component(root_,requested,error)) return false;
    std::error_code ec;
    const auto candidate=fs::weakly_canonical(requested,ec);
    if(ec || !contained_by(root_,candidate)) { error="Resolved path is outside the selected workspace."; return false; }
    resolved=candidate; return true;
}
bool WorkspaceGuard::read_text(const fs::path& relative,std::string& contents,std::string& error,std::size_t max_bytes) const {
    fs::path path; if(!resolve(relative,path,error)) return false;
    std::error_code ec;
    if(!fs::is_regular_file(path,ec) || ec) { error="Requested workspace item is not a regular file."; return false; }
    const auto size=fs::file_size(path,ec);
    if(ec || size>max_bytes) { error="File is too large or its size could not be read."; return false; }
    std::ifstream input(path,std::ios::binary);
    if(!input) { error="Cannot open workspace file."; return false; }
    contents.assign(std::istreambuf_iterator<char>(input),{});
    if(input.bad() || contents.size()>max_bytes) { contents.clear(); error="File read failed or exceeded the configured size limit."; return false; }
    error.clear(); return true;
}
bool WorkspaceGuard::write_text(const fs::path& relative,const std::string& contents,bool allow_overwrite,std::string& error,std::size_t max_bytes) const {
    if(contents.size()>max_bytes) { error="Proposed file exceeds the configured size limit."; return false; }
    fs::path target; if(!resolve(relative,target,error)) return false;
    std::error_code ec;
    if(!fs::is_directory(target.parent_path(),ec) || ec) { error="Parent directory must already exist inside the workspace."; return false; }
    const bool exists=fs::exists(target,ec);
    if(ec || (exists && !allow_overwrite)) {
        error=exists?"File already exists; explicit overwrite approval is required.":"Cannot inspect destination file."; return false;
    }
    if(exists && !fs::is_regular_file(target,ec)) { error="Only regular files may be replaced."; return false; }
    static std::atomic<unsigned long> sequence{0};
#ifdef _WIN32
    fs::path temporary;
    HANDLE file = INVALID_HANDLE_VALUE;
    for (int attempt=0; attempt<16 && file==INVALID_HANDLE_VALUE; ++attempt) {
        temporary=target;
        temporary += ".wizky-tmp-"+std::to_string(GetCurrentProcessId())+"-"+
                     std::to_string(sequence.fetch_add(1));
        file=CreateFileW(temporary.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,
                         FILE_ATTRIBUTE_TEMPORARY,nullptr);
        if(file==INVALID_HANDLE_VALUE && GetLastError()!=ERROR_FILE_EXISTS &&
           GetLastError()!=ERROR_ALREADY_EXISTS) break;
    }
    if(file==INVALID_HANDLE_VALUE) { error="Cannot safely create a unique temporary workspace file."; return false; }
    std::size_t offset=0;
    bool write_ok=true;
    while(offset<contents.size()) {
        const DWORD chunk=static_cast<DWORD>((std::min)(contents.size()-offset,
                                      static_cast<std::size_t>(0x7ffff000)));
        DWORD written=0;
        if(!WriteFile(file,contents.data()+offset,chunk,&written,nullptr) || written!=chunk) {
            write_ok=false; break;
        }
        offset+=written;
    }
    if(write_ok && !FlushFileBuffers(file)) write_ok=false;
    CloseHandle(file);
    if(!write_ok) {
        fs::remove(temporary,ec);
        error="Could not write the complete temporary workspace file.";
        return false;
    }
    const DWORD flags=MOVEFILE_WRITE_THROUGH|(allow_overwrite?MOVEFILE_REPLACE_EXISTING:0);
    if(!MoveFileExW(temporary.c_str(),target.c_str(),flags)) {
        fs::remove(temporary,ec); error="Could not atomically publish the workspace file."; return false;
    }
#else
    error="Workspace file writes are currently supported only on Windows.";
    return false;
#endif
    error.clear(); return true;
}
std::vector<fs::path> WorkspaceGuard::list_files(const fs::path& relative_directory,std::string& error,std::size_t max_entries) const {
    std::vector<fs::path> files; fs::path directory;
    if(!resolve(relative_directory,directory,error)) return files;
    std::error_code ec;
    if(!fs::is_directory(directory,ec) || ec) { error="Requested workspace path is not a directory."; return files; }
    for(fs::directory_iterator it(directory,ec),end; !ec && it!=end; it.increment(ec)) {
        const auto st=it->symlink_status(ec); if(ec) break;
        if(fs::is_symlink(st)) continue;
        if(fs::is_regular_file(st)) {
            if(files.size()>=max_entries) { error="Directory listing reached its entry limit."; return {}; }
            files.push_back(it->path().lexically_relative(root_));
        }
    }
    if(ec) { error="Directory listing failed."; return {}; }
    error.clear(); return files;
}
} // namespace wizky::agent
