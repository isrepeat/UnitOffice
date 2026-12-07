#pragma once
#include <winrt/PersonalEventsBuilder.WinRt.enums.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridLayoutData.h>
#include <UnitOffice/PersonalEventsBuilder.Core/Enums/FormFieldId.h>

namespace winrt::PersonalEventsBuilder::WinRt::implementation::interop {
    namespace core = ::unitoffice::personaleventsbuilder::core;

    WinRt::enums::FormFieldId st_ToWinRt(core::enums::FormFieldId formFieldId);

    template<typename TContent, typename TKey>
    WinRt::IGridLayoutData st_ToWinRt(core::presentation::grid::GridLayoutData<TContent, TKey> gridLayoutData);
}