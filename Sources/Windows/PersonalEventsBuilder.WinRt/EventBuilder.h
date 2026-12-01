#pragma once
#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>

#include "EventBuilder.g.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct EventBuilder : EventBuilderT<EventBuilder> {
        EventBuilder();
        void SetFormTemplate(
            winrt::array_view<WinRt::FormGroupTemplate const> groups,
            winrt::array_view<WinRt::FormFieldTemplate const> fields
        );
        WinRt::IFormLayout ResolveFormLayout();
        WinRt::ICandidateTable GetCandidateTable();
        WinRt::EventModeDefinition SelectedMode();
        winrt::com_array<WinRt::EventModeDefinition> GetModes();
        void SelectMode(winrt::hstring const& id);
        void AddModesFromJson(winrt::hstring const& json);

        static void LogInfo(winrt::hstring const& message);
        static void LogError(winrt::hstring const& message);
        static bool InitializeLogging(winrt::hstring const& filePath);

        winrt::hstring GetMessage();

    private:
        ::unitoffice::personaleventsbuilder::core::EventBuilder eventBuilder;
        ::unitoffice::personaleventsbuilder::core::FormTemplate formTemplate{{}};
    };
}

namespace winrt::PersonalEventsBuilder::WinRt::factory_implementation {
    struct EventBuilder : EventBuilderT<EventBuilder, implementation::EventBuilder> {
    };
}