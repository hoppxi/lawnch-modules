#include "dir_listing.hpp"
#include "host_util.hpp"

#include <lawnch/lawnch_module_api.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace Lawnch::Modules::FilesNav {

namespace {

void resolve_browse_target(const std::string &term, const std::string &root_dir,
                           const LawnchHostApi *host, fs::path &out_dir,
                           std::string &out_filter) {
  std::string trimmed = Common::trim_ascii(term);
  out_dir = fs::path(root_dir);
  out_filter = trimmed;

  if (trimmed.rfind("/", 0) == 0 || trimmed.rfind("~/", 0) == 0) {
    std::string expanded = Common::expand_tilde(host, trimmed);
    fs::path p(expanded);
    std::error_code ec;
    if (fs::exists(p, ec) && fs::is_directory(p, ec)) {
      out_dir = p;
      out_filter.clear();
    } else if (p.has_parent_path()) {
      out_dir = p.parent_path();
      out_filter = p.filename().string();
    }
  }
}

} // namespace

class FilesNavModule : public Lawnch::Mod::Module {
public:
  bool init(const LawnchHostApi *host) override {
    Module::init(host);
    std::string cfg_root = Common::get_config_str(host_, "root", "/");
    root_dir_ = Common::expand_tilde(host_, cfg_root);
    Common::log_msg(host_, "FilesNavModule", LAWNCH_MOD_LOG_INFO,
                    "Initialized with root: " + root_dir_);
    return true;
  }

  std::vector<Lawnch::Mod::Result> query(const std::string &term) override {
    fs::path dir;
    std::string filter;
    resolve_browse_target(term, root_dir_, host_, dir, filter);
    return list_directory(dir, filter, host_);
  }

  std::vector<Lawnch::Mod::Result>
  query_submenu(const std::string &submenu_kind, const std::string &token,
                const std::string &term) override {
    if (submenu_kind != "dir" || token.empty())
      return {};
    return list_directory(fs::path(token), term, host_);
  }

private:
  std::string root_dir_ = "/";
};

} // namespace Lawnch::Modules::FilesNav

LAWNCH_MODULE_DEFINE(
    Lawnch::Modules::FilesNav::FilesNavModule,
    .flags = LAWNCH_MOD_FLAG_DISABLE_SORT | LAWNCH_MOD_FLAG_DISABLE_HISTORY,
    .id = "files-nav", .name = "File Navigator", .version = "0.1.0",
    .author = "hoppxi",
    .description = "Hierarchical directory browser with recursive submenus",
    .url = "https://github.com/hoppxi/lawnch-modules")
