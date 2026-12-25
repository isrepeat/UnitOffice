#pragma once
#include "../../Framework/Grid/Composition/GridComposition.h"
#include "../../Framework/Grid/Composition/VisitItems.h"
#include "../../Framework/Grid/Elements/GridPresentationParams.h"
#include "../../Framework/Grid/Elements/GridElement.h"
#include "../../Framework/Grid/Groups/GridGroupComposition.h"

#include "RegionCreationContext.h"
#include "GridLayoutTypes.h"

#include <functional>
#include <stdexcept>
#include <optional>
#include <cstddef>
#include <utility>
#include <memory>
#include <vector>
#include <span>
#include <map>

namespace unitoffice::personaleventsbuilder::core::presentation::layout {
    class GroupLayout {
    public:
        //
        // Api
        //
        GroupKey AppendGroup(enums::GroupId groupId);
        void RemoveGroup(GroupKey groupKey);
        void SetVisible(GroupKey groupKey, bool value);
        void SetEnabled(GroupKey groupKey, bool value);
        framework::grid::elements::GridPresentationParams& GetPresentation(RegionKey regionKey);
        const framework::grid::elements::GridPresentationParams& GetPresentation(RegionKey regionKey) const;
        void Arrange();
        const GroupInstance_t& GetGroup(GroupKey groupKey) const;

        const GridLayout_t& GetLayoutData() const noexcept {
            return this->gridLayoutData;
        }

        template<class TContent>
        TContent& GetContent(RegionKey regionKey) {
            return this->FindRegion(regionKey).content.Get<TContent>();
        }

        // Декларации элементов, на которые ссылается композиция, живут дольше раскладки.
        template<class TGroups>
        static GroupLayout st_Create(const TGroups& composition, std::span<const enums::GroupId> groupIds, const GridLayout_t& source = {}) {
            if (groupIds.empty() || groupIds.front() != composition.Primary().key) {
                throw std::invalid_argument("Expected primary grid group");
            }

            // Сохраняем только геометрию источника на момент создания раскладки.
            std::vector<std::pair<RegionKey, framework::grid::geometry::GridArea>> areas;
            for (const auto& entry : source.entries) {
                if (entry.key) {
                    areas.emplace_back(*entry.key, entry.region.bounds);
                }
            }

            // Создаём группы по декларациям выбранного режима.
            GroupLayout layout;
            layout.contentBounds = composition.contentBounds;
            layout.createGroupFn = [composition, areas = std::move(areas)](GroupKey groupKey) {
                GroupInstance_t instance{ .groupKey = groupKey };
                composition.Visit(groupKey.groupId, [&](const auto& group) {
                    instance.direction = group.direction;
                    instance.anchor = group.anchor;
                    const RegionCreationContext regionCreationContext{
                        groupKey,
                        GroupLayout::st_Placement(group.direction),
                        areas
                    };
                    const auto resolved = framework::grid::composition::ResolveItem(group.composition, regionCreationContext);
                    GroupLayout::st_CreateRegions(instance, resolved, regionCreationContext);
                });
                return instance;
            };
            for (const auto groupId : groupIds) {
                layout.AppendGroup(groupId);
            }
            layout.Arrange();
            return layout;
        }

    private:
        GroupLayout() = default;
        GridLayout_t::Region_t& FindRegion(RegionKey regionKey) const;
        const std::unique_ptr<GroupInstance_t>& FindGroup(GroupKey groupKey) const;

        template<framework::grid::composition::concepts::IsGridComposition TLayout>
        static void st_CreateRegions(GroupInstance_t& instance, const TLayout& layout, const RegionCreationContext& regionCreationContext) {
            // Состояние содержимого создаём один раз, независимо от повторных размещений.
            layout.VisitPlacements([&](const auto& element, const auto& presentation) {
                auto value = element.CreateContent(regionCreationContext);
                if constexpr (framework::grid::elements::concepts::IsDynamicGridElement<decltype(element)>) {
                    static_assert(content::concepts::IsMeasurableContent<decltype(value)>);
                }
                instance.regions.push_back({
                    .region = {
                        .content = content::RegionContent{ std::move(value) },
                        .presentation = presentation,
                    },
                    .key = RegionKey{ regionCreationContext.groupKey, element.regionId },
                });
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
                    if constexpr (framework::grid::elements::concepts::IsDynamicGridElement<decltype(element)>) {
                        if (!entry.region.bounds.width || !entry.region.bounds.height) {
                            return;
                        }
                    }
                    entry.region.bounds = geometry.GetArea(element);
                });
            };
        }

        static enums::Placement st_Placement(std::optional<framework::grid::enums::GridDirection> direction);

    private:
        GridLayout_t gridLayoutData;
        framework::grid::geometry::GridArea contentBounds;
        std::function<GroupInstance_t(GroupKey)> createGroupFn;
        std::vector<std::unique_ptr<GroupInstance_t>> groups;
        std::map<enums::GroupId, std::uint64_t> mapGroupIdToNextOccurrence;
    };
}