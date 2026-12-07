#pragma once
#include <functional>
#include <stdexcept>
#include <iterator>
#include <optional>
#include <cstddef>
#include <utility>
#include <string>
#include <vector>
#include <span>

namespace unitoffice::excel::core {
    template<class TColumnMetadata>
    class Table {
    public:
        using Row_t = std::vector<std::wstring>;
        using RowView_t = std::span<const std::wstring>;

        class ColumnView {
        public:
            class Iterator {
            public:
                using iterator_category = std::forward_iterator_tag;
                using difference_type = std::ptrdiff_t;
                using value_type = std::wstring;
                using reference = const std::wstring&;
                using pointer = const std::wstring*;

                Iterator() = default;

                //
                // Api
                //
                reference operator*() const noexcept {
                    return this->table->cells[this->row * this->table->ColumnCount() + this->column];
                }

                pointer operator->() const noexcept {
                    return &this->operator*();
                }

                Iterator& operator++() noexcept {
                    ++this->row;
                    return *this;
                }

                Iterator operator++(int) noexcept {
                    auto previous = *this;
                    this->operator++();
                    return previous;
                }

                bool operator==(const Iterator&) const noexcept = default;

            private:
                friend class ColumnView;

                Iterator(const Table* table, std::size_t column, std::size_t row) noexcept
                    : table{ table }
                    , column{ column }
                    , row{ row } {
                }

            private:
                const Table* table = nullptr;
                std::size_t column = 0;
                std::size_t row = 0;
            };

            //
            // Api
            //
            const TColumnMetadata& Metadata() const noexcept {
                return this->table->columns[this->column];
            }

            std::size_t Size() const noexcept {
                return this->table->RowCount();
            }

            const std::wstring& operator[](std::size_t row) const noexcept {
                return *Iterator{ this->table, this->column, row };
            }

            Iterator begin() const noexcept {
                return Iterator{ this->table, this->column, 0 };
            }

            Iterator end() const noexcept {
                return Iterator{ this->table, this->column, this->Size() };
            }

        private:
            friend class Table;

            ColumnView(const Table* table, std::size_t column) noexcept
                : table{ table }
                , column{ column } {
            }

        private:
            const Table* table;
            std::size_t column;
        };

        //
        // Api
        //
        std::size_t RowCount() const noexcept {
            return this->rowCount;
        }

        std::size_t ColumnCount() const noexcept {
            return this->columns.size();
        }

        RowView_t RowAt(std::size_t row) const & {
            if (row >= this->rowCount) {
                throw std::out_of_range("Table row index is out of range");
            }
            const auto width = this->ColumnCount();
            return RowView_t{ this->cells }.subspan(row * width, width);
        }

        ColumnView ColumnAt(std::size_t column) const & {
            if (column >= this->ColumnCount()) {
                throw std::out_of_range("Table column index is out of range");
            }
            return ColumnView{ this, column };
        }

        template<class TPredicateFn>
        std::optional<ColumnView> FindColumn(TPredicateFn&& predicateFn) const & {
            for (std::size_t i = 0; i < this->ColumnCount(); ++i) {
                if (std::invoke(predicateFn, this->columns[i])) {
                    return ColumnView{ this, i };
                }
            }
            return std::nullopt;
        }

        RowView_t RowAt(std::size_t row) const && = delete;
        ColumnView ColumnAt(std::size_t column) const && = delete;

        template<class TPredicateFn>
        std::optional<ColumnView> FindColumn(TPredicateFn&& predicateFn) const && = delete;

        static Table st_FromRows(std::vector<TColumnMetadata> columns, std::vector<Row_t> rows) {
            return Table{ std::move(columns), std::move(rows) };
        }

    private:
        Table(std::vector<TColumnMetadata> columns, std::vector<Row_t> rows)
            : columns{ std::move(columns) }
            , rowCount{ rows.size() } {
            // Проверяем прямоугольность и допустимый размер буфера.
            const auto width = this->ColumnCount();
            if (width != 0 && this->rowCount > this->cells.max_size() / width) {
                throw std::length_error("Table is too large");
            }
            for (const auto& row : rows) {
                if (row.size() != width) {
                    throw std::invalid_argument("Table row width differs from column count");
                }
            }

            // Переносим строки в общий буфер по порядку.
            this->cells.reserve(this->rowCount * width);
            for (auto& row : rows) {
                for (auto& cell : row) {
                    this->cells.push_back(std::move(cell));
                }
            }
        }

    private:
        std::vector<TColumnMetadata> columns;

        std::size_t rowCount;
        std::vector<std::wstring> cells;
    };
}