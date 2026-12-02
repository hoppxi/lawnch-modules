#!/usr/bin/env python3
"""Generate a constexpr C++ emoji table from emoji.json at build time."""

import json
import pathlib
import sys


def c_escape(text: str) -> str:
    out = []
    for ch in text:
        if ch == "\\":
            out.append("\\\\")
        elif ch == '"':
            out.append('\\"')
        elif ch == "\n":
            out.append("\\n")
        elif ch == "\r":
            out.append("\\r")
        elif ch == "\t":
            out.append("\\t")
        elif ord(ch) < 0x20:
            out.append(f"\\x{ord(ch):02x}")
        else:
            out.append(ch)
    return "".join(out)


def main() -> int:
    if len(sys.argv) != 3:
        sys.stderr.write("Usage: gen_emoji_table.py <emoji.json> <out_header.hpp>\n")
        return 2

    in_path = pathlib.Path(sys.argv[1])
    out_path = pathlib.Path(sys.argv[2])
    out_path.parent.mkdir(parents=True, exist_ok=True)

    data = json.loads(in_path.read_text(encoding="utf-8"))

    lines = [
        "#pragma once",
        "",
        "#include <cstddef>",
        "#include <string_view>",
        "",
        "namespace Lawnch::Modules::Emoji {",
        "",
        "struct EmojiEntry {",
        "  std::string_view emoji;",
        "  std::string_view unicode;",
        "  std::string_view text;",
        "  std::string_view category;",
        "  std::string_view text_lc;",
        "  std::string_view keywords_lc;",
        "};",
        "",
        "inline constexpr EmojiEntry kEmojiTable[] = {",
    ]

    count = 0
    for idx, item in enumerate(data):
        if not isinstance(item, dict):
            continue
        emoji = str(item.get("emoji", ""))
        unicode_id = str(item.get("unicode", "") or f"idx-{idx}")
        text = str(item.get("text", ""))
        category = str(item.get("category", ""))
        keywords = item.get("keywords", [])
        if not isinstance(keywords, list):
            keywords = []
        keywords_lc = " | ".join(str(k).lower() for k in keywords if k)
        text_lc = text.lower()

        if not emoji:
            continue

        lines.append(
            f'    {{"{c_escape(emoji)}", "{c_escape(unicode_id)}", '
            f'"{c_escape(text)}", "{c_escape(category)}", '
            f'"{c_escape(text_lc)}", "{c_escape(keywords_lc)}"}},'
        )
        count += 1

    lines.extend([
        "};",
        "",
        f"inline constexpr std::size_t kEmojiTableCount = {count};",
        "",
        "} // namespace Lawnch::Modules::Emoji",
        "",
    ])

    out_path.write_text("\n".join(lines), encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
