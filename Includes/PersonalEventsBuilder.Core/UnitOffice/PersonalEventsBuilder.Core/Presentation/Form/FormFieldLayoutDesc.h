#pragma once
#include "../../Framework/Grid/Elements/GridPresentationParams.h"
#include "../../Framework/Grid/Elements/GridElement.h"
#include "../../Enums/RegionId.h"
#include "../../Enums/ValueId.h"

#include <memory>

namespace unitoffice::personaleventsbuilder::core::presentation::content {
    class FieldContent;
}

namespace unitoffice::personaleventsbuilder::core::presentation::layout {
    struct RegionCreationContext;
}

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    struct FormFieldLayoutDesc : framework::grid::elements::GridElement<FormFieldLayoutDesc> {
        bool isReadOnly{};
        const wchar_t* caption{};
        enums::ValueId valueId{};
        enums::RegionId regionId;

        constexpr framework::grid::elements::GridPresentationParams crtp_DefaultPresentation() const {
            return {
                .showBackgroundGridLines = false,
            };
        }

        std::shared_ptr<content::FieldContent> CreateContent(const layout::RegionCreationContext& regionCreationContext) const;
    };
}