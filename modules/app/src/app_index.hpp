#pragma once

#include "desktop_entry.hpp"

#include <lawnch/lawnch_module_api.h>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace Lawnch::Modules::App {

class AppIndex {
public:
  void ensure_built(const LawnchHostApi *host);
  void clear();

  std::vector<DesktopEntry> snapshot();
  std::optional<DesktopEntry> find_by_id(const std::string &desktop_id);

private:
  void rebuild_locked(const LawnchHostApi *host);

  std::mutex mutex_;
  bool built_ = false;
  std::vector<DesktopEntry> entries_;
  std::unordered_map<std::string, size_t> by_id_;
};

} // namespace Lawnch::Modules::App
