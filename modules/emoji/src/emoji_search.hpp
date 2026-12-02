#pragma once

#include "emoji_data.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace Lawnch::Modules::Emoji {

struct EmojiMatch {
  const EmojiEntry *entry;
  int score;
};

std::vector<EmojiMatch> search_emojis(const std::string &term_lower,
                                      std::size_t limit = 50);

} // namespace Lawnch::Modules::Emoji
