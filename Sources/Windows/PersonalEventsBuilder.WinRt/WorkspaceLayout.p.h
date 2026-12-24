#pragma once
#include "Interop/GridLayoutInterop.p.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct WorkspaceLayout : winrt::implements<WorkspaceLayout, WinRt::IWorkspaceLayout> {
        explicit WorkspaceLayout(const interop::core::presentation::workspace::WorkspaceLayout& workspaceLayout)
            : formLayout{ interop::ToWinRt(workspaceLayout.formLayout) }
            , candidatesTableLayout{ interop::ToWinRt(workspaceLayout.candidatesTableLayout) } {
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