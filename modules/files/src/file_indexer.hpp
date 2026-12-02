#pragma once

#include <lawnch/lawnch_module_api.h>

#include <atomic>
#include <filesystem>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace Lawnch::Modules::Files {

struct FileEntry {
  std::string abs_path;
  std::string name;
  std::string name_lower;
  std::string icon;
  bool is_dir = false;
  bool is_image = false;
};

class FileIndexer {
public:
  ~FileIndexer();

  std::vector<FileEntry> search(const LawnchHostApi *host,
                                const std::filesystem::path &root,
                                int max_depth,
                                const std::string &query_lower);
  void stop_all();

private:
  struct DirIndex {
    std::vector<FileEntry> files;
    std::shared_mutex mutex;
    std::atomic<bool> stop{false};
    std::thread worker;
  };

  DirIndex *get_or_start(const LawnchHostApi *host,
                         const std::filesystem::path &root, int max_depth);
  static void scan_worker(DirIndex *index, std::filesystem::path root,
                          int max_depth);

  std::mutex map_mutex_;
  std::unordered_map<std::string, std::unique_ptr<DirIndex>> indexes_;
};

} // namespace Lawnch::Modules::Files
