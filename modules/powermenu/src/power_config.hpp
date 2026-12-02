#pragma once

#include <lawnch/lawnch_module_api.h>

#include <string>
#include <vector>

namespace Lawnch::Modules::Powermenu {

struct PowerOption {
  std::string key;
  std::string name;
  std::string comment;
  std::string icon;
  std::string command;
};

std::vector<PowerOption> load_power_options(const LawnchHostApi *host);

} // namespace Lawnch::Modules::Powermenu
