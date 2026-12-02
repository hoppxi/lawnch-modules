#pragma once

#include <lawnch/lawnch_module_api.h>

#include <string>
#include <vector>

namespace Lawnch::Modules::Clipboard {

struct ClipEntry {
  std::string id;
  std::string preview;
};

bool list_cliphist(const LawnchHostApi *host, std::vector<ClipEntry> &out,
                   std::string &out_error);

} // namespace Lawnch::Modules::Clipboard
