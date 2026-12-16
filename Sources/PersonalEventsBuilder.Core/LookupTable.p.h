#pragma once
#include <UnitOffice/Bindings.Core/Path.h>
#include <UnitOffice/Excel.Core/Table.h>

#include "UnitOffice/PersonalEventsBuilder.Core/CandidateRecord.h"

#include <string_view>
#include <functional>
#include <stdexcept>
#include <optional>
#include <utility>
#include <span>
#include <memory>

namespace unitoffice::personaleventsbuilder::core {
    class LookupTable {
    public:
        struct Column {
            std::wstring_view header;
            std::wstring& (*member)(CandidateRecord&);
        };

        template<auto... Members>
        static consteval Column st_Column(std::wstring_view header) {
            return { header, [](CandidateRecord& candidateRecord) -> std::wstring& {
                return bindings::core::path<Members...>().Get(candidateRecord);
            } };
        }

        using EnrichFn_t = std::function<void(CandidateRecord&)>;

        LookupTable(
            std::shared_ptr<const excel::core::Table<std::wstring>> table,
            std::span<const Column> columns,
            EnrichFn_t enrichFn
        )
            : table{ std::move(table) }
            , enrichFn{ std::move(enrichFn) } {
            if (columns.empty()) {
                throw std::invalid_argument("Missing lookup columns");
            }
            for (const auto& column : columns) {
                this->bindings.push_back({ this->GetColumnIndex(column.header), column.member });
            }
        }

        const excel::core::Table<std::wstring>& GetTable() const noexcept {
            return *this->table;
        }

        const std::wstring& GetFullName(excel::core::Table<std::wstring>::RowView_t row) const noexcept {
            // Первое поле схемы содержит полное имя или название для поиска.
            return row[this->bindings.front().index];
        }

        CandidateRecord GetCandidate(std::size_t index) const {
            const auto row = this->table->RowAt(index);
            CandidateRecord candidateRecord;
            for (const auto& binding : this->bindings) {
                binding.member(candidateRecord) = row[binding.index];
            }
            if (this->enrichFn) {
                this->enrichFn(candidateRecord);
            }
            return candidateRecord;
        }

    private:
        std::size_t GetColumnIndex(std::wstring_view header) const {
            std::optional<std::size_t> columnIndex;
            for (std::size_t index = 0; index < this->table->ColumnCount(); ++index) {
                if (this->table->ColumnAt(index).Metadata() != header) {
                    continue;
                }
                if (columnIndex) {
                    throw std::invalid_argument("Duplicate lookup column");
                }
                columnIndex = index;
            }
            if (!columnIndex) {
                throw std::invalid_argument("Missing lookup column");
            }
            return *columnIndex;
        }

    private:
        struct Binding {
            std::size_t index;
            std::wstring& (*member)(CandidateRecord&);
        };

        std::shared_ptr<const excel::core::Table<std::wstring>> table;
        EnrichFn_t enrichFn;

        std::vector<Binding> bindings;
    };
}