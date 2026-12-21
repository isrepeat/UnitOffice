#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include <string>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    using NativeTable_t = ::unitoffice::excel::core::Table<std::wstring>;
}