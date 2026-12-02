#pragma once

#include <lawnch/lawnch_module_api.h>

#include <mutex>
#include <string>
#include <vector>

namespace Lawnch::Modules::Bin {

struct BinEntry {
  std::string name;
  std::string name_lower;
  std::string full_path;
};

class PathIndex {
public:
  void ensure_indexed(const LawnchHostApi *host);
  void clear();

  std::vector<BinEntry> snapshot();

private:
  void rebuild_locked(const LawnchHostApi *host);

  std::mutex mutex_;
  bool indexed_ = false;
  std::vector<BinEntry> entries_;
};

} // namespace Lawnch::Modules::Bin
