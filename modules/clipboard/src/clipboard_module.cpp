#include "cliphist.hpp"
#include "host_util.hpp"

#include <lawnch/lawnch_module_api.hpp>

#include <string>
#include <vector>

namespace Lawnch::Modules::Clipboard {

class ClipboardModule : public Lawnch::Mod::Module {
public:
  bool init(const LawnchHostApi *host) override {
    Module::init(host);
    Common::log_msg(host_, "ClipboardModule", LAWNCH_MOD_LOG_INFO,
                    "Initialized");
    return true;
  }

  std::vector<Lawnch::Mod::Result> query(const std::string &term) override {
    std::vector<ClipEntry> entries;
    std::string err;
    if (!list_cliphist(host_, entries, err)) {
      Lawnch::Mod::Result r;
      r.item_id = "clip:unavailable";
      r.name = "Clipboard unavailable";
      r.comment = err;
      r.icon = "dialog-error";
      r.category = "error";
      r.track_history = false;
      return {std::move(r)};
    }

    std::vector<Lawnch::Mod::Result> results;
    for (const auto &entry : entries) {
      if (!Common::contains_ic(host_, entry.preview, term))
        continue;

      Lawnch::Mod::Result r;
      r.item_id = "clip:" + entry.id;
      r.name = Common::truncate_utf8(entry.preview, 100);
      r.comment = "Cliphist ID: " + entry.id;
      r.icon = "edit-paste";
      r.category = "clipboard";
      r.track_history = false;
      r.action = Lawnch::Mod::Action::shell(
          "cliphist decode " + Common::shell_quote(entry.id) + " | wl-copy");
      results.push_back(std::move(r));
    }

    if (results.empty()) {
      Lawnch::Mod::Result empty;
      empty.item_id = "clip:empty";
      empty.name = term.empty() ? "Clipboard empty" : "No clipboard matches";
      empty.comment = term.empty() ? "No entries in cliphist"
                                   : "No entry matched '" + term + "'";
      empty.icon = "dialog-information";
      empty.category = "info";
      empty.track_history = false;
      results.push_back(std::move(empty));
    }

    return results;
  }
};

} // namespace Lawnch::Modules::Clipboard

LAWNCH_MODULE_DEFINE(
    Lawnch::Modules::Clipboard::ClipboardModule,
    .flags = LAWNCH_MOD_FLAG_DISABLE_HISTORY | LAWNCH_MOD_FLAG_DISABLE_SORT,
    .id = "clipboard", .name = "Clipboard History", .version = "0.1.0",
    .author = "hoppxi",
    .description = "Query and copy clipboard entries from cliphist",
    .url = "https://github.com/hoppxi/lawnch-modules")
