#pragma once
#include <string_view>
#include <optional>
#include <cstddef>
#include <format>

namespace unitoffice::excel::core {
    struct Column {
        std::wstring_view name{};
        std::wstring_view alias{};
        std::optional<std::size_t> index{};

        constexpr std::wstring_view ResultName() const noexcept {
            return this->alias.empty() ? this->name : this->alias;
        }

        constexpr bool operator==(const Column&) const = default;
    };

    struct Columns {
        static constexpr Column At(std::size_t index) {
            return Column{ .index = index };
        }
    };
}

template<>
struct std::formatter<unitoffice::excel::core::Column, wchar_t> {
    bool useAlias = false;

    constexpr auto parse(std::wformat_parse_context& context) {
        auto first = context.begin();
        auto end = first;
        while (end != context.end() && *end != L'}') {
            ++end;
        }
        const std::wstring_view specifier{ first, end };
        if (specifier != L"name" && specifier != L"alias") {
            throw std::format_error("Excel column requires :name or :alias");
        }
        this->useAlias = specifier == L"alias";
        return end;
    }

    auto format(const unitoffice::excel::core::Column& column, std::wformat_context& context) const {
        const auto identifier = this->useAlias ? column.ResultName() : column.name;
        if (column.index || identifier.empty() || identifier.find_first_of(L"[]") != std::wstring_view::npos || identifier.find(L'\0') != std::wstring_view::npos) {
            throw std::format_error("Invalid Excel column identifier");
        }
        return std::format_to(context.out(), L"[{}]", identifier);
    }
};