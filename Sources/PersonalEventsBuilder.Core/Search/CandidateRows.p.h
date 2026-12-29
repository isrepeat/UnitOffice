#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../Definitions/Personnel.p.h"

#include <stdexcept>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::search {
    struct CandidateRows {
    private:
        static datatransfer::core::Transfer CreateCandidateTransfer(enums::RegionId searchField, std::size_t index) {
            using Personnel_t = definitions::Personnel;
            if (Personnel_t::SearchFields::person.Contains(searchField)) {
                return datatransfer::core::Transfer{ Personnel_t::Transfers::ApplyCandidate(index) };
            }
            if (Personnel_t::SearchFields::reportAuthor.Contains(searchField)) {
                return datatransfer::core::Transfer{ Personnel_t::Transfers::ApplyReportingCandidate(index) };
            }
            throw std::invalid_argument("Unknown candidate search field");
        }

    public:
        using Table_t = excel::core::Table<std::wstring>;

        static std::vector<data::Values_t> Read(const Table_t& source, enums::RegionId searchField) {
            std::vector<data::Values_t> rows(source.RowCount());
            for (std::size_t index = 0; index < rows.size(); ++index) {
                auto transfer = CreateCandidateTransfer(searchField, index);
                transfer.Bind(definitions::Personnel::Entities::tbPersonnel, source);
                transfer.Bind(definitions::Personnel::Entities::values, rows[index]);
                transfer.Execute();
            }
            return rows;
        }
    };
}