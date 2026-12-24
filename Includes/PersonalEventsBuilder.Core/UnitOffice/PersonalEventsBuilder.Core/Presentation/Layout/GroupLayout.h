#pragma once
#include "../Framework/Grid/GridGroupComposition.h"

#include "GridLayoutTypes.h"

#include <type_traits>
#include <functional>
#include <stdexcept>
#include <utility>
#include <memory>
#include <vector>
#include <span>
#include <map>

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    struct FormButtonLayoutDesc;
}

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    struct TableLayoutDesc;
}

namespace unitoffice::personaleventsbuilder::core::presentation::layout {
    class GroupLayout {
    public:
        // Декларации элементов, на которые ссылается композиция, живут дольше раскладки.
        template<class TGroups>
        static GroupLayout st_Create(const TGroups& composition, std::span<const enums::GroupId> groupIds) {
            if (groupIds.empty() || groupIds.front() != composition.Primary().key) {
                throw std::invalid_argument("Expected primary grid group");
            }
            GroupLayout layout;
            layout.contentBounds = composition.contentBounds;
            layout.createGroupFn = [composition](GroupKey groupKey) {
                GroupInstance_t instance{ .groupKey = groupKey };
                composition.Visit(groupKey.groupId, [&](const auto& group) {
                    instance.direction = group.direction;
                    instance.anchor = group.anchor;
                    for (const auto& region : group.gridRegionComposition.regions) {
                        instance.regions.push_back(st_CreateEntry(instance, region));
                    }
                });
                return instance;
            };
            for (const auto groupId : groupIds) {
                layout.AppendGroup(groupId);
            }
            layout.Arrange();
            return layout;
        }

        GroupKey AppendGroup(enums::GroupId groupId);
        void RemoveGroup(GroupKey groupKey);
        void SetVisible(GroupKey groupKey, bool value);
        void SetEnabled(GroupKey groupKey, bool value);
        void Arrange();
        const GroupInstance_t& GetGroup(GroupKey groupKey) const;

        const GridLayout_t& GetLayoutData() const noexcept {
            return this->gridLayoutData;
        }

        template<class TContent>
        TContent& GetContent(RegionKey regionKey) {
            auto& group = *this->FindGroup(regionKey.groupKey);
            for (auto& entry : group.regions) {
                if (entry.key == regionKey) {
                    if constexpr (std::is_same_v<TContent, content::FieldContent>) {
                        return *std::get<std::shared_ptr<content::FieldContent>>(entry.region.content);
                    } else {
                        return std::get<TContent>(entry.region.content);
                    }
                }
            }
            throw std::out_of_range("Unknown region");
        }

    private:
        GroupLayout() = default;
        const std::unique_ptr<GroupInstance_t>& FindGroup(GroupKey groupKey) const;
        static GridLayout_t::Entry_t st_CreateEntry(const GroupInstance_t& groupInstance, const framework::grid::GridRegion<const form::FormFieldLayoutDesc*>& field);
        static GridLayout_t::Entry_t st_CreateEntry(const GroupInstance_t& groupInstance, const framework::grid::GridRegion<const form::FormButtonLayoutDesc*>& button);
        static GridLayout_t::Entry_t st_CreateEntry(const GroupInstance_t& groupInstance, const framework::grid::GridRegion<const table::TableLayoutDesc*>& tableRegion);

        std::function<GroupInstance_t(GroupKey)> createGroupFn;
        std::map<enums::GroupId, std::uint64_t> mapGroupIdToNextOccurrence;
        std::vector<std::unique_ptr<GroupInstance_t>> groups;
        framework::grid::GridArea contentBounds;
        GridLayout_t gridLayoutData;
    };
}