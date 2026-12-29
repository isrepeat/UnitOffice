#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../Definitions/Personnel.p.h"

#include <stdexcept>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::search {
    struct CandidateRows {
        using Table_t = excel::core::Table<std::wstring>;
        using Personnel_t = definitions::Personnel;

        static std::vector<data::Personal> Read(const Table_t& source) {
            std::vector<data::Personal> rows(source.RowCount());
            for (std::size_t index = 0; index < rows.size(); ++index) {
                datatransfer::core::Transfer transfer{ Personnel_t::Transfers::ReadCandidate(index) };
                transfer.Bind(Personnel_t::Entities::tbPersonnel, source);
                transfer.Bind(Personnel_t::Entities::candidate, rows[index]);
                transfer.Execute();
            }
            return rows;
        }

        template<typename TVisitorFn>
        static void Visit(enums::RegionId searchField, TVisitorFn visitorFn) {
            if (Personnel_t::SearchFields::person.Contains(searchField)) {
                visitorFn(Personnel_t::Entities::candidate, Personnel_t::Transfers::applyCandidate);
            } else if (Personnel_t::SearchFields::reportAuthor.Contains(searchField)) {
                visitorFn(Personnel_t::Entities::reportingCandidate, Personnel_t::Transfers::applyReportingCandidate);
            } else {
                throw std::invalid_argument("Unknown candidate search field");
            }
        }
    };
}