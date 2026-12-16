#pragma once
#include <UnitOffice/Reflaction.Core/Projections/IndexedProjection.h>
#include <UnitOffice/Excel.Core/Table.h>

#include "UnitOffice/PersonalEventsBuilder.Core/CandidateRecord.h"

#include <string_view>
#include <functional>
#include <stdexcept>
#include <utility>
#include <memory>
#include <vector>

namespace unitoffice::personaleventsbuilder::core {
    class LookupTable {
    public:
        using EnrichFn_t = std::function<void(CandidateRecord&)>;

        template<class... TFields>
        LookupTable(
            std::shared_ptr<const excel::core::Table<std::wstring>> table,
            const reflaction::core::Schema<CandidateRecord, TFields...>& schema,
            EnrichFn_t enrichFn
        )
            : table{ std::move(table) }
            , enrichFn{ std::move(enrichFn) }
            , projection{ schema, LookupTable::st_Headers(*this->table) } {
            if (!this->projection.CanRead()) {
                throw std::invalid_argument("Read-only candidate field");
            }
        }

        const excel::core::Table<std::wstring>& GetTable() const noexcept {
            return *this->table;
        }

        const std::wstring& GetFullName(excel::core::Table<std::wstring>::RowView_t row) const noexcept {
            // Первое поле схемы содержит полное имя или название для поиска.
            return row[this->projection.Index(0)];
        }

        CandidateRecord GetCandidate(std::size_t index) const {
            auto candidateRecord = this->projection.Read(this->table->RowAt(index));
            if (this->enrichFn) {
                this->enrichFn(candidateRecord);
            }
            return candidateRecord;
        }

    private:
        static std::vector<std::wstring_view> st_Headers(const excel::core::Table<std::wstring>& table) {
            std::vector<std::wstring_view> headers;
            for (std::size_t index = 0; index < table.ColumnCount(); ++index) {
                headers.push_back(table.ColumnAt(index).Metadata());
            }
            return headers;
        }

    private:
        std::shared_ptr<const excel::core::Table<std::wstring>> table;
        EnrichFn_t enrichFn;

        reflaction::core::projections::IndexedProjection<CandidateRecord, std::wstring> projection;
    };
}