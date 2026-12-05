#pragma once
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <utility>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct GridRegion : winrt::implements<GridRegion, WinRt::IGridRegion> {
        GridRegion(WinRt::GridArea gridArea, winrt::Windows::Foundation::IInspectable content)
            : gridArea{ gridArea }
            , content{ std::move(content) } {
        }

        WinRt::GridArea Bounds() const {
            return this->gridArea;
        }

        winrt::Windows::Foundation::IInspectable Content() const {
            return this->content;
        }

    private:
        WinRt::GridArea gridArea;
        winrt::Windows::Foundation::IInspectable content;
    };
}