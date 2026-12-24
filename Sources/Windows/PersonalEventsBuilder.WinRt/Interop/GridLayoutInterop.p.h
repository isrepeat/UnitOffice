#pragma once
#include <unknwn.h>
#include <winrt/PersonalEventsBuilder.WinRt.enums.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Layout/GridLayoutTypes.h>
#include <UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h>

namespace winrt::PersonalEventsBuilder::WinRt::implementation::interop {
    namespace core = ::unitoffice::personaleventsbuilder::core;

    WinRt::enums::RegionId ToWinRt(core::enums::RegionId regionId);

    WinRt::IGridLayoutData ToWinRt(core::presentation::layout::GridLayout_t gridLayoutData);
}