#pragma once
#include <stdexcept>
#include <utility>
#include <string>
#include <vector>
#include <span>

namespace unitoffice::excel::core {
    class Table {
    public:
        struct Row {
            std::vector<std::wstring> cells;
        };

        explicit Table(std::vector<Row> rows)
            : rows{ std::move(rows) } {
            for (const auto& row : this->rows) {
                if (row.cells.size() != this->rows.front().cells.size()) {
                    throw std::invalid_argument("Table rows must have equal width");
                }
            }
        }

        //
        // Api
        //
        std::span<const Row> Rows() const & noexcept {
            return this->rows;
        }

        std::span<const Row> Rows() const && = delete;

    private:
        std::vector<Row> rows;
    };
}