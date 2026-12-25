#pragma once
#include "../Geometry/GridGeometry.h"

#include "Items/GridItemsData.h"

#include <concepts>
#include <span>

namespace unitoffice::personaleventsbuilder::core::framework::grid::composition {
    namespace concepts {
        template<typename T>
        concept IsGridComposition = requires(const T& composition, std::span<const items::GridItemsData> inputs) {
            { composition.Create() } -> std::same_as<geometry::GridGeometry>;
            { composition.Arrange(inputs) } -> std::same_as<geometry::GridGeometry>;
            { composition.Arrange(inputs, geometry::GridGeometry::MissingMeasurement) } -> std::same_as<geometry::GridGeometry>;
            { composition.VisitPlacements([](const auto&, const auto&) {}) } -> std::same_as<void>;
            { composition.VisitElements([](const auto&) {}) } -> std::same_as<void>;
        };
    }
}