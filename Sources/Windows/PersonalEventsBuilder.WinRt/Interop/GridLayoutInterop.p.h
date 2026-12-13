#pragma once
#include <unknwn.h>
#include <winrt/PersonalEventsBuilder.WinRt.enums.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridLayoutData.h>
#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/RegionKey.h>
#include <UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h>

namespace winrt::PersonalEventsBuilder::WinRt::implementation::interop {
    namespace core = ::unitoffice::personaleventsbuilder::core;

    WinRt::enums::RegionId st_ToWinRt(core::enums::RegionId regionId);

    template<typename TData>
    WinRt::IGridLayoutData st_ToWinRt(core::presentation::grid::GridLayoutData<TData, core::presentation::grid::RegionKey> gridLayoutData);
}