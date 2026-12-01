#pragma once

#include <filesystem>
#include <string>

namespace JournalPaths
{
    std::filesystem::path GetPluginDirectory();
    std::filesystem::path GetOutputDirectory();
    std::filesystem::path Utf8ToPath(const std::string& utf8);
}
