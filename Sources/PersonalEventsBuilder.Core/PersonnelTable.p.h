#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "UnitOffice/PersonalEventsBuilder.Core/CandidateRecord.h"

#include <string_view>
#include <stdexcept>
#include <optional>
#include <utility>
#include <format>
#include <memory>

namespace unitoffice::personaleventsbuilder::core {
    class PersonnelTable {
    public:
        explicit PersonnelTable(std::shared_ptr<const excel::core::Table<std::wstring>> table)
            : table{ std::move(table) }
            , fullNameIndex{ this->GetColumnIndex(st_fullName) }
            , rankIndex{ this->GetColumnIndex(st_rank) }
            , taxIdIndex{ this->GetColumnIndex(st_taxId) }
            , positionCodeIndex{ this->GetColumnIndex(st_positionCode) }
            , positionTitleIndex{ this->GetColumnIndex(st_positionTitle) } {
        }

        //
        // Api
        //
        const excel::core::Table<std::wstring>& GetTable() const noexcept {
            return *this->table;
        }

        const std::wstring& GetFullName(excel::core::Table<std::wstring>::RowView_t row) const noexcept {
            return row[this->fullNameIndex];
        }

        CandidateRecord GetCandidate(std::size_t index) const {
            const auto row = this->table->RowAt(index);
            return {
                .name = this->GetFullName(row),
                .rank = row[this->rankIndex],
                .taxId = row[this->taxIdIndex],
                .positionCode = row[this->positionCodeIndex],
                .positionTitle = row[this->positionTitleIndex],
            };
        }

        static std::wstring st_GetSql() {
            return std::format(
                L"SELECT [{0}], [{1}], [{2}], [{3}], [{4}] FROM [ОС$] ORDER BY [{0}], [{2}]",
                st_fullName,
                st_rank,
                st_taxId,
                st_positionCode,
                st_positionTitle
            );
        }

    private:
        std::size_t GetColumnIndex(std::wstring_view header) const {
            std::optional<std::size_t> columnIndex;
            for (std::size_t index = 0; index < this->table->ColumnCount(); ++index) {
                if (this->table->ColumnAt(index).Metadata() != header) {
                    continue;
                }
                if (columnIndex) {
                    throw std::invalid_argument("Duplicate personnel column");
                }
                columnIndex = index;
            }
            if (!columnIndex) {
                throw std::invalid_argument("Missing personnel column");
            }
            return *columnIndex;
        }

    private:
        static constexpr std::wstring_view st_fullName = L"Прізвище, ім’я, по батькові";
        static constexpr std::wstring_view st_rank = L"Військове звання фактично";
        static constexpr std::wstring_view st_taxId = L"ІПН";
        static constexpr std::wstring_view st_positionCode = L"Код посади";
        static constexpr std::wstring_view st_positionTitle = L"Посада";

        std::shared_ptr<const excel::core::Table<std::wstring>> table;
        std::size_t fullNameIndex;
        std::size_t rankIndex;
        std::size_t taxIdIndex;
        std::size_t positionCodeIndex;
        std::size_t positionTitleIndex;
    };
}