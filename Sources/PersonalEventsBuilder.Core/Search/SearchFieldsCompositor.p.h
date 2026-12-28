#pragma once
#include "SearchFieldsDesc.p.h"

#include <cstddef>
#include <array>

namespace unitoffice::personaleventsbuilder::core::search {
    struct SearchFieldsCompositor {
        static consteval auto st_Fields(auto... fields) {
            return SearchFieldsDesc{ std::array{ fields... } };
        }

        template<std::size_t... Sizes>
        static consteval auto st_Combine(const SearchFieldsDesc<Sizes>&... groups) {
            std::array<SearchField, (Sizes + ...)> fields{};
            std::size_t index = 0;
            const auto append = [&](const auto& group) {
                for (const auto id : group.RegionIds()) {
                    fields[index++] = { id, *group.FindColumn(id) };
                }
            };
            (append(groups), ...);
            return SearchFieldsDesc{ fields };
        }
    };
}