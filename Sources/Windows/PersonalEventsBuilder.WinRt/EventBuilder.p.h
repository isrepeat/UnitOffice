#pragma once
#include <unknwn.h>

#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>

#include "EventBuilder.g.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct EventBuilder : EventBuilderT<EventBuilder> {
        EventBuilder(WinRt::Udk::Operations::OperationManager const& operationManager, WinRt::ResourceLookupFn const& resourceLookupFn);
        winrt::event_token PreviewChanged(Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler);
        void PreviewChanged(winrt::event_token const& token) noexcept;
        bool HasPreview() const;
        Windows::Foundation::IAsyncOperation<winrt::hstring> RenderPreviewAsync(winrt::hstring directory, bool reload);
        Windows::Foundation::IAsyncOperation<bool> LoadSourcesAsync();
        Windows::Foundation::IAsyncOperation<bool> SearchCandidatesAsync(WinRt::enums::RegionId searchField, winrt::hstring text);
        WinRt::IGridLayoutData GetCandidateLayout();
        WinRt::IWorkspaceLayout GetWorkspaceLayout();
        void ApplyCandidate(uint32_t index);
        WinRt::IGridLayoutData AddDocument();
        WinRt::EventModeDefinition SelectedMode();
        winrt::com_array<WinRt::EventModeDefinition> GetModes();
        void SelectMode(winrt::hstring const& id);

        static void st_LogInfo(winrt::hstring const& message);
        static void st_LogError(winrt::hstring const& message);
        static bool st_InitializeLogging(winrt::hstring const& filePath);

    private:
        WinRt::Udk::Operations::OperationManager operationManager;
        ::unitoffice::personaleventsbuilder::core::EventBuilder eventBuilder;
        ::unitoffice::personaleventsbuilder::core::data::ValueStore::SubscriptionToken_t previewSubscription;
        winrt::event<Windows::Foundation::EventHandler<Windows::Foundation::IInspectable>> previewChanged;
    };
}

namespace winrt::PersonalEventsBuilder::WinRt::factory_implementation {
    struct EventBuilder : EventBuilderT<EventBuilder, implementation::EventBuilder> {
    };
}