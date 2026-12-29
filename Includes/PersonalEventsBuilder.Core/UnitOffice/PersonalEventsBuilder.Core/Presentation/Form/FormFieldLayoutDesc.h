#pragma once
#include "../../Framework/Grid/Elements/GridPresentationParams.h"
#include "../../Framework/Grid/Elements/GridElement.h"
#include "../../Enums/RegionId.h"
#include "../Layout/RegionCreationContext.h"
#include "../Content/FieldContent.h"

#include <cstddef>
#include <memory>

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    template<typename TValue = std::nullptr_t>
    struct FormFieldLayoutDesc : framework::grid::elements::GridElement<FormFieldLayoutDesc<TValue>> {
        bool isReadOnly{};
        const wchar_t* caption{};
        TValue value{};
        enums::RegionId regionId;

        constexpr framework::grid::elements::GridPresentationParams crtp_DefaultPresentation() const {
            return {
                .showBackgroundGridLines = false,
            };
        }

        std::shared_ptr<content::FieldContent> CreateContent(const layout::RegionCreationContext& regionCreationContext) const {
            return std::make_shared<content::FieldContent>(*this, regionCreationContext.placement);
        }
    };
}