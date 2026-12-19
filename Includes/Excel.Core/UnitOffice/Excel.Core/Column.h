#pragma once
#include <string_view>
#include <cstddef>
#include <variant>
#include <format>

namespace unitoffice::excel::core {
    struct Column {
        std::variant<std::size_t, std::wstring_view> key;

        constexpr explicit Column(std::size_t index)
            : key{ index } {
        }

        constexpr explicit Column(std::wstring_view name)
            : key{ name } {
        }

        constexpr bool operator==(const Column&) const = default;
    };

    struct Columns {
        static constexpr Column At(std::size_t index) {
            return Column{ index };
        }
    };
}

template<>
struct std::formatter<unitoffice::excel::core::Column, wchar_t> {
    constexpr auto parse(std::wformat_parse_context& context) {
        return context.begin();
    }

    auto format(unitoffice::excel::core::Column column, std::wformat_context& context) const {
        // Скобки ограничивают имя столбца, значения запроса передаются отдельно через параметры OLE DB.
        const auto* name = std::get_if<std::wstring_view>(&column.key);
        if (!name || name->empty() || name->find_first_of(L"[]") != std::wstring_view::npos || name->find(L'\0') != std::wstring_view::npos) {
            throw std::format_error("Invalid Excel column name");
        }
        return std::format_to(context.out(), L"[{}]", *name);
    }
};