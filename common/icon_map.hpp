#pragma once

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>

namespace Lawnch::Modules::Common {

inline std::string icon_for_path(const std::filesystem::path &path,
                                 bool is_dir) {
  if (is_dir)
    return "folder-symbolic";

  std::string ext = path.extension().string();
  if (ext.empty())
    return "text-x-generic";

  std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });

  static const std::unordered_map<std::string_view, std::string_view> icon_map =
      {
          // Code & Scripts
          {".c", "text-x-script"},
          {".cc", "text-x-script"},
          {".cpp", "text-x-script"},
          {".h", "text-x-script"},
          {".hpp", "text-x-script"},
          {".py", "text-x-script"},
          {".js", "text-x-script"},
          {".ts", "text-x-script"},
          {".go", "text-x-script"},
          {".rs", "text-x-script"},
          {".java", "text-x-script"},
          {".sh", "text-x-script"},
          {".bash", "text-x-script"},
          {".zsh", "text-x-script"},
          {".php", "text-x-script"},
          {".rb", "text-x-script"},
          {".pl", "text-x-script"},
          {".lua", "text-x-script"},
          {".sql", "text-x-script"},
          {".nix", "text-x-script"},
          {".toml", "text-x-script"},
          {".yaml", "text-x-script"},
          {".yml", "text-x-script"},
          {".json", "text-x-script"},
          {".html", "text-html"},
          {".css", "text-css"},
          {".xml", "text-xml"},
          // Documents
          {".pdf", "document-pdf"},
          {".doc", "x-office-document"},
          {".docx", "x-office-document"},
          {".odt", "x-office-document"},
          {".rtf", "x-office-document"},
          {".xls", "x-office-spreadsheet"},
          {".xlsx", "x-office-spreadsheet"},
          {".ods", "x-office-spreadsheet"},
          {".csv", "x-office-spreadsheet"},
          {".ppt", "x-office-presentation"},
          {".pptx", "x-office-presentation"},
          {".odp", "x-office-presentation"},
          {".txt", "text-x-generic"},
          {".md", "text-markdown"},
          {".tex", "text-x-tex"},
          // Archives
          {".zip", "package-x-generic"},
          {".tar", "package-x-generic"},
          {".gz", "package-x-generic"},
          {".bz2", "package-x-generic"},
          {".xz", "package-x-generic"},
          {".zst", "package-x-generic"},
          {".7z", "package-x-generic"},
          {".rar", "package-x-generic"},
          {".deb", "package-x-generic"},
          {".rpm", "package-x-generic"},
          {".iso", "drive-optical"},
          // Images
          {".png", "image-x-generic"},
          {".jpg", "image-x-generic"},
          {".jpeg", "image-x-generic"},
          {".gif", "image-x-generic"},
          {".svg", "image-x-generic"},
          {".bmp", "image-x-generic"},
          {".webp", "image-x-generic"},
          {".ico", "image-x-generic"},
          {".tiff", "image-x-generic"},
          // Audio
          {".mp3", "audio-x-generic"},
          {".wav", "audio-x-generic"},
          {".ogg", "audio-x-generic"},
          {".flac", "audio-x-generic"},
          {".m4a", "audio-x-generic"},
          {".aac", "audio-x-generic"},
          {".opus", "audio-x-generic"},
          // Video
          {".mp4", "video-x-generic"},
          {".mkv", "video-x-generic"},
          {".avi", "video-x-generic"},
          {".mov", "video-x-generic"},
          {".wmv", "video-x-generic"},
          {".webm", "video-x-generic"},
          {".flv", "video-x-generic"},
          // Binaries & Configs
          {".bin", "application-x-executable"},
          {".appimage", "application-x-executable"},
          {".flatpak", "package-x-generic"},
          {".conf", "emblem-system"},
          {".cfg", "emblem-system"},
          {".ini", "emblem-system"},
          {".log", "text-x-generic-template"},
      };

  auto it = icon_map.find(ext);
  return it != icon_map.end() ? std::string(it->second) : "text-x-generic";
}

inline bool is_image_extension(const std::filesystem::path &path) {
  std::string ext = path.extension().string();
  std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".webp" ||
         ext == ".bmp" || ext == ".gif";
}

} // namespace Lawnch::Modules::Common
