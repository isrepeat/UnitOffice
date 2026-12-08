#pragma once
#include "../../Enums/GroupId.h"
#include "../Tables/CandidateRecord.h"
#include "../Tables/PresentedTable.h"
#include "../Forms/FormModel.h"

#include <variant>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    class WorkspacePresentation {
    public:
        //
        // Api
        //
        static forms::FormLayout_t st_CreateFormLayout(std::span<const enums::GroupId> groups);
        static grid::GridLayoutData<std::variant<std::monostate, tables::PresentedTable>, grid::RegionKey> st_CreateCandidateLayout(
            const forms::FormLayout_t& formLayout,
            std::span<const enums::GroupId> formGroups,
            std::span<const tables::CandidateRecord> candidates
        );
    };
}