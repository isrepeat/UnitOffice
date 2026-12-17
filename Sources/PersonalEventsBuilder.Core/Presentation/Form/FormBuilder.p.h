#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormModel.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"

#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    class FormBuilder {
    public:
        //
        // Api
        //
        static FormLayout_t st_CreateLayout(std::span<const enums::GroupId> groups);
        static void st_AppendDocument(FormLayout_t& layout);
    };
}