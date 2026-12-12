#pragma once
#include "../../Model/EventDraft.h"
#include "../../Enums/RegionId.h"
#include "../../Enums/Placement.h"
#include "../../CandidateRecord.h"
#include "../Grid/GridLayoutData.h"
#include "../Grid/RegionKey.h"

#include <variant>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::forms {
    struct FieldBinding {
        const std::wstring& (*read)(const model::EventDraft&, grid::GroupKey);
        std::wstring& (*write)(model::EventDraft&, grid::GroupKey);
        std::wstring CandidateRecord::*candidate;
        const wchar_t* candidateTitle;
    };

    struct FormFieldDesc {
        std::wstring caption;
        enums::Placement placement;
        FieldBinding fieldBinding;
        bool isReadOnly{};
    };

    struct FormButtonData {
        enums::RegionId id;
    };

    using FormRegionData_t = std::variant<FormFieldDesc, FormButtonData>;
    using FormLayout_t = grid::GridLayoutData<FormRegionData_t, grid::RegionKey>;
}