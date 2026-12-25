#pragma once
#include "../Elements/GridBinding.h"
#include "../Elements/GridElement.h"

#include "GridComposition.h"
#include "VisitItems.h"

#include <type_traits>
#include <stdexcept>
#include <utility>
#include <array>
#include <tuple>
#include <span>

namespace unitoffice::personaleventsbuilder::core::framework::grid::composition {
    namespace concepts {
        template<typename T>
        concept IsFixedBinding = requires(const T& binding) {
            requires elements::concepts::IsDerivedFromGridElement<decltype(*binding.element)>;
            requires (!elements::concepts::IsDynamicGridElement<decltype(*binding.element)>);
            binding.Range(true, 0);
        };

        template<typename T>
        concept IsStackItem = IsGridComposition<T> ||
            (elements::concepts::IsDynamicGridElement<T> && std::is_lvalue_reference_v<T>) || requires(const T& item) {
            item.Visit(std::span<const items::GridItemsData>{}, [](const auto&) {});
        } || requires(const T& item) {
            requires elements::concepts::IsDerivedFromGridElement<decltype(*item.element)>;
            requires requires { item.Range(true, 0); } || std::remove_cvref_t<decltype(item)>::deferred;
        };
    } // namespace concepts

    template<bool Horizontal, typename... TItems>
    struct GridStack {
        std::tuple<TItems...> items;

        constexpr auto Resolve(const auto& findAreaFn) const {
            return std::apply([&](const auto&... item) {
                return GridStack<Horizontal, decltype(ResolveItem(item, findAreaFn))...>{
                    { ResolveItem(item, findAreaFn)... }
                };
            }, this->items);
        }

        constexpr explicit GridStack(std::tuple<TItems...> items)
            : items{ std::move(items) } {
            // Для прямых привязок ошибки декларации выявляем сразу, без динамических данных.
            if constexpr ((concepts::IsFixedBinding<TItems> && ...)) {
                std::array<const void*, sizeof...(TItems)> seen{};
                std::size_t count = 0;
                this->VisitChildren({}, geometry::GridGeometry::MissingMeasurement, [&](const geometry::GridGeometry& child) {
                    for (std::size_t index = 0; index < count; ++index) {
                        if (seen[index] == child.element) {
                            throw std::invalid_argument("Duplicate grid element");
                        }
                    }
                    seen[count++] = child.element;
                });
            }
        }

        constexpr geometry::GridGeometry Create(const auto&... inputs) const {
            return this->Arrange(std::array<items::GridItemsData, sizeof...(inputs)>{ inputs... });
        }

        constexpr geometry::GridArea GetArea(const auto& element) const {
            return this->Create().GetArea(element);
        }

        constexpr geometry::GridRange GetHorizontalRange(const auto& element) const {
            return this->GetArea(element).HorizontalRange();
        }

        constexpr geometry::GridRange GetVerticalRange(const auto& element) const {
            return this->GetArea(element).VerticalRange();
        }

        constexpr geometry::GridRange GetHorizontalSpan(const auto& first, const auto& last) const {
            const auto geometry = this->Create();
            return geometry.GetArea(first).HorizontalRange().SpanTo(geometry.GetArea(last).HorizontalRange());
        }

        constexpr geometry::GridRange GetVerticalSpan(const auto& first, const auto& last) const {
            const auto geometry = this->Create();
            return geometry.GetArea(first).VerticalRange().SpanTo(geometry.GetArea(last).VerticalRange());
        }

        constexpr void VisitElements(auto&& visitor) const {
            this->VisitPlacements([&](const auto& element, const auto&) {
                visitor(element);
            });
        }

        constexpr void VisitPlacements(auto&& visitor) const {
            composition::VisitItems(
                this->items,
                {},
                [&](const auto& item) {
                    if constexpr (concepts::IsGridComposition<decltype(item)>) {
                        item.VisitPlacements(visitor);
                    } else {
                        visitor(*item.element, item.presentation);
                    }
                }
            );
        }

        constexpr geometry::GridGeometry Arrange(std::span<const items::GridItemsData> inputs) const {
            return this->Arrange(inputs, geometry::GridGeometry::MissingMeasurement);
        }

        constexpr geometry::GridGeometry Arrange(std::span<const items::GridItemsData> inputs, const auto& measure) const {
            geometry::GridGeometry result;
            result.children.reserve(sizeof...(TItems));
            this->VisitChildren(inputs, measure, [&](geometry::GridGeometry&& child) {
                result.Append(std::move(child));
            });
            return result;
        }

    private:
        constexpr void VisitChildren(std::span<const items::GridItemsData> inputs, const auto& measure, auto&& visitor) const {
            bool first = true;
            int cursor = 0;
            composition::VisitItems(
                this->items,
                inputs,
                [&](const auto& item) {
                    geometry::GridGeometry child;
                    if constexpr (concepts::IsGridComposition<decltype(item)>) {
                        // Вложенный блок переносится целиком, поперечная координата сохраняется.
                        child = item.Arrange(inputs, measure);
                        const auto bounds = child.Bounds();
                        if (!bounds.width || !bounds.height) {
                            return;
                        }
                        child.MoveTo(Horizontal ? cursor : bounds.x, Horizontal ? bounds.y : cursor);
                    } else if constexpr (elements::concepts::IsDynamicGridElement<decltype(*item.element)>) {
                        child.element = item.element;
                        child.area = measure(*item.element);
                        if (!child.area.width || !child.area.height) {
                            return;
                        }
                        if (!first) {
                            child.MoveTo(Horizontal ? cursor : child.area.x, Horizontal ? child.area.y : cursor);
                        }
                    } else {
                        const auto x = item.Range(true, Horizontal ? cursor : 0);
                        const auto y = item.Range(false, Horizontal ? 0 : cursor);
                        child.element = item.element;
                        child.area = { x.offset, y.offset, x.size, y.size };
                    }

                    // Явная привязка может оставить зазор между соседями.
                    const auto bounds = child.Bounds();
                    const auto axis = Horizontal ? bounds.HorizontalRange() : bounds.VerticalRange();
                    if (!first && axis.offset < cursor) {
                        throw std::invalid_argument("Overlapping stack items");
                    }
                    cursor = static_cast<int>(axis.End());
                    first = false;
                    visitor(std::move(child));
                }
            );
        }
    };
}