#pragma once
#include <winrt/PersonalEventsBuilder.WinRt.enums.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Modes/EventModeDefinition.h>

namespace winrt::PersonalEventsBuilder::WinRt::implementation::interop {
    WinRt::EventModeDefinition ToWinRt(const ::unitoffice::personaleventsbuilder::core::EventModeDefinition& eventModeDefinition);
}