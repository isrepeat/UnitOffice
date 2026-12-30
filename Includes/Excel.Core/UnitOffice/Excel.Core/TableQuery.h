#pragma once
#include "Table.h"

#include <stop_token>
#include <utility>
#include <vector>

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

        template<class TColumnMetadata, class TPredicateFn>
        static Table<TColumnMetadata> Filter(
            const Table<TColumnMetadata>& table,
            TPredicateFn&& predicateFn,
            std::size_t limit,
            std::stop_token stopToken
        ) {
            using Table_t = Table<TColumnMetadata>;

            // Сохраняем схему даже для пустой выборки.
            std::vector<TColumnMetadata> columns;
            columns.reserve(table.ColumnCount());
            for (std::size_t index = 0; index < table.ColumnCount(); ++index) {
                columns.push_back(table.ColumnAt(index).Metadata());
            }

            // Копируем только отобранные строки в исходном порядке.
            const auto indices = Select(table, std::forward<TPredicateFn>(predicateFn), limit, stopToken);
            std::vector<typename Table_t::Row_t> rows;
            rows.reserve(indices.size());
            for (const auto index : indices) {
                if (stopToken.stop_requested()) {
                    return Table_t::st_FromRows(std::move(columns), {});
                }
                const auto row = table.RowAt(index);
                rows.emplace_back(row.begin(), row.end());
            }
            return Table_t::st_FromRows(std::move(columns), std::move(rows));
        }
    };
}