#pragma once
#include "../../Enums/GroupId.h"
#include "../Forms/FormModel.h"

#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    class WorkspacePresentation {
    public:
        //
        // Api
        //
        static forms::FormLayout_t st_CreateFormLayout(std::span<const enums::GroupId> groups);
        static void st_AppendDocument(forms::FormLayout_t& layout);
    };
}