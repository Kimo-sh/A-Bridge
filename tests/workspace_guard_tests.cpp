#ifdef NDEBUG
#undef NDEBUG
#endif
#include "abridge/workspace_guard.h"
#include <cassert>
#include <filesystem>
#include <string>
namespace fs=std::filesystem;
int main() {
    const auto base=fs::temp_directory_path()/"wizky_workspace_guard_test";
    const auto root=base/"workspace"; fs::remove_all(base); fs::create_directories(root/"src");
    wizky::agent::WorkspaceGuard guard; std::string error,content; fs::path resolved;
    assert(!guard.read_text("missing.txt",content,error));
    assert(guard.set_root(root,error));
    assert(guard.resolve("src",resolved,error));
    assert(!guard.resolve("../outside.txt",resolved,error));
    assert(!guard.resolve(root/"src",resolved,error));
    assert(!guard.resolve("C:/Windows/win.ini",resolved,error));
    assert(guard.write_text("src/sample.cpp","int main() {}\n",false,error));
    assert(guard.read_text("src/sample.cpp",content,error) && content=="int main() {}\n");
    assert(!guard.write_text("src/sample.cpp","changed",false,error));
    assert(guard.write_text("src/sample.cpp","changed",true,error));
    assert(guard.read_text("src/sample.cpp",content,error) && content=="changed");
    const auto listed=guard.list_files("src",error);
    assert(error.empty() && listed.size()==1 && listed.front()==fs::path("src/sample.cpp"));
    assert(!guard.read_text("src/sample.cpp",content,error,2));
    fs::remove_all(base); return 0;
}
