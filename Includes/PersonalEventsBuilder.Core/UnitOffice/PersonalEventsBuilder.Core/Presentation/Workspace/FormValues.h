#pragma once
#include "../Layout/RegionKey.h"

#include <unordered_map>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct FormValues {
        using Values_t = std::unordered_map<enums::RegionId, std::wstring>;

        struct Group {
            Values_t mapRegionIdToValue;
            layout::GroupKey groupKey;
        };

        const Values_t& GetGroup(layout::GroupKey groupKey) const {
            const auto* group = this->FindGroup(groupKey);
            if (!group) {
                throw std::out_of_range("Missing form group");
            }
            return group->mapRegionIdToValue;
        }

        const std::wstring* Find(layout::RegionKey regionKey) const {
            const auto* group = this->FindGroup(regionKey.groupKey);
            if (!group) {
                return nullptr;
            }
            const auto value = group->mapRegionIdToValue.find(regionKey.regionId);
            return value == group->mapRegionIdToValue.end() ? nullptr : &value->second;
        }

        std::span<const Group> GetGroups(enums::GroupId groupId) const {
            const auto found = this->mapGroupIdToListGroup.find(groupId);
            if (found == this->mapGroupIdToListGroup.end()) {
                return {};
            }
            return found->second;
        }

        void Set(layout::RegionKey regionKey, const std::wstring& value) {
            auto& groups = this->mapGroupIdToListGroup[regionKey.groupKey.groupId];
            // Поля одного экземпляра обычно идут подряд.
            if (!groups.empty() && groups.back().groupKey == regionKey.groupKey) {
                groups.back().mapRegionIdToValue.insert_or_assign(regionKey.regionId, value);
                return;
            }
            const auto group = std::ranges::find(groups, regionKey.groupKey, &Group::groupKey);
            auto& target = group == groups.end() ? groups.emplace_back(Group{ .groupKey = regionKey.groupKey }) : *group;
            target.mapRegionIdToValue.insert_or_assign(regionKey.regionId, value);
        }

    private:
        const Group* FindGroup(layout::GroupKey groupKey) const {
            const auto groups = this->GetGroups(groupKey.groupId);
            const auto group = std::ranges::find(groups, groupKey, &Group::groupKey);
            return group == groups.end() ? nullptr : &*group;
        }

        std::unordered_map<enums::GroupId, std::vector<Group>> mapGroupIdToListGroup;
    };
}