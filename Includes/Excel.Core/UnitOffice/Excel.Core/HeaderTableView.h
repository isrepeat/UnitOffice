#pragma once
#include "Table.h"

namespace unitoffice::excel::core {
    class HeaderTableView {
    public:
        explicit HeaderTableView(const Table& table)
            : rows{ table.Rows() } {
            if (this->rows.empty()) {
                throw std::invalid_argument("A header row is required");
            }
        }

        HeaderTableView(const Table&&) = delete;

        //
        // Api
        //
        const Table::Row& Header() const noexcept {
            return this->rows.front();
        }

        std::span<const Table::Row> Body() const noexcept {
            return this->rows.subspan(1);
        }

    private:
        std::span<const Table::Row> rows;
    };
}