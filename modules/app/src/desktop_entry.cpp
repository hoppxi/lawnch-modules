#include "desktop_entry.hpp"
#include "host_util.hpp"

#include <fstream>
#include <map>
#include <sstream>
#include <string_view>

namespace fs = std::filesystem;

namespace Lawnch::Modules::App {

namespace {

int score_key_locale(const LawnchHostApi *host, const std::string &locale_tag) {
  if (locale_tag.empty())
    return 1;
  if (host && host->locale_score) {
    return host->locale_score(host, locale_tag.c_str());
  }
  return 0;
}

bool is_field_code(std::string_view token) {
  return token.size() == 2 && token[0] == '%' && token[1] != '%';
}

std::string unescape_percent(std::string s) {
  std::string out;
  out.reserve(s.size());
  for (size_t i = 0; i < s.size(); ++i) {
    if (s[i] == '%' && i + 1 < s.size() && s[i + 1] == '%') {
      out += '%';
      ++i;
    } else {
      out += s[i];
    }
  }
  return out;
}

} // namespace

std::vector<std::string> split_exec_argv(const std::string &exec_cmd) {
  std::vector<std::string> tokens;
  std::string current;
  bool in_token = false;
  char quote = '\0';

  for (size_t i = 0; i < exec_cmd.size(); ++i) {
    char c = exec_cmd[i];

    if (quote != '\0') {
      if (c == quote) {
        quote = '\0';
      } else if (quote == '"' && c == '\\' && i + 1 < exec_cmd.size()) {
        current += exec_cmd[++i];
      } else {
        current += c;
      }
      continue;
    }

    if (std::isspace(static_cast<unsigned char>(c))) {
      if (in_token) {
        if (!is_field_code(current)) {
          tokens.push_back(unescape_percent(std::move(current)));
        }
        current.clear();
        in_token = false;
      }
      continue;
    }

    in_token = true;
    if (c == '\'' || c == '"') {
      quote = c;
    } else if (c == '\\' && i + 1 < exec_cmd.size()) {
      current += exec_cmd[++i];
    } else {
      current += c;
    }
  }

  if (in_token && !is_field_code(current)) {
    tokens.push_back(unescape_percent(std::move(current)));
  }
  return tokens;
}

bool parse_desktop_entry(const fs::path &path, const std::string &desktop_id,
                         const LawnchHostApi *host, DesktopEntry &out) {
  std::ifstream file(path);
  if (!file.is_open())
    return false;

  out = DesktopEntry{};
  out.desktop_id = desktop_id;

  bool in_entry_group = false;
  bool found_entry_group = false;
  bool has_name = false;
  bool has_exec = false;
  bool hidden = false;

  int name_score = 0;
  int comment_score = 0;
  int icon_score = 0;

  struct RawAction {
    std::string name;
    std::string exec_raw;
    std::string icon;
    int name_score = 0;
  };
  std::map<std::string, RawAction> raw_actions;
  std::vector<std::string> declared_actions;
  std::string current_action;

  std::string line;
  while (std::getline(file, line)) {
    std::string trimmed = Common::trim_ascii(line);
    if (trimmed.empty() || trimmed[0] == '#')
      continue;

    if (trimmed[0] == '[') {
      if (trimmed == "[Desktop Entry]") {
        in_entry_group = true;
        found_entry_group = true;
        current_action.clear();
      } else if (trimmed.rfind("[Desktop Action ", 0) == 0 &&
                 trimmed.back() == ']') {
        current_action = trimmed.substr(16, trimmed.size() - 17);
        in_entry_group = false;
        raw_actions[current_action];
      } else {
        in_entry_group = false;
        current_action.clear();
      }
      continue;
    }

    size_t eq = trimmed.find('=');
    if (eq == std::string::npos)
      continue;

    std::string key_full = Common::trim_ascii(trimmed.substr(0, eq));
    std::string value = Common::trim_ascii(trimmed.substr(eq + 1));

    std::string key_base = key_full;
    std::string key_locale;
    size_t lbr = key_full.find('[');
    if (lbr != std::string::npos) {
      if (key_full.back() != ']')
        continue;
      key_base = key_full.substr(0, lbr);
      key_locale = key_full.substr(lbr + 1, key_full.size() - lbr - 2);
    }

    if (in_entry_group) {
      if (key_base == "Type" && key_locale.empty()) {
        if (value != "Application")
          return false;
      } else if (key_base == "Name") {
        int s = score_key_locale(host, key_locale);
        if (s > name_score) {
          out.name = Common::unescape(host, value);
          name_score = s;
          has_name = !out.name.empty();
        }
      } else if (key_base == "Comment") {
        int s = score_key_locale(host, key_locale);
        if (s > comment_score) {
          out.comment = Common::unescape(host, value);
          comment_score = s;
        }
      } else if (key_base == "Icon") {
        int s = score_key_locale(host, key_locale);
        if (s > icon_score) {
          out.icon = Common::unescape(host, value);
          icon_score = s;
        }
      } else if (key_base == "Exec" && key_locale.empty()) {
        out.exec_raw = Common::unescape(host, value);
        out.argv = split_exec_argv(out.exec_raw);
        has_exec = !out.argv.empty();
      } else if (key_base == "Path" && key_locale.empty()) {
        out.working_dir = Common::unescape(host, value);
      } else if (key_base == "Terminal" && key_locale.empty()) {
        out.terminal = Common::parse_bool(value);
      } else if (key_base == "NoDisplay" && key_locale.empty()) {
        out.no_display = Common::parse_bool(value);
      } else if (key_base == "Hidden" && key_locale.empty()) {
        hidden = Common::parse_bool(value);
      } else if (key_base == "Actions" && key_locale.empty()) {
        std::istringstream ss(value);
        std::string tok;
        while (std::getline(ss, tok, ';')) {
          std::string t = Common::trim_ascii(tok);
          if (!t.empty())
            declared_actions.push_back(std::move(t));
        }
      }
    } else if (!current_action.empty()) {
      auto &act = raw_actions[current_action];
      if (key_base == "Name") {
        int s = score_key_locale(host, key_locale);
        if (s > act.name_score) {
          act.name = Common::unescape(host, value);
          act.name_score = s;
        }
      } else if (key_base == "Exec" && key_locale.empty()) {
        act.exec_raw = Common::unescape(host, value);
      } else if (key_base == "Icon" && key_locale.empty()) {
        act.icon = Common::unescape(host, value);
      }
    }
  }

  if (!found_entry_group || hidden || !has_name || !has_exec)
    return false;

  if (out.icon.empty())
    out.icon = "application-x-executable";

  out.name_lower = Common::to_lower(host, out.name);
  out.exec_lower = Common::to_lower(host, out.exec_raw);
  out.comment_lower = Common::to_lower(host, out.comment);

  for (const auto &id : declared_actions) {
    auto it = raw_actions.find(id);
    if (it == raw_actions.end() || it->second.name.empty())
      continue;
    auto act_argv = split_exec_argv(it->second.exec_raw);
    if (act_argv.empty())
      continue;

    DesktopAction da;
    da.id = id;
    da.name = it->second.name;
    da.name_lower = Common::to_lower(host, da.name);
    da.argv = std::move(act_argv);
    da.icon = it->second.icon.empty() ? out.icon : it->second.icon;
    out.actions.push_back(std::move(da));
  }

  return true;
}

} // namespace Lawnch::Modules::App
