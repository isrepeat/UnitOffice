#pragma once
#include <UnitOffice/Reflaction.Core/Path.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Forms/FormModel.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridLayout.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/Placement.h"

#include "../../Candidates/CandidateDescription.p.h"

#include "WorkspaceGeometry.p.h"

#include <string_view>
#include <type_traits>
#include <optional>
#include <cstddef>
#include <limits>
#include <array>
#include <tuple>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form {
    struct Field {
        int width;
        int height;
        int column;
        enums::RegionId regionId;
        const wchar_t* caption;
        forms::FieldBinding fieldBinding;
    };

    template<class TValue = std::nullptr_t, class TGroup = std::nullptr_t, class TSearch = std::nullptr_t>
    struct CandidateSpec {
        TValue value{};
        const wchar_t* caption{};
        TGroup group{};
        TSearch search{};
    };

    template<class TPath, class TCandidate = CandidateSpec<>>
    struct FieldSpec {
        enums::RegionId regionId;
        const wchar_t* caption;
        TPath value;
        TCandidate candidate{};
        std::optional<int> column{};
    };

    struct CompiledField {
        enums::RegionId regionId;
        const wchar_t* caption;
        forms::FieldBinding fieldBinding;
        std::optional<int> column;
    };

    template<const auto& Spec>
    consteval CompiledField compile() {
        using Root_t = typename decltype(Spec.value)::Root_t;
        static_assert(std::is_same_v<Root_t, model::EventDraft> || std::is_same_v<Root_t, model::Document>);
        constexpr bool hasSource = !std::is_same_v<decltype(Spec.candidate.value), std::nullptr_t>;
        constexpr bool hasGroup = !std::is_same_v<decltype(Spec.candidate.group), std::nullptr_t>;
        constexpr bool hasSearch = !std::is_same_v<decltype(Spec.candidate.search), std::nullptr_t>;
        static_assert(hasSource == hasGroup, "Specify both candidate value and group");
        static_assert(!hasSearch || hasGroup, "Candidate search requires a group");

        // Связь с источником и колонкой проверяем при компиляции формы.
        forms::CandidateReader_t reader{};
        enums::CandidateGroup group{};
        std::wstring_view sourceId;
        std::wstring_view searchColumn;
        if constexpr (hasGroup && hasSource) {
            constexpr auto& candidate = Spec.candidate;
            static_assert(candidate.group.id != enums::CandidateGroup::None);
            group = candidate.group.id;
            sourceId = candidate.group.source.id;
            using SourcePath_t = decltype(refl::Path{ candidate.value });
            using Object_t = typename SourcePath_t::Root_t;
            static_assert(std::is_same_v<Object_t, typename decltype(candidate.group)::Object_t>, "Candidate type does not match group");
            if constexpr (hasSearch) {
                static_assert(std::is_same_v<Object_t, typename decltype(candidate.search)::Root_t>);
                static_assert(candidate.group.source.schema.VisitField(candidate.search.name, [](const auto&) {}), "Unknown search column");
                searchColumn = candidate.search.name;
            }
            static_assert(std::is_same_v<typename SourcePath_t::Value_t, typename decltype(Spec.value)::Value_t>, "Incompatible field types");
            reader = +[](const Object_t& object) -> forms::CandidateText_t {
                constexpr refl::Path path{ Spec.candidate.value };
                return path.Get(object);
            };
        }
        return {
            .regionId = Spec.regionId,
            .caption = Spec.caption,
            .fieldBinding = {
                .resolve = [](model::EventDraft& eventDraft, model::Document& document) -> forms::FieldText_t {
                    if constexpr (std::is_same_v<Root_t, model::EventDraft>) {
                        return Spec.value.Get(eventDraft);
                    } else {
                        return Spec.value.Get(document);
                    }
                },
                .candidate = reader,
                .candidateTitle = Spec.candidate.caption,
                .candidateGroup = group,
                .sourceId = sourceId,
                .searchColumn = searchColumn,
            },
            .column = Spec.column,
        };
    }

    template<const auto&... Specs>
    consteval auto row() {
        return std::array{
            form::compile<Specs>()...,
        };
    }

    template<std::size_t Size>
    consteval auto resolve(enums::GroupId groupId, const std::array<CompiledField, Size>& fieldSpecs) {
        std::array<Field, Size> fields{};
        // Вычисляем начало каждого поля и проверяем пересечения с предыдущими полями.
        int next = 0;
        for (std::size_t i = 0; i < fieldSpecs.size(); ++i) {
            const auto& fieldSpec = fieldSpecs[i];
            const auto style = geometry::workspace.Resolve(geometry::Context{ enums::Element::Field, groupId, fieldSpec.regionId });
            const int width = style.width.value();
            const int column = fieldSpec.column.value_or(next);
            if (column > std::numeric_limits<int>::max() - width) {
                throw "Invalid field extent";
            }
            next = column + width;
            for (std::size_t j = 0; j < i; ++j) {
                if (fields[j].regionId == fieldSpec.regionId) {
                    throw "Duplicate field ID in form group";
                }
                if (column < fields[j].column + fields[j].width && fields[j].column < next) {
                    throw "Overlapping row fields";
                }
            }
            fields[i] = {
                .width = width,
                .height = style.height.value(),
                .column = column,
                .regionId = fieldSpec.regionId,
                .caption = fieldSpec.caption,
                .fieldBinding = fieldSpec.fieldBinding,
            };
        }
        return fields;
    }

    consteval grid::RegionKey anchor(grid::GroupKey groupKey, enums::RegionId regionId) {
        return {
            .group = groupKey,
            .id = regionId,
        };
    }

    struct Button {
        enums::GroupId groupId;
        enums::RegionId regionId;
        grid::GridPlacement gridPlacement;
        grid::GridArea bounds;

        consteval Button(enums::GroupId groupId, enums::RegionId regionId, grid::GridPlacement gridPlacement)
            : groupId{ groupId }
            , regionId{ regionId }
            , gridPlacement{ gridPlacement }
            , bounds{} {
            const auto style = geometry::workspace.Resolve(geometry::Context{ enums::Element::Button, groupId, regionId });
            this->bounds = { 0, 0, style.width.value(), style.height.value() };
        }

        grid::GridGroup<forms::FormRegionData_t> CreateGroup() const {
            return {
                .id = this->groupId,
                .items = {{
                    .id = this->regionId,
                    .region = {
                        .bounds = this->bounds,
                        .data = forms::FormButtonData{ this->regionId },
                    },
                }},
            };
        }
    };

    struct Extension {
        enums::Placement placement;
        enums::GroupId groupId;
        std::span<const Field> fields;
        std::optional<grid::RegionKey> anchor;
    };

    template<std::size_t Size>
    struct Group {
        enums::Placement placement;
        enums::GroupId groupId;
        std::array<Field, Size> fields;
        std::optional<grid::RegionKey> anchor;

        constexpr Extension View() const & {
            return {
                .placement = this->placement,
                .groupId = this->groupId,
                .fields = this->fields,
                .anchor = this->anchor,
            };
        }
    };

    consteval auto left(enums::GroupId groupId, auto content) {
        auto fields = form::resolve(groupId, content);
        return Group<fields.size()>{
            .placement = enums::Placement::Left,
            .groupId = groupId,
            .fields = fields,
            .anchor = std::nullopt,
        };
    }

    consteval auto right(enums::GroupId groupId, auto content) {
        auto fields = form::resolve(groupId, content);
        return Group<fields.size()>{
            .placement = enums::Placement::Right,
            .groupId = groupId,
            .fields = fields,
            .anchor = std::nullopt,
        };
    }

    consteval auto below(enums::GroupId groupId, grid::RegionKey regionKey, auto content) {
        auto fields = form::resolve(groupId, content);
        return Group<fields.size()>{
            .placement = enums::Placement::Below,
            .groupId = groupId,
            .fields = fields,
            .anchor = regionKey,
        };
    }

    template<typename... Groups>
    struct ExtensionSet {
        std::tuple<Groups...> groups;

        constexpr auto Views() const & {
            return std::apply(
                [](const auto&... group) {
                    return std::array{
                        group.View()...,
                    };
                },
                this->groups
            );
        }

        auto Views() const && = delete;
    };

    consteval auto extensions(auto... groups) {
        return ExtensionSet{
            std::tuple{ groups... },
        };
    }
}