#pragma once
#include "../Geometry/GridArea.h"

#include <stdexcept>
#include <concepts>
#include <optional>

namespace unitoffice::personaleventsbuilder::core::framework::grid::elements {
    // Привязка хранит адрес исходной декларации и параметры одного размещения.
    template<typename TElement>
    struct GridBinding {
        const TElement* element;
        std::optional<int> width;
        std::optional<int> height;
        std::optional<geometry::GridRange> horizontal;
        std::optional<geometry::GridRange> vertical;

        constexpr geometry::GridRange Range(bool horizontalAxis, int offset) const {
            const auto& range = horizontalAxis ? this->horizontal : this->vertical;
            const auto& size = horizontalAxis ? this->width : this->height;
            if (!this->element || range.has_value() == size.has_value()) {
                throw std::invalid_argument("Expected an element and one range or size per axis");
            }
            const auto result = range ? *range : geometry::GridRange{ offset, *size };
            result.Validate();
            return result;
        }

        constexpr GridBinding Width(int value) const {
            if (this->horizontal || this->width) {
                throw std::invalid_argument("Grid axis already specified");
            }
            auto result = *this;
            result.width = value;
            return result;
        }

        constexpr GridBinding Height(int value) const {
            if (this->vertical || this->height) {
                throw std::invalid_argument("Grid axis already specified");
            }
            auto result = *this;
            result.height = value;
            return result;
        }

        template<std::same_as<geometry::GridArea> TArea>
        constexpr GridBinding AlignHorizontallyTo(TArea area) const {
            return this->AlignHorizontallyTo(area.HorizontalRange());
        }

        constexpr GridBinding AlignHorizontallyTo(geometry::GridRange gridRange) const {
            if (this->width || this->horizontal) {
                throw std::invalid_argument("Grid axis already specified");
            }
            auto result = *this;
            result.horizontal = gridRange;
            return result;
        }

        template<std::same_as<geometry::GridArea> TArea>
        constexpr GridBinding AlignVerticallyTo(TArea area) const {
            return this->AlignVerticallyTo(area.VerticalRange());
        }

        constexpr GridBinding AlignVerticallyTo(geometry::GridRange gridRange) const {
            if (this->height || this->vertical) {
                throw std::invalid_argument("Grid axis already specified");
            }
            auto result = *this;
            result.vertical = gridRange;
            return result;
        }
    };
}