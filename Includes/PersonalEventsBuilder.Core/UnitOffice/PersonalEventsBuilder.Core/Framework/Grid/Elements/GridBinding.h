#pragma once
#include "../Geometry/GridArea.h"

#include "GridPresentationParams.h"
#include "GridRangeReference.h"

#include <stdexcept>
#include <concepts>
#include <optional>

namespace unitoffice::personaleventsbuilder::core::framework::grid::elements {
    // Привязка хранит адрес исходной декларации и параметры одного размещения.
    template<typename TElement, typename THorizontal = geometry::GridRange, typename TVertical = geometry::GridRange>
    struct GridBinding {
        const TElement* element{};
        std::optional<int> width;
        std::optional<int> height;
        std::optional<THorizontal> horizontal;
        std::optional<TVertical> vertical;
        GridPresentationParams presentation = this->element ? this->element->GetPresentation() : GridPresentationParams{};

        static constexpr bool deferred = !std::same_as<THorizontal, geometry::GridRange> || !std::same_as<TVertical, geometry::GridRange>;

        constexpr std::optional<GridBinding<TElement>> Resolve(const auto& findAreaFn) const requires deferred {
            const auto resolve = [&]<typename TRange>(const std::optional<TRange>& range) {
                if constexpr (std::same_as<TRange, geometry::GridRange>) {
                    if (range) {
                        range->Validate();
                    }
                    return range;
                } else {
                    return range.value().Resolve(findAreaFn);
                }
            };
            const auto x = resolve(this->horizontal);
            const auto y = resolve(this->vertical);
            if ((this->horizontal && !x) || (this->vertical && !y)) {
                return std::nullopt;
            }
            return GridBinding<TElement>{ this->element, this->width, this->height, x, y, this->presentation };
        }

        constexpr geometry::GridRange Range(bool horizontalAxis, int offset) const requires (!deferred) {
            const auto& range = horizontalAxis ? this->horizontal : this->vertical;
            const auto& size = horizontalAxis ? this->width : this->height;
            if (!this->element || range.has_value() == size.has_value()) {
                throw std::invalid_argument("Expected an element and one range or size per axis");
            }
            const auto result = range ? *range : geometry::GridRange{ offset, *size };
            result.Validate();
            return result;
        }

        constexpr GridBinding Presentation(GridPresentationParams gridPresentationParams) const {
            auto result = *this;
            result.presentation = gridPresentationParams;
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

        template<typename TKey, typename TSource>
        constexpr auto AlignHorizontallyTo(GridRangeReference<true, TKey, TSource> reference) const {
            if (this->width || this->horizontal) {
                throw std::invalid_argument("Grid axis already specified");
            }
            return GridBinding<TElement, decltype(reference), TVertical>{
                this->element, this->width, this->height, reference, this->vertical, this->presentation
            };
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

        template<typename TKey, typename TSource>
        constexpr auto AlignVerticallyTo(GridRangeReference<false, TKey, TSource> reference) const {
            if (this->height || this->vertical) {
                throw std::invalid_argument("Grid axis already specified");
            }
            return GridBinding<TElement, THorizontal, decltype(reference)>{
                this->element, this->width, this->height, this->horizontal, reference, this->presentation
            };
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