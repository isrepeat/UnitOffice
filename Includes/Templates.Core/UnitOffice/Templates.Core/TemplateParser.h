#pragma once
#include "Template.h"

#include <string_view>
#include <filesystem>

namespace unitoffice::templates::core {
    struct TemplateParser {
        static Template st_Parse(std::string_view xml, std::wstring_view source = L"<memory>");
        static Template st_Load(const std::filesystem::path& path);
    };
}