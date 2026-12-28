#pragma once
#include "SearchField.p.h"

#include <algorithm>
#include <cstddef>
#include <array>
#include <span>

namespace unitoffice::personaleventsbuilder::core::search {
    template<std::size_t N>
    struct SearchFieldsDesc {
        consteval explicit SearchFieldsDesc(const std::array<SearchField, N>& fields) {
            for (std::size_t i = 0; i < N; ++i) {
                for (std::size_t j = 0; j < i; ++j) {
                    if (fields[i].regionId == fields[j].regionId) {
                        throw "Duplicate candidate search field";
                    }
                }
                this->regionIds[i] = fields[i].regionId;
                this->columns[i] = fields[i].column;
            }
        }

        constexpr std::span<const enums::RegionId> RegionIds() const & noexcept {
            return this->regionIds;
        }

        std::span<const enums::RegionId> RegionIds() const && = delete;

        constexpr const excel::core::Column* FindColumn(enums::RegionId regionId) const & noexcept {
            const auto it = std::ranges::find(this->regionIds, regionId);
            return it == this->regionIds.end() ? nullptr : &this->columns[it - this->regionIds.begin()];
        }

        const excel::core::Column* FindColumn(enums::RegionId) const && = delete;

        constexpr bool Contains(enums::RegionId regionId) const noexcept {
            return this->FindColumn(regionId) != nullptr;
        }

    private:
        std::array<enums::RegionId, N> regionIds{};
        std::array<excel::core::Column, N> columns{};
    };
}