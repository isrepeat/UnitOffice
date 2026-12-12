#pragma once
#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>

#include "EventBuilder.g.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct EventBuilder : EventBuilderT<EventBuilder> {
        EventBuilder();
        WinRt::IGridLayoutData GetFormLayout();
        WinRt::IGridLayoutData AddDocument();
        winrt::hstring GetFieldValue(winrt::hstring const& mode, WinRt::RegionKey const& regionKey);
        void SetFieldValue(winrt::hstring const& mode, WinRt::RegionKey const& regionKey, winrt::hstring const& value);
        void ApplyCandidate(int32_t index);
        WinRt::IGridLayoutData GetCandidateLayout();
        WinRt::EventModeDefinition SelectedMode();
        winrt::com_array<WinRt::EventModeDefinition> GetModes();
        void SelectMode(winrt::hstring const& id);

        static void st_LogInfo(winrt::hstring const& message);
        static void st_LogError(winrt::hstring const& message);
        static bool st_InitializeLogging(winrt::hstring const& filePath);

    private:
        ::unitoffice::personaleventsbuilder::core::EventBuilder eventBuilder;
    };
}

namespace winrt::PersonalEventsBuilder::WinRt::factory_implementation {
    struct EventBuilder : EventBuilderT<EventBuilder, implementation::EventBuilder> {
    };
}