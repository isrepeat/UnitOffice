#pragma once
#include "../../Enums/CandidateRegionId.h"
#include "../../Enums/FormGroupId.h"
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
        static forms::FormLayout_t st_CreateFormLayout(std::span<const enums::FormGroupId> groups);
        static grid::GridLayoutData<std::variant<std::monostate, tables::PresentedTable>, enums::CandidateRegionId> st_CreateCandidateLayout(
            const forms::FormLayout_t& formLayout,
            std::span<const enums::FormGroupId> formGroups,
            std::span<const tables::CandidateRecord> candidates
        );
    };
}