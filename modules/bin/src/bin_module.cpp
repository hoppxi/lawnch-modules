#include "host_util.hpp"
#include "path_scanner.hpp"

#include <lawnch/lawnch_module_api.hpp>

#include <string>
#include <vector>

namespace Lawnch::Modules::Bin {

class BinModule : public Lawnch::Mod::Module {
public:
  bool init(const LawnchHostApi *host) override {
    Module::init(host);
    in_terminal_ = Common::get_config_bool(host_, "terminal-exec", false);
    track_history_ = Common::get_config_bool(host_, "history", true);
    Common::log_msg(host_, "BinModule", LAWNCH_MOD_LOG_INFO, "Initialized");
    return true;
  }

  void destroy() override { index_.clear(); }

  std::vector<Lawnch::Mod::Result> query(const std::string &term) override {
    index_.ensure_indexed(host_);

    std::string term_lower = Common::to_lower(host_, term);
    std::vector<Lawnch::Mod::Result> results;

    for (const auto &entry : index_.snapshot()) {
      int score = term_lower.empty() ? 1
                                     : Common::advanced_score(host_, term_lower,
                                                              entry.name_lower);
      if (score <= 0)
        continue;

      Lawnch::Mod::Result r;
      r.item_id = "bin:" + entry.full_path;
      r.name = entry.name;
      r.comment = entry.full_path;
      r.icon = "utilities-terminal";
      r.category = "executable";
      r.score = score;
      r.track_history = track_history_;
      r.action = Lawnch::Mod::Action::exec({entry.full_path}, "", in_terminal_);
      results.push_back(std::move(r));
    }

    return results;
  }

private:
  PathIndex index_;
  bool in_terminal_ = false;
  bool track_history_ = true;
};

} // namespace Lawnch::Modules::Bin

LAWNCH_MODULE_DEFINE(Lawnch::Modules::Bin::BinModule, .flags = 0, .id = "bin",
                     .name = "Executables", .version = "0.1.0",
                     .author = "hoppxi",
                     .description = "Search executables in PATH",
                     .url = "https://github.com/hoppxi/lawnch-modules")
