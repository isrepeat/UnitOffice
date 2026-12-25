#pragma once
#include "../Geometry/GridArea.h"

#include <stdexcept>
#include <optional>
#include <cstddef>

namespace unitoffice::personaleventsbuilder::core::framework::grid::elements {
    template<bool Horizontal, typename TKey, typename TElement>
    struct GridRangeReference {
        TKey key;
        const TElement* element;
        std::size_t occurrence{};
        bool optional{};

        constexpr GridRangeReference Optional() const {
            auto result = *this;
            result.optional = true;
            return result;
        }

        constexpr std::optional<geometry::GridRange> Resolve(const auto& findAreaFn) const {
            const auto area = findAreaFn(this->key, *this->element, this->occurrence);
            if (!area) {
                if (this->optional) {
                    return std::nullopt;
                }
                throw std::invalid_argument("Missing required grid element");
            }
            const auto range = Horizontal ? area->HorizontalRange() : area->VerticalRange();
            range.Validate();
            return range;
        }
    };
}