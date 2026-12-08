#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <utility>
#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct GridLayoutData : winrt::implements<GridLayoutData, WinRt::IGridLayoutData, WinRt::ILookupScope> {
        GridLayoutData(
            WinRt::GridArea gridBounds,
            WinRt::GridArea contentBounds,
            std::vector<WinRt::IGridRegion> regions,
            std::vector<Windows::Foundation::IReference<WinRt::RegionKey>> keys
        )
            : gridBounds{ gridBounds }
            , contentBounds{ contentBounds }
            , keys{ std::move(keys) }
            , regions{ winrt::single_threaded_vector(std::move(regions)).GetView() } {
        }

        WinRt::GridArea GridBounds() const {
            return this->gridBounds;
        }

        WinRt::GridArea ContentBounds() const {
            return this->contentBounds;
        }

        Windows::Foundation::IReference<WinRt::RegionKey> GetRegionKey(uint32_t index) const {
            if (index >= this->keys.size()) {
                throw winrt::hresult_out_of_bounds();
            }
            return this->keys[index];
        }

        Windows::Foundation::IInspectable Find(const Windows::Foundation::IInspectable& key) const {
            const auto query = key.try_as<Windows::Foundation::IReference<WinRt::RegionKey>>();
            return query ? this->FindRegion(query.Value()) : nullptr;
        }

        WinRt::IGridRegion FindRegion(const WinRt::RegionKey& key) const {
            for (uint32_t index = 0; index < this->keys.size(); ++index) {
                const auto& stored = this->keys[index];
                if (stored && stored.Value() == key) {
                    return this->regions.GetAt(index);
                }
            }
            return nullptr;
        }

        auto Regions() const {
            return this->regions;
        }

    private:
        WinRt::GridArea gridBounds;
        WinRt::GridArea contentBounds;
        std::vector<Windows::Foundation::IReference<WinRt::RegionKey>> keys;
        winrt::Windows::Foundation::Collections::IVectorView<WinRt::IGridRegion> regions;
    };
}