#pragma once
#include "Table.h"

#include <stop_token>

namespace unitoffice::excel::core {
    struct TableQuery {
        // Сохраняем порядок исходной таблицы и не копируем содержимое строк.
        template<class TColumnMetadata, class TPredicateFn>
        static std::vector<std::size_t> Select(
            const Table<TColumnMetadata>& table,
            TPredicateFn&& predicateFn,
            std::size_t limit,
            std::stop_token stopToken
        ) {
            std::vector<std::size_t> indices;
            for (std::size_t index = 0; index < table.RowCount() && indices.size() < limit; ++index) {
                if (stopToken.stop_requested()) {
                    return {};
                }
                if (predicateFn(table.RowAt(index))) {
                    indices.push_back(index);
                }
            }
            return indices;
        }
    };
}