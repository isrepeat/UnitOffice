#pragma once
#include <winrt/PersonalEventsBuilder.WinRt.enums.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridLayout.h>
#include <UnitOffice/PersonalEventsBuilder.Core/Enums/FormFieldId.h>

namespace winrt::PersonalEventsBuilder::WinRt::implementation::interop {
    namespace core = ::unitoffice::personaleventsbuilder::core;

    WinRt::enums::FormFieldId st_ToWinRt(core::enums::FormFieldId formFieldId);

    template<typename TContent>
    WinRt::IGridLayout st_ToWinRt(core::presentation::grid::GridLayout<TContent> gridLayout);
}