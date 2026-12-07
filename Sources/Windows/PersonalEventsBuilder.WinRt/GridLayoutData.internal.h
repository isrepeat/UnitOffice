#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <utility>
#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct GridLayoutData : winrt::implements<GridLayoutData, WinRt::IGridLayoutData> {
        GridLayoutData(WinRt::GridArea gridBounds, WinRt::GridArea contentBounds, std::vector<WinRt::IGridRegion> regions)
            : gridBounds{ gridBounds }
            , contentBounds{ contentBounds }
            , regions{ winrt::single_threaded_vector(std::move(regions)).GetView() } {
        }

        WinRt::GridArea GridBounds() const {
            return this->gridBounds;
        }

        WinRt::GridArea ContentBounds() const {
            return this->contentBounds;
        }

        auto Regions() const {
            return this->regions;
        }

    private:
        WinRt::GridArea gridBounds;
        WinRt::GridArea contentBounds;
        winrt::Windows::Foundation::Collections::IVectorView<WinRt::IGridRegion> regions;
    };
}