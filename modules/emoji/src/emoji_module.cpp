#include "emoji_search.hpp"
#include "host_util.hpp"

#include <lawnch/lawnch_module_api.hpp>

#include <string>
#include <vector>

namespace Lawnch::Modules::Emoji {

class EmojiModule : public Lawnch::Mod::Module {
public:
  bool init(const LawnchHostApi *host) override {
    Module::init(host);
    Common::log_msg(host_, "EmojiModule", LAWNCH_MOD_LOG_INFO,
                    "Initialized (" + std::to_string(kEmojiTableCount) +
                        " embedded emojis)");
    return true;
  }

  std::vector<Lawnch::Mod::Result> query(const std::string &term) override {
    std::string term_lower = Common::to_lower(host_, term);
    auto matches = search_emojis(term_lower, 50);

    std::vector<Lawnch::Mod::Result> out;
    out.reserve(matches.size());

    for (const auto &m : matches) {
      std::string emoji_str(m.entry->emoji);
      std::string text_str(m.entry->text);
      std::string unicode_str(m.entry->unicode);

      Lawnch::Mod::Result r;
      r.item_id = "emoji:" + unicode_str;
      r.name = emoji_str + "  " + text_str;
      r.comment = std::string(m.entry->category);
      r.category = "emoji";
      r.score = m.score;
      r.action = Lawnch::Mod::Action::exec({"wl-copy", emoji_str});
      out.push_back(std::move(r));
    }

    return out;
  }
};

} // namespace Lawnch::Modules::Emoji

LAWNCH_MODULE_DEFINE(
    Lawnch::Modules::Emoji::EmojiModule, .flags = 0, .id = "emoji",
    .name = "Emoji Picker", .version = "0.2.1", .author = "hoppxi",
    .description = "Search embedded Unicode emojis and copy to clipboard",
    .url = "https://github.com/hoppxi/lawnch-modules")
