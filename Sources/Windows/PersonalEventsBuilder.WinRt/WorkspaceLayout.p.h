#pragma once
#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspaceLayoutData.h>

#include "Interop/GridLayoutInterop.p.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct WorkspaceLayout : winrt::implements<WorkspaceLayout, WinRt::IWorkspaceLayout> {
        explicit WorkspaceLayout(const interop::core::presentation::workspace::WorkspaceLayoutData& workspaceLayoutData)
            : formLayout{ interop::ToWinRt(workspaceLayoutData.formLayout) }
            , candidatesTableLayout{ interop::ToWinRt(workspaceLayoutData.candidatesTableLayout) } {
        }

        WinRt::IGridLayoutData Form() const {
            return this->formLayout;
        }

        WinRt::IGridLayoutData Candidates() const {
            return this->candidatesTableLayout;
        }

    private:
        WinRt::IGridLayoutData formLayout;
        WinRt::IGridLayoutData candidatesTableLayout;
    };
}