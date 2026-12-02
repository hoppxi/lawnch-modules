#include "app_index.hpp"
#include "host_util.hpp"

#include <lawnch/lawnch_module_api.hpp>

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

namespace Lawnch::Modules::App {

namespace {

std::vector<std::string> split_ws(const std::string &s) {
  std::istringstream ss(s);
  std::vector<std::string> out;
  std::string tok;
  while (ss >> tok)
    out.push_back(std::move(tok));
  return out;
}

Lawnch::Mod::Action build_exec_action(const std::vector<std::string> &base_argv,
                                      const std::string &working_dir,
                                      bool in_terminal,
                                      const std::vector<std::string> &prefix) {
  if (prefix.empty() || in_terminal) {
    return Lawnch::Mod::Action::exec(base_argv, working_dir, in_terminal);
  }
  std::vector<std::string> argv;
  argv.reserve(prefix.size() + base_argv.size());
  argv.insert(argv.end(), prefix.begin(), prefix.end());
  argv.insert(argv.end(), base_argv.begin(), base_argv.end());
  return Lawnch::Mod::Action::exec(std::move(argv), working_dir, false);
}

} // namespace

class AppModule : public Lawnch::Mod::Module {
public:
  bool init(const LawnchHostApi *host) override {
    Module::init(host);
    track_history_ = Common::get_config_bool(host_, "history", true);
    bool use_uwsm = Common::get_config_bool(host_, "uwsm", false);
    if (use_uwsm) {
      std::string prefix =
          Common::get_config_str(host_, "uwsm-prefix", "uwsm app --");
      exec_prefix_ = split_ws(prefix);
    }
    Common::log_msg(host_, "AppModule", LAWNCH_MOD_LOG_INFO, "Initialized");
    return true;
  }

  void destroy() override { index_.clear(); }

  std::vector<Lawnch::Mod::Result> query(const std::string &term) override {
    index_.ensure_built(host_);

    std::string term_lower = Common::to_lower(host_, term);
    std::vector<Lawnch::Mod::Result> results;

    for (const auto &app : index_.snapshot()) {
      int score = 1;
      if (!term_lower.empty()) {
        int s_name = Common::advanced_score(host_, term_lower, app.name_lower);
        int s_exec = Common::advanced_score(host_, term_lower, app.exec_lower);
        int s_comment =
            Common::advanced_score(host_, term_lower, app.comment_lower);
        score = std::max({s_name, s_exec / 5, s_comment / 10});
      }
      if (score <= 0)
        continue;

      Lawnch::Mod::Result r;
      r.item_id = "app:" + app.desktop_id;
      r.name = app.name;
      r.comment = app.comment;
      r.icon = app.icon;
      r.category = "application";
      r.score = score;
      r.track_history = track_history_;
      r.action = build_exec_action(app.argv, app.working_dir, app.terminal,
                                   exec_prefix_);
      if (!app.actions.empty()) {
        r.submenu =
            Lawnch::Mod::SubmenuRef::make("desktop-actions", app.desktop_id);
      }
      results.push_back(std::move(r));
    }

    if (term.empty()) {
      std::stable_sort(results.begin(), results.end(),
                       [](const Lawnch::Mod::Result &a,
                          const Lawnch::Mod::Result &b) {
                         return a.name < b.name;
                       });
    }

    return results;
  }

  std::vector<Lawnch::Mod::Result>
  query_submenu(const std::string &submenu_kind, const std::string &token,
                const std::string &term) override {
    if (submenu_kind != "desktop-actions")
      return {};

    index_.ensure_built(host_);
    auto entry = index_.find_by_id(token);
    if (!entry)
      return {};

    std::string term_lower = Common::to_lower(host_, term);
    std::vector<Lawnch::Mod::Result> out;

    for (const auto &act : entry->actions) {
      int score = term_lower.empty()
                      ? 1
                      : Common::advanced_score(host_, term_lower, act.name_lower);
      if (score <= 0)
        continue;

      Lawnch::Mod::Result r;
      r.item_id = "app:" + entry->desktop_id + ":" + act.id;
      r.name = act.name;
      r.comment = entry->name + " \xe2\x86\x92 " + act.name;
      r.icon = act.icon;
      r.category = "application-action";
      r.score = score;
      r.track_history = track_history_;
      r.action = build_exec_action(act.argv, entry->working_dir, entry->terminal,
                                   exec_prefix_);
      out.push_back(std::move(r));
    }

    return out;
  }

private:
  AppIndex index_;
  bool track_history_ = true;
  std::vector<std::string> exec_prefix_;
};

} // namespace Lawnch::Modules::App

LAWNCH_MODULE_DEFINE(
    Lawnch::Modules::App::AppModule, .flags = 0, .id = "app",
    .name = "Applications", .version = "0.1.0", .author = "hoppxi",
    .description = "Application launcher module for installed desktop entries",
    .url = "https://github.com/hoppxi/lawnch-modules")
