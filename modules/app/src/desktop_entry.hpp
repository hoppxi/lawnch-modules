#pragma once

#include <lawnch/lawnch_module_api.h>

#include <filesystem>
#include <string>
#include <vector>

namespace Lawnch::Modules::App {

struct DesktopAction {
  std::string id;
  std::string name;
  std::string name_lower;
  std::vector<std::string> argv;
  std::string icon;
};

struct DesktopEntry {
  std::string desktop_id;
  std::string name;
  std::string comment;
  std::string icon;
  std::string exec_raw;
  std::string working_dir;
  std::vector<std::string> argv;
  std::string name_lower;
  std::string exec_lower;
  std::string comment_lower;
  bool terminal = false;
  bool no_display = false;
  std::vector<DesktopAction> actions;
};

std::vector<std::string> split_exec_argv(const std::string &exec_cmd);

bool parse_desktop_entry(const std::filesystem::path &path,
                         const std::string &desktop_id,
                         const LawnchHostApi *host, DesktopEntry &out);

} // namespace Lawnch::Modules::App
