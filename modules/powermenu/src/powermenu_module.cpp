#include "host_util.hpp"
#include "power_config.hpp"

#include <lawnch/lawnch_module_api.hpp>

#include <string>
#include <vector>

namespace Lawnch::Modules::Powermenu {

class PowermenuModule : public Lawnch::Mod::Module {
public:
  bool init(const LawnchHostApi *host) override {
    Module::init(host);
    options_ = load_power_options(host_);
    Common::log_msg(host_, "PowermenuModule", LAWNCH_MOD_LOG_INFO,
                    "Loaded " + std::to_string(options_.size()) +
                        " power options");
    return true;
  }

  void destroy() override { options_.clear(); }

  std::vector<Lawnch::Mod::Result> query(const std::string &term) override {
    std::vector<Lawnch::Mod::Result> results;
    for (const auto &opt : options_) {
      if (!Common::contains_ic(host_, opt.name, term))
        continue;

      Lawnch::Mod::Result r;
      r.item_id = "power:" + opt.key;
      r.name = opt.name;
      r.comment = opt.comment;
      r.icon = opt.icon;
      r.category = "power";
      r.track_history = false;
      if (!opt.command.empty()) {
        r.action = Lawnch::Mod::Action::shell(opt.command);
      }
      results.push_back(std::move(r));
    }
    return results;
  }

private:
  std::vector<PowerOption> options_;
};

} // namespace Lawnch::Modules::Powermenu

LAWNCH_MODULE_DEFINE(
    Lawnch::Modules::Powermenu::PowermenuModule,
    .flags = LAWNCH_MOD_FLAG_DISABLE_SORT | LAWNCH_MOD_FLAG_DISABLE_HISTORY,
    .id = "powermenu", .name = "Power Menu", .version = "0.1.0",
    .author = "hoppxi",
    .description = "System power actions (shutdown, reboot, suspend, lock)",
    .url = "https://github.com/hoppxi/lawnch-modules")
