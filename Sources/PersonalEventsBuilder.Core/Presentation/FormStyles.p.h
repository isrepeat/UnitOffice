#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Style/StyleResolver.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"
#include "Form/FormButtonLayoutDesc.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation {
    template<>
    struct style::StyleTraits<form::FormFieldLayoutDesc> {
        static constexpr style::Style defaults{ .width = 1, .height = 3 };
    };

    template<>
    struct style::StyleTraits<form::FormButtonLayoutDesc> {
        static constexpr style::Style defaults{ .width = 1, .height = 1 };
    };
}