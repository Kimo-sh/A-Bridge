#pragma once
#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>
namespace wizky::agent {
class WorkspaceGuard {
public:
    bool set_root(const std::filesystem::path& root, std::string& error);
    bool ready() const noexcept { return !root_.empty(); }
    const std::filesystem::path& root() const noexcept { return root_; }
    bool resolve(const std::filesystem::path& relative, std::filesystem::path& resolved, std::string& error) const;
    bool read_text(const std::filesystem::path& relative, std::string& contents, std::string& error, std::size_t max_bytes = 1024 * 1024) const;
    bool write_text(const std::filesystem::path& relative, const std::string& contents, bool allow_overwrite, std::string& error, std::size_t max_bytes = 1024 * 1024) const;
    std::vector<std::filesystem::path> list_files(const std::filesystem::path& relative_directory, std::string& error, std::size_t max_entries = 500) const;
private:
    std::filesystem::path root_;
};
} // namespace wizky::agent
