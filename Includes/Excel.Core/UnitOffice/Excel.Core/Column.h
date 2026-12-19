#pragma once
#include <string_view>
#include <format>

namespace unitoffice::excel::core {
    struct Column {
        std::wstring_view name;

        constexpr bool operator==(const Column&) const = default;
    };
}

template<>
struct std::formatter<unitoffice::excel::core::Column, wchar_t> {
    constexpr auto parse(std::wformat_parse_context& context) {
        return context.begin();
    }

    auto format(unitoffice::excel::core::Column column, std::wformat_context& context) const {
        // Скобки ограничивают имя столбца, значения запроса передаются отдельно через параметры OLE DB.
        if (column.name.empty() || column.name.find_first_of(L"[]") != std::wstring_view::npos || column.name.find(L'\0') != std::wstring_view::npos) {
            throw std::format_error("Invalid Excel column name");
        }
        return std::format_to(context.out(), L"[{}]", column.name);
    }
};