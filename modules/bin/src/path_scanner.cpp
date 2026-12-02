#include "path_scanner.hpp"
#include "host_util.hpp"

#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <unistd.h>
#include <unordered_set>

namespace fs = std::filesystem;

namespace Lawnch::Modules::Bin {

namespace {

bool is_executable_file(const fs::path &p) {
  std::error_code ec;
  if (!fs::is_regular_file(p, ec))
    return false;
  return ::access(p.c_str(), X_OK) == 0;
}

} // namespace

void PathIndex::ensure_indexed(const LawnchHostApi *host) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!indexed_) {
    rebuild_locked(host);
    indexed_ = true;
  }
}

void PathIndex::clear() {
  std::lock_guard<std::mutex> lock(mutex_);
  entries_.clear();
  indexed_ = false;
}

std::vector<BinEntry> PathIndex::snapshot() {
  std::lock_guard<std::mutex> lock(mutex_);
  return entries_;
}

void PathIndex::rebuild_locked(const LawnchHostApi *host) {
  entries_.clear();

  const char *path_env = std::getenv("PATH");
  if (!path_env || !*path_env) {
    Common::log_msg(host, "BinModule", LAWNCH_MOD_LOG_WARNING,
                    "PATH environment variable is empty");
    return;
  }

  std::unordered_set<std::string> seen_names;
  std::stringstream ss(path_env);
  std::string dir;

  while (std::getline(ss, dir, ':')) {
    if (dir.empty())
      continue;
    std::error_code ec;
    if (!fs::exists(dir, ec) || !fs::is_directory(dir, ec))
      continue;

    for (fs::directory_iterator it(
             dir, fs::directory_options::skip_permission_denied, ec);
         !ec && it != fs::directory_iterator(); it.increment(ec)) {
      const fs::path &p = it->path();
      if (!is_executable_file(p))
        continue;

      std::string name = p.filename().string();
      if (!seen_names.insert(name).second)
        continue;

      BinEntry entry;
      entry.name_lower = Common::to_lower(host, name);
      entry.name = std::move(name);
      entry.full_path = p.string();
      entries_.push_back(std::move(entry));
    }
  }

  Common::log_msg(host, "BinModule", LAWNCH_MOD_LOG_DEBUG,
                  "Indexed " + std::to_string(entries_.size()) +
                      " executables from PATH");
}

} // namespace Lawnch::Modules::Bin
