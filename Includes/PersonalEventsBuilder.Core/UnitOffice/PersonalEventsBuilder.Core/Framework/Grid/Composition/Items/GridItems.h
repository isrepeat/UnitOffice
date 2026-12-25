#pragma once
#include "GridItemsSource.h"

#include <string_view>
#include <stdexcept>
#include <optional>
#include <cstddef>
#include <utility>
#include <variant>
#include <array>
#include <span>

namespace unitoffice::personaleventsbuilder::core::framework::grid::composition::items {
    template<typename TItem, std::size_t N = 0>
    struct GridItems {
        using Selector_t = std::variant<std::size_t, std::wstring_view>;
        using Override_t = std::pair<Selector_t, TItem>;

        std::optional<GridItemsSource> itemsSource;
        std::size_t itemCount;
        TItem itemTemplate;
        std::array<Override_t, N> templateOverrides{};

        constexpr auto At(std::size_t index, TItem replacement) const {
            return this->Append(index, replacement, std::make_index_sequence<N>{});
        }

        constexpr auto ForKey(std::wstring_view key, TItem replacement) const {
            if (!this->itemsSource) {
                throw std::invalid_argument("Keyed items require a data source");
            }
            return this->Append(key, replacement, std::make_index_sequence<N>{});
        }

        template<typename TVisitor>
        constexpr void Visit(std::span<const GridItemsData> inputs, TVisitor&& visitor) const {
            const auto input = this->itemsSource ? GridItemsData::Find(inputs, this->itemsSource->id) : GridItemsData{ 0, this->itemCount };
            for (std::size_t index = 0; index < input.count; ++index) {
                const auto* selected = &this->itemTemplate;
                for (const auto& [selector, replacement] : this->templateOverrides) {
                    if (const auto* position = std::get_if<std::size_t>(&selector)) {
                        if (*position == index) {
                            selected = &replacement;
                        }
                    } else if (input.keys.empty()) {
                        throw std::invalid_argument("Missing grid keys");
                    } else if (std::get<std::wstring_view>(selector) == input.keys[index]) {
                        selected = &replacement;
                    }
                }
                visitor(*selected);
            }
        }

    private:
        template<std::size_t... I>
        constexpr auto Append(Selector_t selector, TItem replacement, std::index_sequence<I...>) const {
            return GridItems<TItem, N + 1>{
                this->itemsSource,
                this->itemCount,
                this->itemTemplate,
                { this->templateOverrides[I]..., Override_t{ selector, replacement } },
            };
        }
    };

    namespace details {
        template<typename TItem, typename TVisitor>
        constexpr void Expand(const TItem& item, std::span<const GridItemsData> inputs, TVisitor&& visitor) {
            if constexpr (requires { item.Visit(inputs, visitor); }) {
                item.Visit(inputs, visitor);
            } else {
                visitor(item);
            }
        }
    }
}