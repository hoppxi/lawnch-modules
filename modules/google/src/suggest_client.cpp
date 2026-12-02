#include "suggest_client.hpp"
#include "host_util.hpp"

#include <cctype>
#include <cstdint>
#include <curl/curl.h>
#include <sstream>

namespace Lawnch::Modules::Google {

namespace {

size_t write_cb(void *contents, size_t size, size_t nmemb, std::string *out) {
  size_t total = size * nmemb;
  try {
    out->append(static_cast<const char *>(contents), total);
    return total;
  } catch (...) {
    return 0;
  }
}

void append_utf8(std::string &out, uint32_t cp) {
  if (cp <= 0x7F) {
    out += static_cast<char>(cp);
  } else if (cp <= 0x7FF) {
    out += static_cast<char>(0xC0 | (cp >> 6));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  } else if (cp <= 0xFFFF) {
    out += static_cast<char>(0xE0 | (cp >> 12));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  } else {
    out += static_cast<char>(0xF0 | (cp >> 18));
    out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  }
}

bool parse_hex4(const std::string &s, size_t pos, uint32_t &out) {
  if (pos + 4 > s.size())
    return false;
  uint32_t val = 0;
  for (size_t i = 0; i < 4; ++i) {
    char c = s[pos + i];
    val <<= 4;
    if (c >= '0' && c <= '9')
      val |= static_cast<uint32_t>(c - '0');
    else if (c >= 'a' && c <= 'f')
      val |= static_cast<uint32_t>(c - 'a' + 10);
    else if (c >= 'A' && c <= 'F')
      val |= static_cast<uint32_t>(c - 'A' + 10);
    else
      return false;
  }
  out = val;
  return true;
}

std::vector<std::string> parse_firefox_suggestions(const std::string &json) {
  std::vector<std::string> out;
  size_t outer = json.find('[');
  if (outer == std::string::npos)
    return out;
  size_t inner = json.find('[', outer + 1);
  if (inner == std::string::npos)
    return out;

  size_t i = inner + 1;
  while (i < json.size()) {
    while (i < json.size() && std::isspace(static_cast<unsigned char>(json[i])))
      ++i;
    if (i >= json.size() || json[i] == ']')
      break;
    if (json[i] == ',') {
      ++i;
      continue;
    }
    if (json[i] != '"')
      break;

    ++i;
    std::string item;
    while (i < json.size() && json[i] != '"') {
      if (json[i] == '\\' && i + 1 < json.size()) {
        char esc = json[++i];
        switch (esc) {
        case '"':
        case '\\':
        case '/':
          item += esc;
          break;
        case 'b':
          item += '\b';
          break;
        case 'f':
          item += '\f';
          break;
        case 'n':
          item += '\n';
          break;
        case 'r':
          item += '\r';
          break;
        case 't':
          item += '\t';
          break;
        case 'u': {
          uint32_t cp = 0;
          if (parse_hex4(json, i + 1, cp)) {
            i += 4;
            if (cp >= 0xD800 && cp <= 0xDBFF && i + 6 < json.size() &&
                json[i + 1] == '\\' && json[i + 2] == 'u') {
              uint32_t low = 0;
              if (parse_hex4(json, i + 3, low) && low >= 0xDC00 &&
                  low <= 0xDFFF) {
                cp = 0x10000 + (((cp - 0xD800) << 10) | (low - 0xDC00));
                i += 6;
              }
            }
            append_utf8(item, cp);
          }
          break;
        }
        default:
          item += esc;
          break;
        }
      } else {
        item += json[i];
      }
      ++i;
    }
    if (i < json.size() && json[i] == '"') {
      ++i;
      if (!item.empty())
        out.push_back(std::move(item));
    }
  }

  return out;
}

} // namespace

std::string SuggestClient::url_encode(const std::string &value) {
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

std::vector<std::string>
SuggestClient::fetch_suggestions(const std::string &query,
                                 const LawnchHostApi *host) {
  if (query.empty())
    return {};

  {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = cache_.find(query);
    if (it != cache_.end())
      return it->second;
  }

  CURL *curl = curl_easy_init();
  if (!curl)
    return {};

  std::string url =
      "https://suggestqueries.google.com/complete/search?client=firefox&q=" +
      url_encode(query);
  std::string body;

  curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
  curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, 600L);
  curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 1200L);

  CURLcode rc = curl_easy_perform(curl);
  curl_easy_cleanup(curl);

  if (rc != CURLE_OK || body.empty()) {
    Common::log_msg(host, "GoogleModule", LAWNCH_MOD_LOG_DEBUG,
                    std::string("Suggest fetch failed: ") +
                        curl_easy_strerror(rc));
    return {};
  }

  auto suggestions = parse_firefox_suggestions(body);

  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!cache_.count(query)) {
      if (order_.size() >= kMaxCacheEntries) {
        cache_.erase(order_.front());
        order_.pop_front();
      }
      order_.push_back(query);
      cache_.emplace(query, suggestions);
    }
  }

  return suggestions;
}

void SuggestClient::clear() {
  std::lock_guard<std::mutex> lock(mutex_);
  cache_.clear();
  order_.clear();
}

} // namespace Lawnch::Modules::Google
