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
        GridLayout(WinRt::GridExtent gridExtent, std::vector<WinRt::IGridRegion> regions)
            : gridExtent{ gridExtent }
            , regions{ winrt::single_threaded_vector(std::move(regions)).GetView() } {
        }

        WinRt::GridExtent Extent() const {
            return this->gridExtent;
        }

        auto Regions() const {
            return this->regions;
        }

    private:
        WinRt::GridExtent gridExtent;
        winrt::Windows::Foundation::Collections::IVectorView<WinRt::IGridRegion> regions;
    };
}