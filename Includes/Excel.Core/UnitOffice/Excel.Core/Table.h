#pragma once
#include "Enums/Direction.h"
#include "Column.h"
#include "Row.h"

#include <type_traits>
#include <functional>
#include <stdexcept>
#include <iterator>
#include <optional>
#include <cstddef>
#include <utility>
#include <string>
#include <vector>
#include <span>
#include <map>

namespace unitoffice::excel::core {
    template<class TColumnMetadata>
    class Table {
    public:
        using Row_t = std::vector<std::wstring>;

        template<enums::Direction TDirection, bool Mutable = false>
        class SliceView {
            using Table_t = std::conditional_t<Mutable, Table, const Table>;
            using Cell_t = std::conditional_t<Mutable, std::wstring, const std::wstring>;
            static constexpr bool horizontal = TDirection == enums::Direction::Horizontal;
        public:
            class Iterator {
            public:
                using iterator_category = std::forward_iterator_tag;
                using difference_type = std::ptrdiff_t;
                using value_type = std::wstring;
                using reference = Cell_t&;
                using pointer = Cell_t*;

                Iterator() = default;

                //
                // Api
                //
                reference operator*() const noexcept {
                    return this->table->cells[this->offset + this->position * this->stride];
                }

                pointer operator->() const noexcept {
                    return &this->operator*();
                }

                Iterator& operator++() noexcept {
                    ++this->position;
                    return *this;
                }

                Iterator operator++(int) noexcept {
                    auto previous = *this;
                    this->operator++();
                    return previous;
                }

                bool operator==(const Iterator&) const noexcept = default;

            private:
                friend class SliceView;

                Iterator(Table_t* table, std::size_t offset, std::size_t stride, std::size_t position) noexcept
                    : table{ table }
                    , offset{ offset }
                    , stride{ stride }
                    , position{ position } {
                }

            private:
                Table_t* table = nullptr;
                std::size_t offset = 0;
                std::size_t stride = 0;
                std::size_t position = 0;
            };

            //
            // Api
            //
            const TColumnMetadata& Metadata() const noexcept requires (!horizontal) {
                return this->table->columns[this->index];
            }

            std::size_t Size() const noexcept {
                return horizontal ? this->table->ColumnCount() : this->table->RowCount();
            }

            Cell_t& operator[](std::size_t position) const {
                if (position >= this->Size()) {
                    throw std::out_of_range("Table slice index is out of range");
                }
                return *this->At(position);
            }

            Cell_t& operator[](Column column) const requires (horizontal && std::is_same_v<TColumnMetadata, std::wstring>) {
                return (*this)[this->table->IndexOf(column)];
            }

            Cell_t& operator[](Row row) const requires (!horizontal) {
                return (*this)[row.index];
            }

            operator std::span<std::wstring>() const noexcept requires (horizontal && Mutable) {
                const auto width = this->Size();
                return std::span<std::wstring>{ this->table->cells }.subspan(this->index * width, width);
            }

            operator std::span<const std::wstring>() const noexcept requires horizontal {
                const auto width = this->Size();
                return std::span<const std::wstring>{ this->table->cells }.subspan(this->index * width, width);
            }

            Iterator begin() const noexcept {
                return this->At(0);
            }

            Iterator end() const noexcept {
                return this->At(this->Size());
            }

        private:
            friend class Table;

            SliceView(Table_t* table, std::size_t index)
                : table{ table }
                , index{ index } {
                if (index >= (horizontal ? table->RowCount() : table->ColumnCount())) {
                    throw std::out_of_range("Table slice is out of range");
                }
            }

            Iterator At(std::size_t position) const noexcept {
                const auto width = this->table->ColumnCount();
                return Iterator{ this->table, horizontal ? this->index * width : this->index, horizontal ? 1 : width, position };
            }

        private:
            Table_t* table;
            std::size_t index;
        };

        using MutableRowView_t = SliceView<enums::Direction::Horizontal, true>;
        using MutableColumnView_t = SliceView<enums::Direction::Vertical, true>;
        using RowView_t = SliceView<enums::Direction::Horizontal>;
        using ColumnView_t = SliceView<enums::Direction::Vertical>;

        //
        // Api
        //
        std::size_t RowCount() const noexcept {
            return this->rowCount;
        }

        std::size_t ColumnCount() const noexcept {
            return this->columns.size();
        }

        RowView_t operator[](Row row) const & {
            return this->RowAt(row.index);
        }

        ColumnView_t operator[](Column column) const & requires std::is_same_v<TColumnMetadata, std::wstring> {
            return this->ColumnAt(column);
        }

        MutableRowView_t operator[](Row row) & {
            return this->RowAt(row.index);
        }

        MutableColumnView_t operator[](Column column) & requires std::is_same_v<TColumnMetadata, std::wstring> {
            return this->ColumnAt(column);
        }

        MutableRowView_t RowAt(std::size_t row) & {
            return MutableRowView_t{ this, row };
        }

        MutableColumnView_t ColumnAt(Column column) & requires std::is_same_v<TColumnMetadata, std::wstring> {
            return this->ColumnAt(this->IndexOf(column));
        }

        MutableColumnView_t ColumnAt(std::size_t column) & {
            return MutableColumnView_t{ this, column };
        }

        RowView_t RowAt(std::size_t row) const & {
            return RowView_t{ this, row };
        }

        ColumnView_t ColumnAt(Column column) const & requires std::is_same_v<TColumnMetadata, std::wstring> {
            return this->ColumnAt(this->IndexOf(column));
        }

        ColumnView_t ColumnAt(std::size_t column) const & {
            return ColumnView_t{ this, column };
        }

        template<class TPredicateFn>
        std::optional<MutableColumnView_t> FindColumn(TPredicateFn&& predicateFn) & {
            return Table::st_FindColumn(*this, std::forward<TPredicateFn>(predicateFn));
        }

        template<class TPredicateFn>
        std::optional<ColumnView_t> FindColumn(TPredicateFn&& predicateFn) const & {
            return Table::st_FindColumn(*this, std::forward<TPredicateFn>(predicateFn));
        }

        RowView_t operator[](Row row) const && = delete;
        ColumnView_t operator[](Column column) const && = delete;
        RowView_t RowAt(std::size_t row) const && = delete;
        ColumnView_t ColumnAt(Column column) const && = delete;
        ColumnView_t ColumnAt(std::size_t column) const && = delete;

        template<class TPredicateFn>
        std::optional<ColumnView_t> FindColumn(TPredicateFn&& predicateFn) const && = delete;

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

            // Сохраняем все столбцы, включая повторяющиеся заголовки для доступа по индексу.
            if constexpr (std::is_same_v<TColumnMetadata, std::wstring>) {
                for (std::size_t i = 0; i < width; ++i) {
                    auto [entry, inserted] = this->indices.emplace(this->columns[i], i);
                    if (!inserted) {
                        entry->second = width;
                    }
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

        template<class TTable, class TPredicateFn>
        static auto st_FindColumn(TTable& table, TPredicateFn&& predicateFn) -> std::optional<decltype(table.ColumnAt(0))> {
            for (std::size_t i = 0; i < table.ColumnCount(); ++i) {
                if (std::invoke(predicateFn, std::as_const(table.columns[i]))) {
                    return table.ColumnAt(i);
                }
            }
            return std::nullopt;
        }

        std::size_t IndexOf(Column column) const {
            if (column.index) {
                return *column.index;
            }
            const auto entry = this->indices.find(column.ResultName());
            if (entry == this->indices.end()) {
                throw std::out_of_range("Missing table column");
            }
            if (entry->second == this->ColumnCount()) {
                throw std::invalid_argument("Ambiguous table column");
            }
            return entry->second;
        }

    private:
        std::vector<TColumnMetadata> columns;

        std::size_t rowCount;
        std::vector<std::wstring> cells;
        std::map<std::wstring, std::size_t, std::less<>> indices;
    };
}