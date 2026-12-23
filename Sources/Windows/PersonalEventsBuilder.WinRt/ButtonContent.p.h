#pragma once
#include <unknwn.h>
#undef GetCurrentTime
#include <winrt/PersonalEventsBuilder.WinRt.enums.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>
#include <winrt/Windows.Foundation.h>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct ButtonContent : winrt::implements<ButtonContent, WinRt::IButtonContent> {
        explicit ButtonContent(WinRt::enums::RegionId regionId)
            : regionId{ regionId } {
        }

        WinRt::enums::RegionId Id() const noexcept {
            return this->regionId;
        }

    private:
        WinRt::enums::RegionId regionId;
    };
}