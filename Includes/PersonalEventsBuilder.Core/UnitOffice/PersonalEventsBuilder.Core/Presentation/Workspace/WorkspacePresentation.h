#pragma once
#include "../Tables/PresentedTable.h"
#include "../Grid/GridLayout.h"

#include <variant>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    class WorkspacePresentation {
    public:
        //
        // Api
        //
        static grid::GridLayout<std::variant<std::monostate, tables::PresentedTable>> st_CreateFormLayout(bool showRightGroup);
        static grid::GridLayout<std::variant<std::monostate, tables::PresentedTable>> st_CreateCandidateLayout(
            unitoffice::excel::core::Table<std::wstring> table
        );
    };
}