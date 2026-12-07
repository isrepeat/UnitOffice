#include "EventModeInterop.internal.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation::interop {
    WinRt::EventModeDefinition st_ToWinRt(const ::unitoffice::personaleventsbuilder::core::EventModeDefinition& eventModeDefinition) {
        return {
            winrt::hstring{eventModeDefinition.id.value},
            static_cast<WinRt::enums::EventModeGroup>(eventModeDefinition.group),
            static_cast<WinRt::enums::EventModeSet>(eventModeDefinition.set),
        };
    }
}