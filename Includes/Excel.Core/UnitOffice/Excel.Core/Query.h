#pragma once
#include "Column.h"

#include <concepts>
#include <format>
#include <string>
#include <tuple>

namespace unitoffice::excel::core {
    template<class... TColumns>
        requires (std::same_as<TColumns, Column> && ...)
    struct Query {
        std::wformat_string<const TColumns&...> sql;
        std::tuple<TColumns...> columns;

        constexpr Query(std::wformat_string<const TColumns&...> sql, TColumns... columns)
            : sql{ sql }
            , columns{ columns... } {
        }

        std::wstring BuildSql() const {
            return std::apply([this](const auto&... arguments) {
                return std::format(this->sql, arguments...);
            }, this->columns);
        }
    };

    template<class... TColumns>
    Query(const wchar_t*, TColumns...) -> Query<TColumns...>;
}