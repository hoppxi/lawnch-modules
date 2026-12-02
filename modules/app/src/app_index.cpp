#include "app_index.hpp"
#include "host_util.hpp"

#include <algorithm>
#include <filesystem>
#include <unordered_set>

#ifdef HAS_TBB
#include <execution>
#endif

namespace fs = std::filesystem;

namespace Lawnch::Modules::App {

namespace {

std::vector<fs::path> collect_app_dirs(const LawnchHostApi *host) {
  std::vector<fs::path> out;
  if (!host || !host->fs_api || !host->fs_api->get_data_dirs)
    return out;

  int count = 0;
  char **dirs = host->fs_api->get_data_dirs(&count);
  if (!dirs)
    return out;

  for (int i = 0; i < count; ++i) {
    if (dirs[i]) {
      out.emplace_back(fs::path(dirs[i]) / "applications");
    }
  }

  if (host->fs_api->free_str_array) {
    host->fs_api->free_str_array(dirs, count);
  }
  return out;
}

std::string compute_desktop_id(const fs::path &base_dir, const fs::path &file) {
  std::error_code ec;
  fs::path rel = fs::relative(file, base_dir, ec);
  std::string id = ec ? file.filename().string() : rel.generic_string();
  std::replace(id.begin(), id.end(), '/', '-');
  return id;
}

} // namespace

void AppIndex::ensure_built(const LawnchHostApi *host) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!built_) {
    rebuild_locked(host);
    built_ = true;
  }
}

void AppIndex::clear() {
  std::lock_guard<std::mutex> lock(mutex_);
  entries_.clear();
  by_id_.clear();
  built_ = false;
}

std::vector<DesktopEntry> AppIndex::snapshot() {
  std::lock_guard<std::mutex> lock(mutex_);
  return entries_;
}

std::optional<DesktopEntry>
AppIndex::find_by_id(const std::string &desktop_id) {
  std::lock_guard<std::mutex> lock(mutex_);
  auto it = by_id_.find(desktop_id);
  if (it == by_id_.end())
    return std::nullopt;
  return entries_[it->second];
}

void AppIndex::rebuild_locked(const LawnchHostApi *host) {
  Common::log_msg(host, "AppModule", LAWNCH_MOD_LOG_DEBUG,
                  "Building application index...");

  std::vector<fs::path> dirs = collect_app_dirs(host);
  struct ParsedFile {
    std::string id;
    DesktopEntry entry;
    bool valid = false;
  };
  std::vector<std::vector<ParsedFile>> per_dir(dirs.size());

  auto scan_one = [&](size_t idx) {
    const fs::path &dir = dirs[idx];
    std::error_code ec;
    if (!fs::exists(dir, ec) || !fs::is_directory(dir, ec))
      return;

    for (fs::recursive_directory_iterator it(
             dir, fs::directory_options::skip_permission_denied, ec);
         !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
      if (!it->is_regular_file(ec) || it->path().extension() != ".desktop")
        continue;

      std::string desktop_id = compute_desktop_id(dir, it->path());
      DesktopEntry entry;
      if (parse_desktop_entry(it->path(), desktop_id, host, entry)) {
        per_dir[idx].push_back(
            ParsedFile{std::move(desktop_id), std::move(entry), true});
      } else {
        // Reserve shadowed/hidden desktop IDs in higher-priority XDG dirs.
        per_dir[idx].push_back(
            ParsedFile{std::move(desktop_id), DesktopEntry{}, false});
      }
    }
  };

#ifdef HAS_TBB
  std::vector<size_t> indices(dirs.size());
  for (size_t i = 0; i < dirs.size(); ++i)
    indices[i] = i;
  std::for_each(std::execution::par, indices.begin(), indices.end(), scan_one);
#else
  for (size_t i = 0; i < dirs.size(); ++i)
    scan_one(i);
#endif

  entries_.clear();
  by_id_.clear();
  std::unordered_set<std::string> seen_ids;

  for (auto &bucket : per_dir) {
    for (auto &item : bucket) {
      if (!seen_ids.insert(item.id).second)
        continue;
      if (!item.valid || item.entry.no_display)
        continue;

      by_id_[item.id] = entries_.size();
      entries_.push_back(std::move(item.entry));
    }
  }

  Common::log_msg(host, "AppModule", LAWNCH_MOD_LOG_DEBUG,
                  "Indexed " + std::to_string(entries_.size()) +
                      " applications");
}

} // namespace Lawnch::Modules::App
