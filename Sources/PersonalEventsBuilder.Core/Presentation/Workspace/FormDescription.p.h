#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Forms/FormModel.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridLayout.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/Placement.h"

#include "WorkspaceGeometry.p.h"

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

    struct FieldSpec {
        enums::RegionId regionId;
        const wchar_t* caption;
        forms::FieldBinding fieldBinding;
        std::optional<int> column;
    };

    template<auto Target>
    consteval forms::FieldBinding bind() {
        return {
            .resolve = [](model::EventDraft& eventDraft, model::Document& document) -> forms::FieldText_t {
                if constexpr (std::is_same_v<typename decltype(Target)::Root_t, model::EventDraft>) {
                    return Target.Get(eventDraft);
                } else {
                    return Target.Get(document);
                }
            },
        };
    }

    template<auto Target, auto Source>
    consteval forms::FieldBinding map(enums::CandidateGroup candidateGroup, const wchar_t* title = nullptr) {
        auto fieldBinding = form::bind<Target>();
        fieldBinding.candidate = [](const CandidateRecord& candidateRecord) -> forms::CandidateText_t {
            return Source.Get(candidateRecord);
        };
        fieldBinding.candidateTitle = title;
        fieldBinding.candidateGroup = candidateGroup;
        return fieldBinding;
    }

    consteval forms::FieldBinding search(forms::FieldBinding fieldBinding) {
        fieldBinding.search = true;
        return fieldBinding;
    }

    consteval FieldSpec field(enums::RegionId regionId, const wchar_t* caption, forms::FieldBinding fieldBinding) {
        return {
            .regionId = regionId,
            .caption = caption,
            .fieldBinding = fieldBinding,
            .column = std::nullopt,
        };
    }

    consteval FieldSpec field_at(int column, FieldSpec fieldSpec) {
        fieldSpec.column = column;
        return fieldSpec;
    }

    consteval auto row(FieldSpec firstFieldSpec, auto... remainingFieldSpecs) {
        return std::array{
            firstFieldSpec,
            remainingFieldSpecs...,
        };
    }

    template<std::size_t Size>
    consteval auto resolve(enums::GroupId groupId, const std::array<FieldSpec, Size>& fieldSpecs) {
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

    consteval auto as_row(FieldSpec fieldSpec) {
        return form::row(fieldSpec);
    }

    template<std::size_t Size>
    consteval auto as_row(std::array<FieldSpec, Size> fields) {
        return fields;
    }

    consteval auto left(enums::GroupId groupId, auto content) {
        auto fields = form::resolve(groupId, form::as_row(content));
        return Group<fields.size()>{
            .placement = enums::Placement::Left,
            .groupId = groupId,
            .fields = fields,
            .anchor = std::nullopt,
        };
    }

    consteval auto right(enums::GroupId groupId, auto content) {
        auto fields = form::resolve(groupId, form::as_row(content));
        return Group<fields.size()>{
            .placement = enums::Placement::Right,
            .groupId = groupId,
            .fields = fields,
            .anchor = std::nullopt,
        };
    }

    consteval auto below(enums::GroupId groupId, grid::RegionKey regionKey, auto content) {
        auto fields = form::resolve(groupId, form::as_row(content));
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