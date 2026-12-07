#pragma once
#include <winrt/PersonalEventsBuilder.WinRt.enums.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/EventModeCatalog.h>

namespace winrt::PersonalEventsBuilder::WinRt::implementation::interop {
    WinRt::EventModeDefinition st_ToWinRt(const ::unitoffice::personaleventsbuilder::core::EventModeDefinition& eventModeDefinition);
}