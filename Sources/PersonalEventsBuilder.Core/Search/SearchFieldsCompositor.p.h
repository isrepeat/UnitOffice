#pragma once
#include "SearchFieldsDesc.p.h"

#include <concepts>
#include <cstddef>
#include <array>

namespace unitoffice::personaleventsbuilder::core::search {
    struct SearchFieldsCompositor {
        template<std::same_as<SearchField>... TFields>
        static consteval SearchFieldsDesc<sizeof...(TFields)> st_Fields(TFields... fields) {
            return SearchFieldsDesc{ std::array<SearchField, sizeof...(TFields)>{ fields... } };
        }

        template<std::size_t... Sizes>
        static consteval SearchFieldsDesc<(Sizes + ...)> st_Combine(const SearchFieldsDesc<Sizes>&... groups) {
            std::array<SearchField, (Sizes + ...)> fields{};
            std::size_t index = 0;
            (SearchFieldsCompositor::st_Append(fields, index, groups), ...);
            return SearchFieldsDesc{ fields };
        }

    private:
        template<std::size_t TOTAL, std::size_t SIZE>
        static consteval void st_Append(std::array<SearchField, TOTAL>& fields, std::size_t& index, const SearchFieldsDesc<SIZE>& group) {
            for (const enums::RegionId id : group.RegionIds()) {
                fields[index++] = { id, *group.FindColumn(id) };
            }
        }
    };
}