#include "host_util.hpp"

#include <lawnch/lawnch_module_api.hpp>

#include <cctype>
#include <string>
#include <vector>

namespace Lawnch::Modules::Command {

namespace {

std::string sanitize_command(std::string cmd) {
  for (char &c : cmd) {
    if (std::iscntrl(static_cast<unsigned char>(c))) {
      c = ' ';
    }
  }
  return Common::trim_ascii(cmd);
}

} // namespace

class CommandModule : public Lawnch::Mod::Module {
public:
  bool init(const LawnchHostApi *host) override {
    Module::init(host);
    in_terminal_ = Common::get_config_bool(host_, "terminal", true);
    Common::log_msg(host_, "CommandModule", LAWNCH_MOD_LOG_INFO, "Initialized");
    return true;
  }

  std::vector<Lawnch::Mod::Result> query(const std::string &term) override {
    std::string cmd = sanitize_command(term);
    if (cmd.empty()) {
      Lawnch::Mod::Result hint;
      hint.item_id = "cmd:hint";
      hint.name = "Run Shell Command";
      hint.comment = "Type a command to execute";
      hint.icon = "utilities-terminal";
      hint.category = "command";
      hint.track_history = false;
      return {std::move(hint)};
    }

    Lawnch::Mod::Result r;
    r.item_id = "cmd:" + cmd;
    r.name = cmd;
    r.comment = in_terminal_ ? "Run command in terminal" : "Run shell command";
    r.icon = "utilities-terminal";
    r.category = "command";
    r.score = 100;
    r.action = in_terminal_
                   ? Lawnch::Mod::Action::exec({"/bin/sh", "-c", cmd}, "", true)
                   : Lawnch::Mod::Action::shell(cmd);
    return {std::move(r)};
  }

private:
  bool in_terminal_ = true;
};

} // namespace Lawnch::Modules::Command

LAWNCH_MODULE_DEFINE(
    Lawnch::Modules::Command::CommandModule, .flags = 0, .id = "command",
    .name = "Command Runner", .version = "0.1.0", .author = "hoppxi",
    .description = "Execute arbitrary shell commands directly or in a terminal",
    .url = "https://github.com/hoppxi/lawnch-modules")
