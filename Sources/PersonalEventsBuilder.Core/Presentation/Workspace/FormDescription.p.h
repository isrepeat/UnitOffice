#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Forms/FormModel.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridLayout.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/Placement.h"

#include <optional>
#include <cstddef>
#include <limits>
#include <array>
#include <tuple>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form {
    struct Field {
        int width;
        int column;
        enums::RegionId regionId;
        const wchar_t* caption;
        forms::FieldBinding fieldBinding;
    };

    struct FieldSpec {
        int width;
        enums::RegionId regionId;
        const wchar_t* caption;
        forms::FieldBinding fieldBinding;
        std::optional<int> column;
    };

    template<auto... Members>
    consteval forms::FieldBinding bind(std::wstring CandidateRecord::*candidate = nullptr, const wchar_t* candidateTitle = nullptr) {
        return {
            [](const model::EventDraft& draft, grid::GroupKey) -> const std::wstring& { return (draft .* ... .* Members); },
            [](model::EventDraft& draft, grid::GroupKey) -> std::wstring& { return (draft .* ... .* Members); },
            candidate,
            candidateTitle,
        };
    }

    static auto& document(auto& draft, grid::GroupKey groupKey) {
        return groupKey.id == enums::GroupId::FormExDocument ? draft.documents.at(groupKey.occurrence) : draft.primaryDocument;
    }

    template<auto Member>
    consteval forms::FieldBinding bindDocument(std::wstring CandidateRecord::*candidate = nullptr, const wchar_t* candidateTitle = nullptr) {
        return {
            [](const model::EventDraft& draft, grid::GroupKey key) -> const std::wstring& { return document(draft, key).*Member; },
            [](model::EventDraft& draft, grid::GroupKey key) -> std::wstring& { return document(draft, key).*Member; },
            candidate,
            candidateTitle,
        };
    }

    consteval FieldSpec field(enums::RegionId regionId, const wchar_t* caption, forms::FieldBinding fieldBinding, int width = 1) {
        if (width <= 0) {
            throw "Field width must be positive";
        }
        return {
            .width = width,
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
        const std::array fieldSpecs{
            firstFieldSpec,
            remainingFieldSpecs...,
        };
        std::array<Field, 1 + sizeof...(remainingFieldSpecs)> fields{};
        // Вычисляем начало каждого поля и проверяем пересечения с предыдущими полями.
        int next = 0;
        for (std::size_t i = 0; i < fieldSpecs.size(); ++i) {
            const auto& fieldSpec = fieldSpecs[i];
            const int column = fieldSpec.column.value_or(next);
            if (fieldSpec.width <= 0 || column > std::numeric_limits<int>::max() - fieldSpec.width) {
                throw "Invalid field extent";
            }
            next = column + fieldSpec.width;
            for (std::size_t j = 0; j < i; ++j) {
                if (fields[j].regionId == fieldSpec.regionId) {
                    throw "Duplicate field ID in form group";
                }
                if (column < fields[j].column + fields[j].width && fields[j].column < next) {
                    throw "Overlapping row fields";
                }
            }
            fields[i] = {
                .width = fieldSpec.width,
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

        grid::GridGroup<forms::FormRegionData_t> CreateGroup() const {
            return {
                .id = this->groupId,
                .items = {{
                    .id = this->regionId,
                    .region = {
                        .bounds = { 0, 0, 1, 1 },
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
    consteval auto as_row(std::array<Field, Size> fields) {
        return fields;
    }

    consteval auto left(enums::GroupId groupId, auto content) {
        auto fields = form::as_row(content);
        return Group<fields.size()>{
            .placement = enums::Placement::Left,
            .groupId = groupId,
            .fields = fields,
            .anchor = std::nullopt,
        };
    }

    consteval auto right(enums::GroupId groupId, auto content) {
        auto fields = form::as_row(content);
        return Group<fields.size()>{
            .placement = enums::Placement::Right,
            .groupId = groupId,
            .fields = fields,
            .anchor = std::nullopt,
        };
    }

    consteval auto below(enums::GroupId groupId, grid::RegionKey regionKey, auto content) {
        auto fields = form::as_row(content);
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