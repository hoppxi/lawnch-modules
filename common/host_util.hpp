#pragma once

#include <lawnch/lawnch_module_api.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace Lawnch::Modules::Common {

inline void log_msg(const LawnchHostApi *host, const char *logger,
                    LawnchModLogLevel level, const std::string &msg) {
  if (host && host->log_api && host->log_api->log) {
    host->log_api->log(host, logger, level, msg.c_str());
  }
}

inline std::string to_lower_ascii(std::string_view s) {
  std::string out(s);
  std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return out;
}

inline std::string trim_ascii(std::string_view s) {
  size_t start = 0;
  while (start < s.size() &&
         std::isspace(static_cast<unsigned char>(s[start]))) {
    ++start;
  }
  size_t end = s.size();
  while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
    --end;
  }
  return std::string(s.substr(start, end - start));
}

inline std::string to_lower(const LawnchHostApi *host, const std::string &s) {
  if (host && host->str_api && host->str_api->to_lower_copy) {
    char *raw = host->str_api->to_lower_copy(s.c_str());
    if (raw) {
      std::string out(raw);
      if (host->str_api->free_str)
        host->str_api->free_str(raw);
      else
        std::free(raw);
      return out;
    }
  }
  return to_lower_ascii(s);
}

inline std::string trim(const LawnchHostApi *host, const std::string &s) {
  if (host && host->str_api && host->str_api->trim) {
    char *raw = host->str_api->trim(s.c_str());
    if (raw) {
      std::string out(raw);
      if (host->str_api->free_str)
        host->str_api->free_str(raw);
      else
        std::free(raw);
      return out;
    }
  }
  return trim_ascii(s);
}

inline std::string unescape(const LawnchHostApi *host, const std::string &s) {
  if (host && host->str_api && host->str_api->unescape) {
    char *raw = host->str_api->unescape(s.c_str());
    if (raw) {
      std::string out(raw);
      if (host->str_api->free_str)
        host->str_api->free_str(raw);
      else
        std::free(raw);
      return out;
    }
  }
  std::string out;
  out.reserve(s.size());
  for (size_t i = 0; i < s.size(); ++i) {
    if (s[i] == '\\' && i + 1 < s.size()) {
      switch (s[i + 1]) {
      case 'n':
        out += '\n';
        ++i;
        break;
      case 't':
        out += '\t';
        ++i;
        break;
      case 'r':
        out += '\r';
        ++i;
        break;
      case '\\':
        out += '\\';
        ++i;
        break;
      case 's':
        out += ' ';
        ++i;
        break;
      default:
        out += s[i];
        break;
      }
    } else {
      out += s[i];
    }
  }
  return out;
}

inline bool contains_ic(const LawnchHostApi *host, const std::string &haystack,
                        const std::string &needle) {
  if (needle.empty())
    return true;
  if (host && host->str_api && host->str_api->contains_ic) {
    return host->str_api->contains_ic(haystack.c_str(), needle.c_str()) != 0;
  }
  return to_lower_ascii(haystack).find(to_lower_ascii(needle)) !=
         std::string::npos;
}

inline int advanced_score(const LawnchHostApi *host, const std::string &query,
                          const std::string &target) {
  if (query.empty())
    return 1;
  if (host && host->search_api && host->search_api->calculate_advanced_score) {
    return host->search_api->calculate_advanced_score(query.c_str(),
                                                      target.c_str());
  }
  return contains_ic(host, target, query) ? 100 : 0;
}

inline std::optional<std::string> get_config(const LawnchHostApi *host,
                                             const char *key) {
  if (!host || !host->get_config_value || !key)
    return std::nullopt;
  char *raw = host->get_config_value(host, key);
  if (!raw)
    return std::nullopt;
  std::string out(raw);
  if (host->str_api && host->str_api->free_str)
    host->str_api->free_str(raw);
  else
    std::free(raw);
  return out;
}

inline std::string get_config_str(const LawnchHostApi *host, const char *key,
                                  std::string_view default_val = "") {
  auto val = get_config(host, key);
  if (!val || val->empty())
    return std::string(default_val);
  return *val;
}

inline bool parse_bool(std::string_view s) {
  std::string lower = to_lower_ascii(trim_ascii(s));
  return lower == "true" || lower == "1" || lower == "yes" || lower == "on";
}

inline bool get_config_bool(const LawnchHostApi *host, const char *key,
                            bool default_val = false) {
  auto val = get_config(host, key);
  if (!val || val->empty())
    return default_val;
  return parse_bool(*val);
}

inline int get_config_int(const LawnchHostApi *host, const char *key,
                          int default_val) {
  auto val = get_config(host, key);
  if (!val || val->empty())
    return default_val;
  try {
    return std::stoi(*val);
  } catch (...) {
    return default_val;
  }
}

inline std::string expand_tilde(const LawnchHostApi *host,
                                const std::string &path) {
  if (host && host->fs_api && host->fs_api->expand_tilde) {
    char *raw = host->fs_api->expand_tilde(path.c_str());
    if (raw) {
      std::string out(raw);
      if (host->fs_api->free_path)
        host->fs_api->free_path(raw);
      else
        std::free(raw);
      return out;
    }
  }
  if (!path.empty() && path[0] == '~') {
    if (const char *home = std::getenv("HOME")) {
      return std::string(home) + path.substr(1);
    }
  }
  return path;
}

inline std::string shell_quote(std::string_view s) {
  std::string out = "'";
  for (char c : s) {
    if (c == '\'') {
      out += "'\"'\"'";
    } else {
      out += c;
    }
  }
  out += "'";
  return out;
}

inline std::string truncate_utf8(std::string_view s, size_t max_bytes) {
  if (s.size() <= max_bytes)
    return std::string(s);
  size_t cut = max_bytes;
  // Walk back while landing on a UTF-8 continuation byte (10xxxxxx).
  while (cut > 0 && (static_cast<unsigned char>(s[cut]) & 0xC0) == 0x80) {
    --cut;
  }
  return std::string(s.substr(0, cut)) + "\xe2\x80\xa6";
}

} // namespace Lawnch::Modules::Common
