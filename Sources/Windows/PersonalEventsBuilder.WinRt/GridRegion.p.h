#pragma once
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <utility>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct GridRegion : winrt::implements<GridRegion, WinRt::IGridRegion> {
        GridRegion(
            WinRt::GridArea gridArea,
            winrt::Windows::Foundation::IInspectable content,
            WinRt::GridPresentationParams gridPresentationParams = {
                .ShowBackgroundGridLines = true,
                .IsEnabled = true,
            }
        )
            : gridArea{ gridArea }
            , content{ std::move(content) }
            , gridPresentationParams{ gridPresentationParams } {
        }

        WinRt::GridArea Bounds() const {
            return this->gridArea;
        }

        winrt::Windows::Foundation::IInspectable Content() const {
            return this->content;
        }

        WinRt::GridPresentationParams Presentation() const {
            return this->gridPresentationParams;
        }

    private:
        WinRt::GridArea gridArea;
        winrt::Windows::Foundation::IInspectable content;
        WinRt::GridPresentationParams gridPresentationParams;
    };
}