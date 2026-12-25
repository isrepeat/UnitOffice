#pragma once
#include "GridItemsSource.h"

#include <string_view>
#include <stdexcept>
#include <optional>
#include <cstddef>
#include <utility>
#include <variant>
#include <tuple>
#include <span>

namespace unitoffice::personaleventsbuilder::core::framework::grid::composition::items {
    template<typename TItem, typename... TOverrides>
    struct GridItems {
        using Selector_t = std::variant<std::size_t, std::wstring_view>;
        using Override_t = std::pair<Selector_t, TItem>;

        std::optional<GridItemsSource> itemsSource;
        std::size_t itemCount;
        TItem itemTemplate;
        std::tuple<TOverrides...> templateOverrides{};

        constexpr auto At(std::size_t index, TItem replacement) const {
            return this->Append(index, replacement);
        }

        constexpr auto ForKey(std::wstring_view key, TItem replacement) const {
            if (!this->itemsSource) {
                throw std::invalid_argument("Keyed items require a data source");
            }
            return this->Append(key, replacement);
        }

        template<typename TVisitor>
        constexpr void Visit(std::span<const GridItemsData> inputs, TVisitor&& visitor) const {
            const auto input = this->itemsSource ? GridItemsData::Find(inputs, this->itemsSource->id) : GridItemsData{ 0, this->itemCount };
            for (std::size_t index = 0; index < input.count; ++index) {
                const auto* selected = &this->itemTemplate;
                const auto select = [&](const Override_t& entry) {
                    const auto& [selector, replacement] = entry;
                    if (const auto* position = std::get_if<std::size_t>(&selector)) {
                        if (*position == index) {
                            selected = &replacement;
                        }
                    } else if (input.keys.empty()) {
                        throw std::invalid_argument("Missing grid keys");
                    } else if (std::get<std::wstring_view>(selector) == input.keys[index]) {
                        selected = &replacement;
                    }
                };
                std::apply([&](const auto&... entries) { (select(entries), ...); }, this->templateOverrides);
                visitor(*selected);
            }
        }

    private:
        constexpr auto Append(Selector_t selector, TItem replacement) const {
            return GridItems<TItem, TOverrides..., Override_t>{
                this->itemsSource,
                this->itemCount,
                this->itemTemplate,
                std::tuple_cat(this->templateOverrides, std::make_tuple(Override_t{ selector, replacement })),
            };
        }
    };
}