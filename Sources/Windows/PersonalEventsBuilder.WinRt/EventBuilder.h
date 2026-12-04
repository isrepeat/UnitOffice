#pragma once
#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>

#include "EventBuilder.g.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct EventBuilder : EventBuilderT<EventBuilder> {
        EventBuilder();
        void SetFormTemplate(
            winrt::array_view<WinRt::Model::FormGroupTemplate const> groups,
            winrt::array_view<WinRt::Model::FormFieldTemplate const> fields
        );
        WinRt::IGridLayout ResolveFormLayout();
        WinRt::IGridLayout ResolveCandidateLayout();
        bool CanAddAdditionalDocument();
        bool AddAdditionalDocument();
        bool RemoveAdditionalDocument(int documentId);
        WinRt::EventModeDefinition SelectedMode();
        winrt::com_array<WinRt::EventModeDefinition> GetModes();
        void SelectMode(winrt::hstring const& id);

        static void st_LogInfo(winrt::hstring const& message);
        static void st_LogError(winrt::hstring const& message);
        static bool st_InitializeLogging(winrt::hstring const& filePath);

    private:
        ::unitoffice::personaleventsbuilder::core::EventBuilder eventBuilder;
        ::unitoffice::personaleventsbuilder::core::FormTemplate formTemplate{{}};
    };
}

namespace winrt::PersonalEventsBuilder::WinRt::factory_implementation {
    struct EventBuilder : EventBuilderT<EventBuilder, implementation::EventBuilder> {
    };
}