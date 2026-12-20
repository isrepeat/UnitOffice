#pragma once
#include "Column.h"

#include <string_view>
#include <concepts>
#include <utility>
#include <format>
#include <string>
#include <tuple>
#include <map>

namespace unitoffice::excel::core {
    struct Sheet {
        std::wstring_view name;
    };

    using ColumnNames_t = std::map<std::wstring, std::wstring, std::less<>>;

    template<class... TArguments>
        requires ((std::same_as<TArguments, Column> || std::same_as<TArguments, Sheet>) && ...)
    struct Query {
        std::wformat_string<const TArguments&...> sql;
        std::tuple<TArguments...> arguments;

        constexpr Query(std::wformat_string<const TArguments&...> sql, TArguments... arguments)
            : sql{ sql }
            , arguments{ arguments... } {
        }

        std::wstring BuildSql(const ColumnNames_t& names, Sheet sheet = {}) const {
            // Подмена заголовка не меняет имя результата и исходную декларацию.
            const auto resolveFn = [&names, sheet](auto& argument) {
                if constexpr (std::same_as<decltype(argument), Column&>) {
                    const auto entry = names.find(argument.ResultName());
                    if (!argument.index && entry != names.end()) {
                        argument.alias = argument.ResultName();
                        argument.name = entry->second;
                    }
                } else if (!sheet.name.empty()) {
                    argument = sheet;
                }
            };
            auto resolved = this->arguments;
            return std::apply([this, &resolveFn](auto&... values) {
                (resolveFn(values), ...);
                return std::format(this->sql, std::as_const(values)...);
            }, resolved);
        }

        std::wstring BuildSql() const {
            return this->BuildSql({});
        }
    };

    template<class... TArguments>
    Query(const wchar_t*, TArguments...) -> Query<TArguments...>;
}

template<>
struct std::formatter<unitoffice::excel::core::Sheet, wchar_t> {
    constexpr auto parse(std::wformat_parse_context& context) {
        const auto first = context.begin();
        auto end = first;
        while (end != context.end() && *end != L'}') {
            ++end;
        }
        if (std::wstring_view{ first, end } != L"name") {
            throw std::format_error("Excel sheet requires :name");
        }
        return end;
    }

    auto format(unitoffice::excel::core::Sheet sheet, std::wformat_context& context) const {
        if (sheet.name.empty() || sheet.name.find_first_of(L"[]") != std::wstring_view::npos || sheet.name.find(L'\0') != std::wstring_view::npos) {
            throw std::format_error("Invalid Excel sheet name");
        }
        return std::format_to(context.out(), L"[{}]", sheet.name);
    }
};