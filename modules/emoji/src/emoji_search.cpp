#include "emoji_search.hpp"

#include <algorithm>

namespace Lawnch::Modules::Emoji {

namespace {

int score_entry(const EmojiEntry &entry, const std::string &q) {
  if (q.empty())
    return 1;
  if (entry.text_lc == q)
    return 1000;
  if (entry.text_lc.rfind(q, 0) == 0)
    return 800;
  if (entry.text_lc.find(q) != std::string_view::npos)
    return 600;
  if (entry.keywords_lc.find(q) != std::string_view::npos)
    return 400;
  return 0;
}

} // namespace

std::vector<EmojiMatch> search_emojis(const std::string &term_lower,
                                      std::size_t limit) {
  std::vector<EmojiMatch> matches;

  if (term_lower.empty()) {
    std::size_t n = std::min(limit, kEmojiTableCount);
    matches.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
      matches.push_back({&kEmojiTable[i], 1});
    }
    return matches;
  }

  for (std::size_t i = 0; i < kEmojiTableCount; ++i) {
    int s = score_entry(kEmojiTable[i], term_lower);
    if (s > 0) {
      matches.push_back({&kEmojiTable[i], s});
    }
  }

  if (matches.size() > limit) {
    std::partial_sort(matches.begin(),
                      matches.begin() + static_cast<std::ptrdiff_t>(limit),
                      matches.end(),
                      [](const EmojiMatch &a, const EmojiMatch &b) {
                        return a.score > b.score;
                      });
    matches.resize(limit);
  } else {
    std::stable_sort(matches.begin(), matches.end(),
                     [](const EmojiMatch &a, const EmojiMatch &b) {
                       return a.score > b.score;
                     });
  }

  return matches;
}

} // namespace Lawnch::Modules::Emoji
