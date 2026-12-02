#include "power_config.hpp"
#include "host_util.hpp"

#include <map>
#include <sstream>

namespace Lawnch::Modules::Powermenu {

namespace {

std::map<std::string, PowerOption> default_options_map() {
  return {
      {"shutdown",
       {"shutdown", "Shutdown", "Power off the computer",
        "system-shutdown-symbolic", "shutdown -h now"}},
      {"reboot",
       {"reboot", "Reboot", "Restart the computer", "system-reboot-symbolic",
        "reboot"}},
      {"suspend",
       {"suspend", "Suspend", "Suspend the computer",
        "system-suspend-symbolic", "systemctl suspend"}},
      {"hibernate",
       {"hibernate", "Hibernate", "Save session to disk",
        "system-hibernate-symbolic", "systemctl hibernate"}},
      {"log-out",
       {"log-out", "Log Out", "Log out of your session",
        "system-log-out-symbolic",
        "loginctl terminate-session \"${XDG_SESSION_ID-}\""}},
      {"lockscreen",
       {"lockscreen", "Lockscreen", "Lock the screen", "lock-symbolic",
        "pidof hyprlock || hyprlock"}},
  };
}

} // namespace

std::vector<PowerOption> load_power_options(const LawnchHostApi *host) {
  auto defaults = default_options_map();

  std::vector<std::string> order = {"shutdown",  "reboot",  "suspend",
                                    "hibernate", "log-out", "lockscreen"};

  if (auto order_cfg = Common::get_config(host, "order");
      order_cfg && !order_cfg->empty()) {
    order.clear();
    std::stringstream ss(*order_cfg);
    std::string item;
    while (std::getline(ss, item, ',')) {
      std::string trimmed = Common::trim_ascii(item);
      if (!trimmed.empty()) {
        order.push_back(std::move(trimmed));
      }
    }
  }

  std::vector<PowerOption> out;
  out.reserve(order.size());

  for (const auto &key : order) {
    PowerOption opt;
    if (auto it = defaults.find(key); it != defaults.end()) {
      opt = it->second;
    } else {
      opt.key = key;
      opt.name = key;
      Common::log_msg(host, "PowermenuModule", LAWNCH_MOD_LOG_WARNING,
                      "Custom option '" + key +
                          "' has no defaults; configure command explicitly");
    }

    if (auto v = Common::get_config(host, (key + "_name").c_str()))
      opt.name = *v;
    if (auto v = Common::get_config(host, (key + "_comment").c_str()))
      opt.comment = *v;
    if (auto v = Common::get_config(host, (key + "_icon").c_str()))
      opt.icon = *v;
    if (auto v = Common::get_config(host, (key + "_command").c_str()))
      opt.command = *v;

    out.push_back(std::move(opt));
  }

  return out;
}

} // namespace Lawnch::Modules::Powermenu
