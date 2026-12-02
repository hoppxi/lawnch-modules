#pragma once

#include <lawnch/lawnch_module_api.h>

#include <string>
#include <vector>

namespace Lawnch::Modules::Wallpapers {

struct WallpaperItem {
  std::string name;
  std::string name_lower;
  std::string parent_dir;
  std::string abs_path;
};

std::vector<WallpaperItem> find_wallpapers(const std::string &dir,
                                           const std::string &filter_lower,
                                           const LawnchHostApi *host);

} // namespace Lawnch::Modules::Wallpapers
