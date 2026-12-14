#pragma once
#include <UnitOffice/PersonalEventsBuilder.Core/Udk/OperationManager.h>

#include "OperationManager.g.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct OperationManager : OperationManagerT<OperationManager> {
        OperationManager();
        winrt::com_array<WinRt::OperationInfo> GetActiveOperations() const;
        double LastDuration() const noexcept;
        bool LastFailed() const noexcept;
        void CancelOperation(uint64_t id);
        winrt::event_token Changed(Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler);
        void Changed(winrt::event_token const& token) noexcept;

        ::unitoffice::personaleventsbuilder::core::udk::OperationManager operationManager;

    private:
        winrt::event<Windows::Foundation::EventHandler<Windows::Foundation::IInspectable>> changed;
    };
}

namespace winrt::PersonalEventsBuilder::WinRt::factory_implementation {
    struct OperationManager : OperationManagerT<OperationManager, implementation::OperationManager> {
    };
}