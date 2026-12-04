#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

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

    struct GridLayout : winrt::implements<GridLayout, WinRt::IGridLayout> {
        GridLayout(WinRt::GridSizeParams gridSizeParams, std::vector<WinRt::IGridRegion> regions)
            : gridSizeParams{ gridSizeParams }
            , regions{ winrt::single_threaded_vector(std::move(regions)).GetView() } {
        }

        WinRt::GridSizeParams Extent() const {
            return this->gridSizeParams;
        }

        auto Regions() const {
            return this->regions;
        }

    private:
        WinRt::GridSizeParams gridSizeParams;
        winrt::Windows::Foundation::Collections::IVectorView<WinRt::IGridRegion> regions;
    };
}