#pragma once
#include "../Elements/GridRangeReference.h"
#include "../Geometry/GridArea.h"

#include <stdexcept>
#include <optional>
#include <cstddef>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core::framework::grid::groups {
    template<class TKey, class... TGroups>
    struct GridGroupComposition {
        // Храним композиции по значению, включая временные строки и колонки.
        std::tuple<TGroups...> groups;
        geometry::GridArea contentBounds{};

        constexpr const auto& Primary() const & {
            return std::get<0>(this->groups);
        }

        constexpr auto GetHorizontalRange(const auto& element) const {
            return this->Reference<true>(element, std::nullopt, 0);
        }

        constexpr auto GetHorizontalRange(const TKey& key, const auto& element, std::size_t occurrence = 0) const {
            return this->Reference<true>(element, key, occurrence);
        }

        constexpr auto GetVerticalRange(const auto& element) const {
            return this->Reference<false>(element, std::nullopt, 0);
        }

        constexpr auto GetVerticalRange(const TKey& key, const auto& element, std::size_t occurrence = 0) const {
            return this->Reference<false>(element, key, occurrence);
        }

        template<class TVisitorFn>
        constexpr void Visit(const TKey& key, TVisitorFn&& visitorFn) const {
            const auto visitFn = [&](const auto&... groups) {
                return ((groups.key == key && (visitorFn(groups), true)) || ...);
            };
            if (!std::apply(visitFn, this->groups)) {
                throw std::invalid_argument("Unknown grid group");
            }
        }
    private:
        template<bool Horizontal, typename TElement>
        constexpr auto Reference(const TElement& element, std::optional<TKey> key, std::size_t occurrence) const {
            std::optional<TKey> found;
            const auto inspect = [&](const auto& group) {
                if (key && *key != group.key) {
                    return;
                }
                group.composition.VisitElements([&](const auto& candidate) {
                    if (static_cast<const void*>(&candidate) == &element) {
                        if (found) {
                            throw std::invalid_argument("Ambiguous grid element reference");
                        }
                        found = group.key;
                    }
                });
            };
            std::apply([&](const auto&... group) { (inspect(group), ...); }, this->groups);
            if (!found) {
                throw std::invalid_argument("Unknown grid element reference");
            }
            return elements::GridRangeReference<Horizontal, TKey, TElement>{ *found, &element, occurrence };
        }
    };
}