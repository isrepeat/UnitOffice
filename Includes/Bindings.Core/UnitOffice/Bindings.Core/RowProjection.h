#pragma once
#include "Schema.h"

#include <string_view>
#include <stdexcept>
#include <algorithm>
#include <vector>
#include <span>

namespace unitoffice::bindings::core {
    template<class TRoot, class TValue>
    class RowProjection {
    public:
        template<class... TFields>
        RowProjection(const Schema<TRoot, TFields...>& schema, std::span<const std::wstring_view> headers) {
            // Сопоставляем имена с физическим порядком колонок один раз для всей таблицы.
            for (const auto name : schema.Names()) {
                const auto first = std::find(headers.begin(), headers.end(), name);
                if (first == headers.end()) {
                    throw std::invalid_argument("Missing projection column");
                }
                if (std::find(first + 1, headers.end(), name) != headers.end()) {
                    throw std::invalid_argument("Duplicate projection column");
                }
                auto result = schema.template Resolve<TValue>(name);
                if (std::holds_alternative<BindingError>(result)) {
                    throw std::invalid_argument("Incompatible projection field");
                }
                this->columns.push_back({ static_cast<std::size_t>(first - headers.begin()), std::get<0>(result) });
                this->canImport &= this->columns.back().binding.CanWrite();
                this->width = std::max(this->width, this->columns.back().index + 1);
            }
        }

        std::size_t ColumnIndex(std::size_t fieldIndex) const {
            return this->columns.at(fieldIndex).index;
        }

        bool CanImport() const noexcept {
            return this->canImport;
        }

        TRoot ReadRow(std::span<const TValue> row) const {
            this->CheckWidth(row.size());
            if (!this->canImport) {
                throw std::logic_error("Read-only projection field");
            }
            TRoot root{};
            for (const auto& column : this->columns) {
                if (!column.binding.TryWrite(root, row[column.index])) {
                    throw std::logic_error("Missing projection parent");
                }
            }
            return root;
        }

        void WriteRow(const TRoot& root, std::span<TValue> row) const {
            this->CheckWidth(row.size());
            for (const auto& column : this->columns) {
                row[column.index] = column.binding.Read(root);
            }
        }

    private:
        struct Column {
            std::size_t index;
            Binding<TRoot, TValue> binding;
        };

        bool canImport{ true };
        std::size_t width{};
        std::vector<Column> columns;

        void CheckWidth(std::size_t size) const {
            if (size < this->width) {
                throw std::out_of_range("Projection row is too short");
            }
        }
    };
}