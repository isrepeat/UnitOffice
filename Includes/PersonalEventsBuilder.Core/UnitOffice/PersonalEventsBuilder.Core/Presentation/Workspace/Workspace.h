#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../Layout/GroupLayout.h"
#include "../../Modes/EventModeDefinition.h"

#include "WorkspaceLayoutData.h"

#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    class Workspace {
    public:
        explicit Workspace(const EventModeDefinition& eventModeDefinition);

        //
        // Api
        //
        void AddDocument();
        void UpdateCandidates(std::shared_ptr<const excel::core::Table<std::wstring>> data, enums::RegionId searchField);
        WorkspaceLayoutData GetLayoutData() const &;
        WorkspaceLayoutData GetLayoutData() const && = delete;

    private:
        layout::GroupLayout formLayout;
        layout::GroupLayout candidatesTableLayout;
    };
}