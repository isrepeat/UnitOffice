#pragma once
#include "Interop/GridLayoutInterop.p.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct WorkspaceLayout : winrt::implements<WorkspaceLayout, WinRt::IWorkspaceLayout> {
        explicit WorkspaceLayout(const interop::core::presentation::workspace::WorkspaceLayout& workspaceLayout)
            : form{ interop::st_ToWinRt(workspaceLayout.form) }
            , candidates{ interop::st_ToWinRt(workspaceLayout.candidates) } {
        }

        WinRt::IGridLayoutData Form() const {
            return this->form;
        }

        WinRt::IGridLayoutData Candidates() const {
            return this->candidates;
        }

    private:
        WinRt::IGridLayoutData form;
        WinRt::IGridLayoutData candidates;
    };
}