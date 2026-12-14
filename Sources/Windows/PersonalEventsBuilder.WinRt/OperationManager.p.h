#pragma once
#include <UnitOffice/PersonalEventsBuilder.Core/Operations/OperationManager.h>

#include "OperationManager.g.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct OperationManager : OperationManagerT<OperationManager> {
        OperationManager();
        winrt::com_array<WinRt::OperationInfo> GetActiveOperations() const;
        void CancelOperation(uint64_t id);
        winrt::event_token Changed(Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler);
        void Changed(winrt::event_token const& token) noexcept;

        ::unitoffice::personaleventsbuilder::core::operations::OperationManager operationManager;

    private:
        winrt::event<Windows::Foundation::EventHandler<Windows::Foundation::IInspectable>> changed;
    };
}

namespace winrt::PersonalEventsBuilder::WinRt::factory_implementation {
    struct OperationManager : OperationManagerT<OperationManager, implementation::OperationManager> {
    };
}