#pragma once
#include <unknwn.h>
#include <winrt/PersonalEventsBuilder.WinRt.enums.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspaceLayout.h>
#include <UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h>

namespace winrt::PersonalEventsBuilder::WinRt::implementation::interop {
    namespace core = ::unitoffice::personaleventsbuilder::core;

    WinRt::enums::RegionId st_ToWinRt(core::enums::RegionId regionId);

    WinRt::IGridLayoutData st_ToWinRt(core::presentation::workspace::GridLayout_t gridLayoutData);
}