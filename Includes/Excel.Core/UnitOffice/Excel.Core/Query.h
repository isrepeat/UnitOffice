#pragma once
#include "Column.h"

#include <concepts>
#include <format>
#include <string>
#include <tuple>
#include <map>

namespace unitoffice::excel::core {
    using ColumnNames_t = std::map<std::wstring, std::wstring, std::less<>>;

    template<class... TColumns>
        requires (std::same_as<TColumns, Column> && ...)
    struct Query {
        std::wformat_string<const TColumns&...> sql;
        std::tuple<TColumns...> columns;

        constexpr Query(std::wformat_string<const TColumns&...> sql, TColumns... columns)
            : sql{ sql }
            , columns{ columns... } {
        }

        std::wstring BuildSql(const ColumnNames_t& names) const {
            // Подмена заголовка не меняет имя результата и исходную декларацию.
            const auto resolveFn = [&names](Column column) {
                const auto entry = names.find(column.ResultName());
                if (!column.index && entry != names.end()) {
                    column.alias = column.ResultName();
                    column.name = entry->second;
                }
                return column;
            };
            auto resolved = this->columns;
            std::apply([&resolveFn](auto&... arguments) {
                ((arguments = resolveFn(arguments)), ...);
            }, resolved);
            return std::apply([this](const auto&... arguments) {
                return std::format(this->sql, arguments...);
            }, resolved);
        }

        std::wstring BuildSql() const {
            return this->BuildSql({});
        }
    };

    template<class... TColumns>
    Query(const wchar_t*, TColumns...) -> Query<TColumns...>;
}