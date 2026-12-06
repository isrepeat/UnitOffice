#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <utility>
#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct GridLayoutData : winrt::implements<GridLayoutData, WinRt::IGridLayoutData> {
        GridLayoutData(WinRt::GridSizeParams gridSizeParams, std::vector<WinRt::IGridRegion> regions)
            : gridSizeParams{ gridSizeParams }
            , regions{ winrt::single_threaded_vector(std::move(regions)).GetView() } {
        }

        WinRt::GridSizeParams Size() const {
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