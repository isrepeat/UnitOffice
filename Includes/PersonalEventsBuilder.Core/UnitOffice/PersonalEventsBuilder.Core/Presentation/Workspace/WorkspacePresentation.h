#pragma once
#include "../../Enums/FormGroupId.h"
#include "../Tables/CandidateRecord.h"
#include "../Tables/PresentedTable.h"
#include "../Forms/FormLayout.h"

#include <variant>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    class WorkspacePresentation {
    public:
        //
        // Api
        //
        static forms::FormLayout st_CreateFormLayout(std::span<const enums::FormGroupId> groups);
        static grid::GridLayoutData<std::variant<std::monostate, tables::PresentedTable>> st_CreateCandidateLayout(
            const forms::FormLayout& formLayout,
            std::span<const enums::FormGroupId> formGroups,
            std::span<const tables::CandidateRecord> candidates
        );
    };
}