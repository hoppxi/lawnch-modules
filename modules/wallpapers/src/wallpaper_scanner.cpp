#include "wallpaper_scanner.hpp"
#include "host_util.hpp"
#include "icon_map.hpp"

#include <filesystem>

namespace fs = std::filesystem;

namespace Lawnch::Modules::Wallpapers {

std::vector<WallpaperItem> find_wallpapers(const std::string &dir,
                                           const std::string &filter_lower,
                                           const LawnchHostApi *host) {
  std::vector<WallpaperItem> out;
  std::error_code ec;
  if (!fs::exists(dir, ec) || !fs::is_directory(dir, ec)) {
    Common::log_msg(host, "WallpapersModule", LAWNCH_MOD_LOG_WARNING,
                    "Wallpaper directory not found: " + dir);
    return out;
  }

  for (fs::recursive_directory_iterator it(
           dir, fs::directory_options::skip_permission_denied, ec);
       !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
    if (!it->is_regular_file(ec))
      continue;

    const fs::path &p = it->path();
    if (!Common::is_image_extension(p))
      continue;

    std::string fname = p.filename().string();
    std::string fname_lower = Common::to_lower(host, fname);
    if (!filter_lower.empty() &&
        fname_lower.find(filter_lower) == std::string::npos) {
      continue;
    }

    WallpaperItem item;
    item.name = std::move(fname);
    item.name_lower = std::move(fname_lower);
    item.parent_dir = p.parent_path().string();
    item.abs_path = p.string();
    out.push_back(std::move(item));
  }

  return out;
}

} // namespace Lawnch::Modules::Wallpapers
