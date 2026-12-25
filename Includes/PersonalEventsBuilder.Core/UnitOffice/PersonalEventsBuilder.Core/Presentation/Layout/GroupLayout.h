#pragma once
#include "../../Framework/Grid/Composition/GridComposition.h"
#include "../../Framework/Grid/Groups/GridGroupComposition.h"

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
    template<typename TLayout>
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
                    GroupLayout::st_CreateRegions(instance, group.composition);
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

        template<framework::grid::composition::concepts::IsGridComposition TLayout>
        static void st_CreateRegions(GroupInstance_t& instance, const TLayout& layout) {
            // Состояние содержимого создаём один раз, независимо от повторных размещений.
            layout.VisitElements([&](const auto& element) {
                instance.regions.push_back(GroupLayout::st_CreateEntry(instance, element));
            });

            // На каждом проходе измеряем динамические элементы по новому снимку.
            instance.arrange = [layout](auto& entries) {
                const auto measure = [&](const auto& element) {
                    for (const auto& entry : entries) {
                        if (entry.key->regionId == element.regionId) {
                            return entry.region.bounds;
                        }
                    }
                    throw std::invalid_argument("Missing grid content");
                };
                const auto geometry = layout.Arrange({}, measure);
                std::size_t index = 0;
                layout.VisitElements([&](const auto& element) {
                    auto& entry = entries.at(index++);
                    if (entry.region.bounds.width || !std::holds_alternative<content::TableContent>(entry.region.content)) {
                        entry.region.bounds = geometry.GetArea(element);
                    }
                });
            };
        }

        static GridLayout_t::Entry_t st_CreateEntry(const GroupInstance_t& groupInstance, const form::FormFieldLayoutDesc& field);
        static GridLayout_t::Entry_t st_CreateEntry(const GroupInstance_t& groupInstance, const form::FormButtonLayoutDesc& button);

        template<typename TLayout>
        static GridLayout_t::Entry_t st_CreateEntry(
            const GroupInstance_t& groupInstance,
            const table::TableLayoutDesc<TLayout>& desc
        ) {
            return {
                .region = {
                    .content = desc.CreateContent(),
                    .presentation = { .showBackgroundGridLines = false },
                },
                .key = RegionKey{ groupInstance.groupKey, desc.regionId },
            };
        }

        std::function<GroupInstance_t(GroupKey)> createGroupFn;
        std::map<enums::GroupId, std::uint64_t> mapGroupIdToNextOccurrence;
        std::vector<std::unique_ptr<GroupInstance_t>> groups;
        framework::grid::geometry::GridArea contentBounds;
        GridLayout_t gridLayoutData;
    };
}