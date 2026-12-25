#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Layout/GroupLayout.h"

#include "../Form/FormButtonLayoutDesc.p.h"
#include "../../Framework/Grid/Layout/GridLayout.p.h"

#include <algorithm>
#include <limits>

namespace unitoffice::personaleventsbuilder::core::presentation::layout {
    namespace details {
        enums::Placement Placement(std::optional<framework::grid::enums::GridDirection> direction) {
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

        // Только копия для отображения получает абсолютные координаты.
        auto Entries(const GroupInstance_t& groupInstance) {
            auto entries = groupInstance.regions;
            for (auto& entry : entries) {
                if (const auto* table = std::get_if<content::TableContent>(&entry.region.content)) {
                    entry.region.bounds = table->Bounds();
                }
                entry.region.presentation.isEnabled = groupInstance.isEnabled;
            }
            groupInstance.arrange(entries);
            std::erase_if(entries, [](const auto& entry) {
                return entry.region.bounds.width == 0 && std::holds_alternative<content::TableContent>(entry.region.content);
            });
            return entries;
        }
    } // namespace details

    GridLayout_t::Entry_t GroupLayout::st_CreateEntry(const GroupInstance_t& groupInstance, const form::FormFieldLayoutDesc& field) {
        return {
            .region = {
                .content = std::make_shared<content::FieldContent>(field, details::Placement(groupInstance.direction)),
                .presentation = { .showBackgroundGridLines = false },
            },
            .key = RegionKey{ groupInstance.groupKey, field.regionId },
        };
    }

    GridLayout_t::Entry_t GroupLayout::st_CreateEntry(const GroupInstance_t& groupInstance, const form::FormButtonLayoutDesc& button) {
        return {
            .region = {
                .content = content::ButtonContent{ button.regionId },
            },
            .key = RegionKey{ groupInstance.groupKey, button.regionId },
        };
    }

    const GroupInstance_t& GroupLayout::GetGroup(GroupKey groupKey) const {
        return *this->FindGroup(groupKey);
    }

    const std::unique_ptr<GroupInstance_t>& GroupLayout::FindGroup(GroupKey groupKey) const {
        for (const auto& group : this->groups) {
            if (group->groupKey == groupKey) {
                return group;
            }
        }
        throw std::out_of_range("Unknown group instance");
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
}