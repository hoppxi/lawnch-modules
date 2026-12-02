#include "host_util.hpp"

#include <lawnch/lawnch_module_api.hpp>

#include <curl/curl.h>
#include <string>
#include <vector>

namespace Lawnch::Modules::Youtube {

namespace {

std::string url_encode(const std::string &value) {
  if (value.empty())
    return "";
  CURL *curl = curl_easy_init();
  if (!curl)
    return "";
  char *escaped =
      curl_easy_escape(curl, value.data(), static_cast<int>(value.size()));
  std::string out = escaped ? std::string(escaped) : "";
  if (escaped)
    curl_free(escaped);
  curl_easy_cleanup(curl);
  return out;
}

} // namespace

class YoutubeModule : public Lawnch::Mod::Module {
public:
  bool init(const LawnchHostApi *host) override {
    Module::init(host);
    curl_global_init(CURL_GLOBAL_DEFAULT);
    Common::log_msg(host_, "YoutubeModule", LAWNCH_MOD_LOG_INFO, "Initialized");
    return true;
  }

  void destroy() override { curl_global_cleanup(); }

  std::vector<Lawnch::Mod::Result> query(const std::string &term) override {
    std::string trimmed = Common::trim_ascii(term);
    if (trimmed.empty()) {
      Lawnch::Mod::Result hint;
      hint.item_id = "youtube:hint";
      hint.name = "Search YouTube";
      hint.comment = "Type query to search YouTube";
      hint.icon = "multimedia-video-player";
      hint.category = "web-search";
      hint.track_history = false;
      hint.action =
          Lawnch::Mod::Action::exec({"xdg-open", "https://www.youtube.com"});
      return {std::move(hint)};
    }

    std::string url =
        "https://www.youtube.com/results?search_query=" + url_encode(trimmed);

    Lawnch::Mod::Result r;
    r.item_id = "youtube:" + trimmed;
    r.name = trimmed;
    r.comment = "Search YouTube (Enter to open)";
    r.icon = "multimedia-video-player";
    r.category = "web-search";
    r.score = 100;
    r.action = Lawnch::Mod::Action::exec({"xdg-open", url});
    return {std::move(r)};
  }
};

} // namespace Lawnch::Modules::Youtube

LAWNCH_MODULE_DEFINE(
    Lawnch::Modules::Youtube::YoutubeModule, .flags = 0, .id = "youtube",
    .name = "YouTube Search", .version = "0.1.0", .author = "hoppxi",
    .description = "Search YouTube directly in your browser",
    .url = "https://github.com/hoppxi/lawnch-modules")
