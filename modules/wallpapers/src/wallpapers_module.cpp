#include "host_util.hpp"
#include "wallpaper_scanner.hpp"

#include <lawnch/lawnch_module_api.hpp>

#include <string>
#include <vector>

namespace Lawnch::Modules::Wallpapers {

namespace {

Lawnch::Mod::Action build_wallpaper_action(const std::string &tpl,
                                           const std::string &abs_path) {
  if (tpl.empty()) {
    return Lawnch::Mod::Action::exec({"xdg-open", abs_path});
  }

  std::string cmd = tpl;
  std::string quoted = Common::shell_quote(abs_path);
  size_t pos = 0;
  bool replaced = false;
  while ((pos = cmd.find("{}", pos)) != std::string::npos) {
    cmd.replace(pos, 2, quoted);
    pos += quoted.size();
    replaced = true;
  }
  if (!replaced) {
    cmd += " " + quoted;
  }
  return Lawnch::Mod::Action::shell(std::move(cmd));
}

} // namespace

class WallpapersModule : public Lawnch::Mod::Module {
public:
  bool init(const LawnchHostApi *host) override {
    Module::init(host);
    std::string dir_cfg =
        Common::get_config_str(host_, "dir", "~/Pictures/Wallpapers");
    wallpaper_dir_ = Common::expand_tilde(host_, dir_cfg);
    command_template_ = Common::get_config_str(host_, "command", "");
    Common::log_msg(host_, "WallpapersModule", LAWNCH_MOD_LOG_INFO,
                    "Initialized with directory: " + wallpaper_dir_);
    return true;
  }

  std::vector<Lawnch::Mod::Result> query(const std::string &term) override {
    std::string filter_lower = Common::to_lower(host_, term);
    auto items = find_wallpapers(wallpaper_dir_, filter_lower, host_);

    std::vector<Lawnch::Mod::Result> results;
    results.reserve(items.size());

    for (const auto &item : items) {
      Lawnch::Mod::Result r;
      r.item_id = "wallpaper:" + item.abs_path;
      r.name = item.name;
      r.comment = item.parent_dir;
      r.icon = "preferences-desktop-wallpaper";
      r.category = "wallpaper";
      r.preview_image_path = item.abs_path;
      r.score =
          filter_lower.empty()
              ? 1
              : Common::advanced_score(host_, filter_lower, item.name_lower);
      r.action = build_wallpaper_action(command_template_, item.abs_path);
      results.push_back(std::move(r));
    }

    return results;
  }

private:
  std::string wallpaper_dir_;
  std::string command_template_;
};

} // namespace Lawnch::Modules::Wallpapers

LAWNCH_MODULE_DEFINE(
    Lawnch::Modules::Wallpapers::WallpapersModule, .flags = 0,
    .id = "wallpapers", .name = "Wallpapers", .version = "0.1.0",
    .author = "hoppxi",
    .description = "Browse and apply wallpapers with live image previews",
    .url = "https://github.com/hoppxi/lawnch-modules")
