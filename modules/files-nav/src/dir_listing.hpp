#pragma once

#include <lawnch/lawnch_module_api.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace Lawnch::Modules::FilesNav {

std::vector<Lawnch::Mod::Result> list_directory(const std::filesystem::path &dir,
                                                const std::string &filter,
                                                const LawnchHostApi *host);

} // namespace Lawnch::Modules::FilesNav
