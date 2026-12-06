#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <utility>
#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct GridLayoutData : winrt::implements<GridLayoutData, WinRt::IGridLayoutData> {
        GridLayoutData(WinRt::GridArea bounds, std::vector<WinRt::IGridRegion> regions)
            : bounds{ bounds }
            , regions{ winrt::single_threaded_vector(std::move(regions)).GetView() } {
        }

        WinRt::GridArea Bounds() const {
            return this->bounds;
        }

        auto Regions() const {
            return this->regions;
        }

    private:
        WinRt::GridArea bounds;
        winrt::Windows::Foundation::Collections::IVectorView<WinRt::IGridRegion> regions;
    };
}