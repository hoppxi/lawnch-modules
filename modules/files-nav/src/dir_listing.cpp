#include "dir_listing.hpp"
#include "host_util.hpp"
#include "icon_map.hpp"

#include <algorithm>

namespace fs = std::filesystem;

namespace Lawnch::Modules::FilesNav {

namespace {

bool is_hidden(const fs::path &p) {
  std::string name = p.filename().string();
  return !name.empty() && name[0] == '.';
}

struct DirEntryItem {
  fs::path path;
  std::string name;
  std::string name_lower;
  bool is_dir = false;
};

} // namespace

std::vector<Lawnch::Mod::Result> list_directory(const fs::path &dir,
                                                const std::string &filter,
                                                const LawnchHostApi *host) {
  std::vector<Lawnch::Mod::Result> results;
  std::error_code ec;
  if (!fs::exists(dir, ec) || !fs::is_directory(dir, ec)) {
    return results;
  }

  std::string filter_lower = Common::to_lower(host, filter);
  std::vector<DirEntryItem> entries;

  for (fs::directory_iterator it(
           dir, fs::directory_options::skip_permission_denied, ec);
       !ec && it != fs::directory_iterator(); it.increment(ec)) {
    const fs::path &p = it->path();
    if (is_hidden(p))
      continue;

    bool is_dir = it->is_directory(ec);
    if (ec) {
      ec.clear();
      continue;
    }

    DirEntryItem item;
    item.name = p.filename().string();
    item.name_lower = Common::to_lower(host, item.name);
    if (!filter_lower.empty() &&
        item.name_lower.find(filter_lower) == std::string::npos) {
      continue;
    }
    item.path = p;
    item.is_dir = is_dir;
    entries.push_back(std::move(item));
  }

  std::sort(entries.begin(), entries.end(),
            [](const DirEntryItem &a, const DirEntryItem &b) {
              if (a.is_dir != b.is_dir)
                return a.is_dir > b.is_dir;
              return a.name_lower < b.name_lower;
            });

  results.reserve(entries.size());
  for (const auto &entry : entries) {
    std::string abs_path = entry.path.string();

    Lawnch::Mod::Result r;
    r.item_id = "nav:" + abs_path;
    r.name = entry.name;
    r.comment = abs_path;
    r.icon = Common::icon_for_path(entry.path, entry.is_dir);
    r.category = entry.is_dir ? "directory" : "file";
    r.track_history = false;
    r.action = Lawnch::Mod::Action::exec({"xdg-open", abs_path});

    if (entry.is_dir) {
      r.submenu = Lawnch::Mod::SubmenuRef::make("dir", abs_path);
    } else if (Common::is_image_extension(entry.path)) {
      r.preview_image_path = abs_path;
    }

    results.push_back(std::move(r));
  }

  return results;
}

} // namespace Lawnch::Modules::FilesNav
