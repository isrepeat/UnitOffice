#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Layout/GroupLayout.h"

#include "../../Framework/Grid/Layout/GridLayout.p.h"

#include <algorithm>
#include <limits>

namespace unitoffice::personaleventsbuilder::core::presentation::layout {
    namespace details {
        // Только копия для отображения получает абсолютные координаты.
        auto Entries(const GroupInstance_t& groupInstance) {
            auto entries = groupInstance.regions;
            for (auto& entry : entries) {
                if (const auto bounds = entry.region.content.Measure()) {
                    entry.region.bounds = *bounds;
                }
                entry.region.presentation.isEnabled = groupInstance.isEnabled && entry.region.presentation.isEnabled;
            }
            groupInstance.arrange(entries);
            std::erase_if(entries, [](const auto& entry) {
                return !entry.region.bounds.width || !entry.region.bounds.height;
            });
            return entries;
        }
    } // namespace details

    //
    // Api
    //
    const GroupInstance_t& GroupLayout::GetGroup(GroupKey groupKey) const {
        return *this->FindGroup(groupKey);
    }

    GroupKey GroupLayout::AppendGroup(enums::GroupId groupId) {
        auto& next = this->mapGroupIdToNextOccurrence[groupId];
        if (next == (std::numeric_limits<std::uint64_t>::max)()) {
            throw std::overflow_error("Group occurrence overflow");
        }
        const GroupKey key{ groupId, next };
        auto instance = std::make_unique<GroupInstance_t>(this->createGroupFn(key));
        if (!this->groups.empty() && !instance->direction) {
            throw std::invalid_argument("Duplicate primary group");
        }
        this->groups.push_back(std::move(instance));
        ++next;
        return key;
    }

    void GroupLayout::RemoveGroup(GroupKey groupKey) {
        if (!this->GetGroup(groupKey).direction) {
            throw std::invalid_argument("Cannot remove primary group");
        }
        std::erase_if(this->groups, [&](const auto& group) { return group->groupKey == groupKey; });
    }

    void GroupLayout::SetVisible(GroupKey groupKey, bool value) {
        this->FindGroup(groupKey)->isVisible = value;
    }

    void GroupLayout::SetEnabled(GroupKey groupKey, bool value) {
        this->FindGroup(groupKey)->isEnabled = value;
    }

    framework::grid::elements::GridPresentationParams& GroupLayout::GetPresentation(RegionKey regionKey) {
        return this->FindRegion(regionKey).presentation;
    }

    const framework::grid::elements::GridPresentationParams& GroupLayout::GetPresentation(RegionKey regionKey) const {
        return this->FindRegion(regionKey).presentation;
    }

    void GroupLayout::Arrange() {
        // Сначала собираем новый снимок. При ошибке прежняя раскладка остаётся доступной.
        GridLayout_t result{};
        result.contentBounds = this->contentBounds;
        framework::grid::layout::GridLayout gridLayout{ result };
        const auto& primary = *this->groups.front();
        if (!primary.isVisible) {
            this->gridLayoutData = std::move(result);
            return;
        }
        auto primaryEntries = details::Entries(primary);
        if (primaryEntries.empty()) {
            this->gridLayoutData = std::move(result);
            return;
        }
        const auto root = gridLayout.Add(std::move(primaryEntries));

        // Неявный якорь продолжает ряд от края основной группы.
        auto left = root;
        auto right = root;
        const auto placeFn = [&](const GroupInstance_t& group) {
            auto& edge = group.direction == framework::grid::enums::GridDirection::Left ? left : right;
            const bool horizontal = group.direction == framework::grid::enums::GridDirection::Left ||
                group.direction == framework::grid::enums::GridDirection::Right;
            auto entries = details::Entries(group);
            if (entries.empty()) {
                return;
            }
            const auto bounds = gridLayout.Add(
                std::move(entries),
                framework::grid::layout::GridPlacement{
                    .anchor = group.anchor.value_or(horizontal ? edge : root),
                    .direction = group.direction.value(),
                    .collisionPolicy = group.groupKey.occurrence
                        ? framework::grid::enums::CollisionPolicy::FindFree
                        : framework::grid::enums::CollisionPolicy::Reject,
                }
            );
            if (horizontal && !group.anchor) {
                edge = bounds;
            }
        };

        // Слева размещаем от ближайшей группы, остальные — в порядке режима.
        for (auto it = this->groups.rbegin(); it != this->groups.rend(); ++it) {
            if ((*it)->isVisible && (*it)->direction == framework::grid::enums::GridDirection::Left) {
                placeFn(**it);
            }
        }
        for (const auto& group : this->groups) {
            if (group->isVisible && group->direction && group->direction != framework::grid::enums::GridDirection::Left) {
                placeFn(*group);
            }
        }
        this->gridLayoutData = std::move(result);
    }

    //
    // Internal
    //
    GridLayout_t::Region_t& GroupLayout::FindRegion(RegionKey regionKey) const {
        auto& group = *this->FindGroup(regionKey.groupKey);
        for (auto& entry : group.regions) {
            if (entry.key == regionKey) {
                return entry.region;
            }
        }
        throw std::out_of_range("Unknown region");
    }

    const std::unique_ptr<GroupInstance_t>& GroupLayout::FindGroup(GroupKey groupKey) const {
        for (const auto& group : this->groups) {
            if (group->groupKey == groupKey) {
                return group;
            }
        }
        throw std::out_of_range("Unknown group instance");
    }

    enums::Placement GroupLayout::st_Placement(std::optional<framework::grid::enums::GridDirection> direction) {
        if (!direction) {
            return enums::Placement::Primary;
        }
        switch (*direction) {
            case framework::grid::enums::GridDirection::Left: return enums::Placement::Left;
            case framework::grid::enums::GridDirection::Right: return enums::Placement::Right;
            case framework::grid::enums::GridDirection::Above: return enums::Placement::Above;
            case framework::grid::enums::GridDirection::Below: return enums::Placement::Below;
            default: throw std::invalid_argument("Unknown grid direction");
        }
    }
}