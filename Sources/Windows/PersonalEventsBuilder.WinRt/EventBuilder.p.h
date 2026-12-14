#pragma once
#include <unknwn.h>

#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>

#include "EventBuilder.g.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct EventBuilder : EventBuilderT<EventBuilder> {
        EventBuilder(winrt::hstring const& personnelPath, WinRt::OperationManager const& operationManager);
        WinRt::IGridLayoutData GetFormLayout();
        WinRt::IGridLayoutData AddDocument();
        Windows::Foundation::IAsyncOperation<bool> LoadSourcesAsync();
        Windows::Foundation::IAsyncAction ConfirmFieldAsync(WinRt::IFormField field);
        winrt::event_token CandidatesChanged(Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler);
        void CandidatesChanged(winrt::event_token const& token) noexcept;
        void ApplyCandidate(int32_t index);
        WinRt::IGridLayoutData GetCandidateLayout();
        WinRt::EventModeDefinition SelectedMode();
        winrt::com_array<WinRt::EventModeDefinition> GetModes();
        void SelectMode(winrt::hstring const& id);

        static void st_LogInfo(winrt::hstring const& message);
        static void st_LogError(winrt::hstring const& message);
        static bool st_InitializeLogging(winrt::hstring const& filePath);

    private:
        bool loadingSources{};
        WinRt::OperationManager operationManager;

        ::unitoffice::personaleventsbuilder::core::EventBuilder eventBuilder;
        winrt::event<Windows::Foundation::EventHandler<Windows::Foundation::IInspectable>> candidatesChanged;
    };
}

namespace winrt::PersonalEventsBuilder::WinRt::factory_implementation {
    struct EventBuilder : EventBuilderT<EventBuilder, implementation::EventBuilder> {
    };
}