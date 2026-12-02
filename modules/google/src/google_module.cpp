#include "host_util.hpp"
#include "suggest_client.hpp"

#include <lawnch/lawnch_module_api.hpp>

#include <curl/curl.h>
#include <string>
#include <vector>

namespace Lawnch::Modules::Google {

namespace {

Lawnch::Mod::Result make_search_result(const std::string &item_id,
                                       const std::string &title,
                                       const std::string &comment, int score,
                                       const std::string &search_query) {
  std::string url = "https://www.google.com/search?q=" +
                    SuggestClient::url_encode(search_query);

  Lawnch::Mod::Result r;
  r.item_id = item_id;
  r.name = title;
  r.comment = comment;
  r.icon = "web-browser";
  r.category = "web-search";
  r.score = score;
  r.action = Lawnch::Mod::Action::exec({"xdg-open", url});
  return r;
}

} // namespace

class GoogleModule : public Lawnch::Mod::Module {
public:
  bool init(const LawnchHostApi *host) override {
    Module::init(host);
    curl_global_init(CURL_GLOBAL_DEFAULT);
    Common::log_msg(host_, "GoogleModule", LAWNCH_MOD_LOG_INFO, "Initialized");
    return true;
  }

  void destroy() override {
    client_.clear();
    curl_global_cleanup();
  }

  std::vector<Lawnch::Mod::Result> query(const std::string &term) override {
    std::string trimmed = Common::trim_ascii(term);
    if (trimmed.empty()) {
      Lawnch::Mod::Result hint;
      hint.item_id = "google:hint";
      hint.name = "Search Google";
      hint.comment = "Type query to search Google with suggestions";
      hint.icon = "web-browser";
      hint.category = "web-search";
      hint.track_history = false;
      hint.action =
          Lawnch::Mod::Action::exec({"xdg-open", "https://www.google.com"});
      return {std::move(hint)};
    }

    std::vector<Lawnch::Mod::Result> out;
    out.push_back(make_search_result("google:direct", trimmed,
                                     "Search Google (Enter to open)", 1000,
                                     trimmed));

    auto sugs = client_.fetch_suggestions(trimmed, host_);
    int score = 900;
    for (const auto &sug : sugs) {
      if (sug == trimmed)
        continue;
      out.push_back(make_search_result("google:sug:" + sug, sug,
                                       "Google Suggestion", score--, sug));
    }

    return out;
  }

private:
  SuggestClient client_;
};

} // namespace Lawnch::Modules::Google

LAWNCH_MODULE_DEFINE(
    Lawnch::Modules::Google::GoogleModule, .flags = 0, .id = "google",
    .name = "Google Search", .version = "0.1.0", .author = "hoppxi",
    .description = "Search Google with live autocomplete suggestions",
    .url = "https://github.com/hoppxi/lawnch-modules")
