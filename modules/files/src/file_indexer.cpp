#include "file_indexer.hpp"
#include "host_util.hpp"
#include "icon_map.hpp"

#include <chrono>
#include <utility>

namespace fs = std::filesystem;

namespace Lawnch::Modules::Files {

namespace {

bool is_hidden(const fs::path &p) {
  std::string name = p.filename().string();
  return !name.empty() && name[0] == '.';
}

} // namespace

FileIndexer::~FileIndexer() { stop_all(); }

void FileIndexer::stop_all() {
  std::unordered_map<std::string, std::unique_ptr<DirIndex>> to_stop;
  {
    std::lock_guard<std::mutex> lock(map_mutex_);
    to_stop = std::move(indexes_);
  }
  for (auto &[path, idx] : to_stop) {
    if (idx) {
      idx->stop.store(true);
      if (idx->worker.joinable()) {
        idx->worker.join();
      }
    }
  }
}

void FileIndexer::scan_worker(DirIndex *index, fs::path root, int max_depth) {
  std::vector<std::pair<fs::path, int>> stack;
  stack.emplace_back(std::move(root), 0);

  const auto slice = std::chrono::milliseconds(6);

  while (!stack.empty() && !index->stop.load()) {
    auto slice_start = std::chrono::steady_clock::now();

    while (!stack.empty() && !index->stop.load()) {
      auto [dir, depth] = std::move(stack.back());
      stack.pop_back();

      std::error_code ec;
      if (depth > max_depth || !fs::exists(dir, ec))
        continue;

      for (fs::directory_iterator it(
               dir, fs::directory_options::skip_permission_denied, ec);
           !ec && it != fs::directory_iterator() && !index->stop.load();
           it.increment(ec)) {
        const fs::path &p = it->path();
        if (is_hidden(p))
          continue;

        bool is_dir = it->is_directory(ec);
        if (ec) {
          ec.clear();
          continue;
        }

        FileEntry fe;
        fe.abs_path = p.string();
        fe.name = p.filename().string();
        fe.name_lower = Common::to_lower_ascii(fe.name);
        fe.is_dir = is_dir;
        fe.icon = Common::icon_for_path(p, is_dir);
        fe.is_image = !is_dir && Common::is_image_extension(p);

        {
          std::unique_lock<std::shared_mutex> lock(index->mutex);
          index->files.emplace_back(std::move(fe));
        }

        if (is_dir && depth < max_depth) {
          stack.emplace_back(p, depth + 1);
        }
      }

      if (std::chrono::steady_clock::now() - slice_start > slice)
        break;
    }

    if (!stack.empty() && !index->stop.load()) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  }
}

FileIndexer::DirIndex *FileIndexer::get_or_start(const LawnchHostApi *host,
                                                 const fs::path &root,
                                                 int max_depth) {
  std::string key = root.lexically_normal().string();
  std::lock_guard<std::mutex> lock(map_mutex_);
  auto it = indexes_.find(key);
  if (it != indexes_.end()) {
    return it->second.get();
  }

  auto idx = std::make_unique<DirIndex>();
  DirIndex *raw = idx.get();
  raw->worker = std::thread(scan_worker, raw, root, max_depth);
  indexes_.emplace(std::move(key), std::move(idx));
  Common::log_msg(host, "FilesModule", LAWNCH_MOD_LOG_DEBUG,
                  "Started indexing root: " + root.string());
  return raw;
}

std::vector<FileEntry> FileIndexer::search(const LawnchHostApi *host,
                                           const fs::path &root, int max_depth,
                                           const std::string &query_lower) {
  DirIndex *idx = get_or_start(host, root, max_depth);
  std::vector<FileEntry> out;

  std::shared_lock<std::shared_mutex> lock(idx->mutex);
  for (const auto &f : idx->files) {
    if (!query_lower.empty() &&
        f.name_lower.find(query_lower) == std::string::npos) {
      continue;
    }
    out.push_back(f);
    if (query_lower.empty() && out.size() >= 100) {
      break;
    }
  }
  return out;
}

} // namespace Lawnch::Modules::Files
