#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/GroupLayout.h"

#include "../Table/TableLayoutDesc.p.h"
#include "../Form/FormButtonLayoutDesc.p.h"
#include "../Grid/GridLayout.p.h"

#include <algorithm>
#include <limits>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        enums::Placement Placement(std::optional<enums::GridDirection> direction) {
            if (!direction) {
                return enums::Placement::Primary;
            }
            switch (*direction) {
                case enums::GridDirection::Left: return enums::Placement::Left;
                case enums::GridDirection::Right: return enums::Placement::Right;
                case enums::GridDirection::Above: return enums::Placement::Above;
                case enums::GridDirection::Below: return enums::Placement::Below;
                default: throw std::invalid_argument("Unknown grid direction");
            }
        }

        // Только копия для отображения получает абсолютные координаты.
        auto Entries(const GroupInstance& groupInstance) {
            auto entries = groupInstance.regions;
            for (auto& entry : entries) {
                if (const auto* table = std::get_if<TableContent>(&entry.region.content)) {
                    entry.region.bounds = table->Bounds();
                }
                entry.region.presentation.isEnabled = groupInstance.isEnabled;
            }
            return entries;
        }
    }

    GridLayout_t::Entry_t GroupLayout::st_CreateEntry(const GroupInstance& groupInstance, const grid::GridRegion<const form::FormFieldLayoutDesc*>& field) {
        return {
            .region = {
                .bounds = field.bounds,
                .content = std::make_shared<FieldContent>(*field.content, details::Placement(groupInstance.direction)),
                .presentation = { .showBackgroundGridLines = false },
            },
            .key = RegionKey{ groupInstance.groupKey, field.content->regionId },
        };
    }

    GridLayout_t::Entry_t GroupLayout::st_CreateEntry(const GroupInstance& groupInstance, const grid::GridRegion<const form::FormButtonLayoutDesc*>& button) {
        return {
            .region = {
                .bounds = button.bounds,
                .content = ButtonContent{ button.content->regionId },
                .presentation = button.presentation,
            },
            .key = RegionKey{ groupInstance.groupKey, button.content->regionId },
        };
    }

    GridLayout_t::Entry_t GroupLayout::st_CreateEntry(const GroupInstance& groupInstance, const grid::GridRegion<const table::TableLayoutDesc*>& tableRegion) {
        const auto& desc = *tableRegion.content;
        std::vector<std::wstring> headers;
        for (const auto& column : desc.columns) {
            if (!column.content) {
                throw std::invalid_argument("Missing column descriptor");
            }
            headers.emplace_back(column.content->caption ? column.content->caption : column.content->source.ResultName());
        }
        using Table_t = excel::core::Table<std::wstring>;
        const auto data = std::make_shared<const Table_t>(Table_t::st_FromRows(headers, {}));
        return {
            .region = {
                .content = TableContent{ data, table::TableGeometry::st_Create(*data, desc.columns), std::move(headers) },
                .presentation = { .showBackgroundGridLines = false },
            },
            .key = RegionKey{ groupInstance.groupKey, desc.regionId },
        };
    }

    const GroupInstance& GroupLayout::GetGroup(GroupKey groupKey) const {
        return *this->FindGroup(groupKey);
    }

    const std::unique_ptr<GroupInstance>& GroupLayout::FindGroup(GroupKey groupKey) const {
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
        auto instance = std::make_unique<GroupInstance>(this->createGroupFn(key));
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
        grid::GridLayout gridLayout{ result };
        const auto& primary = *this->groups.front();
        if (!primary.isVisible) {
            this->gridLayoutData = std::move(result);
            return;
        }
        const auto root = gridLayout.Add(details::Entries(primary));

        // Неявный якорь продолжает ряд от края основной группы.
        auto left = root;
        auto right = root;
        const auto placeFn = [&](const GroupInstance& group) {
            auto& edge = group.direction == enums::GridDirection::Left ? left : right;
            const bool horizontal = group.direction == enums::GridDirection::Left || group.direction == enums::GridDirection::Right;
            const auto bounds = gridLayout.Add(
                details::Entries(group),
                grid::GridPlacement{
                    .anchor = group.anchor.value_or(horizontal ? edge : root),
                    .direction = group.direction.value(),
                    .collisionPolicy = group.groupKey.occurrence ? enums::CollisionPolicy::FindFree : enums::CollisionPolicy::Reject,
                }
            );
            if (horizontal && !group.anchor) {
                edge = bounds;
            }
        };

        // Слева размещаем от ближайшей группы, остальные — в порядке режима.
        for (auto it = this->groups.rbegin(); it != this->groups.rend(); ++it) {
            if ((*it)->isVisible && (*it)->direction == enums::GridDirection::Left) {
                placeFn(**it);
            }
        }
        for (const auto& group : this->groups) {
            if (group->isVisible && group->direction && group->direction != enums::GridDirection::Left) {
                placeFn(*group);
            }
        }
        this->gridLayoutData = std::move(result);
    }
}