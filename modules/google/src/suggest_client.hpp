#pragma once

#include <lawnch/lawnch_module_api.h>

#include <deque>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace Lawnch::Modules::Google {

class SuggestClient {
public:
  static std::string url_encode(const std::string &value);

  std::vector<std::string> fetch_suggestions(const std::string &query,
                                             const LawnchHostApi *host);
  void clear();

private:
  std::mutex mutex_;
  std::unordered_map<std::string, std::vector<std::string>> cache_;
  std::deque<std::string> order_;
  static constexpr size_t kMaxCacheEntries = 128;
};

} // namespace Lawnch::Modules::Google
