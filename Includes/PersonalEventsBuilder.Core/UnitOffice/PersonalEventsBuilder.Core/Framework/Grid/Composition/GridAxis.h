#pragma once
#include "../Geometry/GridRange.h"

#include "VisitItems.h"

#include <stdexcept>
#include <optional>
#include <cstddef>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core::framework::grid::composition {
    template<bool Horizontal, typename... TItems>
    struct GridAxis {
        static constexpr bool horizontal = Horizontal;
        std::tuple<TItems...> items;

        constexpr auto Resolve(const auto& findAreaFn) const {
            return std::apply([&](const auto&... item) {
                return GridAxis<Horizontal, decltype(ResolveItem(item, findAreaFn))...>{
                    { ResolveItem(item, findAreaFn)... }
                };
            }, this->items);
        }

        template<typename TVisitor>
        constexpr void VisitTracks(std::span<const items::GridItemsData> inputs, TVisitor&& visitor) const {
            bool first = true;
            int cursor = 0;
            composition::VisitItems(
                this->items,
                inputs,
                [&](const auto& binding) {
                    const auto range = binding.Range(Horizontal, cursor);
                    if (!first && range.offset < cursor) {
                        throw std::invalid_argument("Overlapping or unordered grid tracks");
                    }
                    visitor(*binding.element, range);
                    cursor = static_cast<int>(range.End());
                    first = false;
                }
            );
        }

        constexpr geometry::GridRange GetRange(const auto& element, std::size_t occurrence = 0) const {
            std::optional<geometry::GridRange> result;
            this->VisitTracks({}, [&](const auto& track, geometry::GridRange range) {
                if (static_cast<const void*>(&track) == &element && !result) {
                    if (occurrence == 0) {
                        result = range;
                    } else {
                        --occurrence;
                    }
                }
            });
            if (!result) {
                throw std::invalid_argument("Unknown grid track");
            }
            return *result;
        }
    };
}