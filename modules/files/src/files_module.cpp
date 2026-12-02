#include "file_indexer.hpp"
#include "host_util.hpp"

#include <lawnch/lawnch_module_api.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace Lawnch::Modules::Files {

namespace {

void parse_search_target(const std::string &term, const std::string &default_root,
                         const LawnchHostApi *host, fs::path &out_dir,
                         std::string &out_query) {
  std::string trimmed = Common::trim_ascii(term);
  out_dir = fs::path(default_root);
  out_query = trimmed;

  // Allow explicit leading path query ("~/Docs report" or "/etc host") without triggers.
  if (trimmed.rfind("~/", 0) == 0 || trimmed.rfind("/", 0) == 0) {
    size_t sp = trimmed.find(' ');
    std::string raw_dir =
        sp == std::string::npos ? trimmed : trimmed.substr(0, sp);
    fs::path candidate = fs::path(Common::expand_tilde(host, raw_dir));
    std::error_code ec;
    if (fs::exists(candidate, ec) && fs::is_directory(candidate, ec)) {
      out_dir = candidate;
      out_query = sp == std::string::npos
                      ? ""
                      : Common::trim_ascii(trimmed.substr(sp + 1));
    }
  }
}

} // namespace

class FilesModule : public Lawnch::Mod::Module {
public:
  bool init(const LawnchHostApi *host) override {
    Module::init(host);
    max_depth_ = Common::get_config_int(host_, "max_depth", 4);
    if (max_depth_ < 1)
      max_depth_ = 1;
    std::string cfg_root = Common::get_config_str(host_, "root", "~");
    default_root_ = Common::expand_tilde(host_, cfg_root);
    Common::log_msg(host_, "FilesModule", LAWNCH_MOD_LOG_INFO,
                    "Initialized (root=" + default_root_ +
                        ", max_depth=" + std::to_string(max_depth_) + ")");
    return true;
  }

  void destroy() override { indexer_.stop_all(); }

  std::vector<Lawnch::Mod::Result> query(const std::string &term) override {
    fs::path root_dir;
    std::string filter;
    parse_search_target(term, default_root_, host_, root_dir, filter);

    std::error_code ec;
    if (!fs::exists(root_dir, ec) || !fs::is_directory(root_dir, ec)) {
      Common::log_msg(host_, "FilesModule", LAWNCH_MOD_LOG_WARNING,
                      "Directory not found: " + root_dir.string());
      return {};
    }

    std::string filter_lower = Common::to_lower(host_, filter);
    auto matches = indexer_.search(host_, root_dir, max_depth_, filter_lower);

    std::vector<Lawnch::Mod::Result> out;
    out.reserve(matches.size());

    for (const auto &f : matches) {
      Lawnch::Mod::Result r;
      r.item_id = "file:" + f.abs_path;
      r.name = f.name;
      r.comment = f.abs_path;
      r.icon = f.icon;
      r.category = f.is_dir ? "directory" : "file";
      r.score =
          filter_lower.empty()
              ? 1
              : Common::advanced_score(host_, filter_lower, f.name_lower);
      if (f.is_image) {
        r.preview_image_path = f.abs_path;
      }
      r.action = Lawnch::Mod::Action::exec({"xdg-open", f.abs_path});
      out.push_back(std::move(r));
    }

    return out;
  }

private:
  FileIndexer indexer_;
  std::string default_root_;
  int max_depth_ = 4;
};

} // namespace Lawnch::Modules::Files

LAWNCH_MODULE_DEFINE(
    Lawnch::Modules::Files::FilesModule, .flags = 0, .id = "files",
    .name = "Files", .version = "0.1.0", .author = "hoppxi",
    .description = "Fast background file indexer and launcher",
    .url = "https://github.com/hoppxi/lawnch-modules")
