#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Forms/FormModel.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/FormGroupId.h"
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
        enums::FormFieldId formFieldId;
    };

    struct FieldSpec {
        int width;
        enums::FormFieldId formFieldId;
        std::optional<int> column;
    };

    consteval FieldSpec field(enums::FormFieldId formFieldId, int width) {
        if (width <= 0) {
            throw "Field width must be positive";
        }
        return {
            .width = width,
            .formFieldId = formFieldId,
            .column = std::nullopt,
        };
    }

    consteval FieldSpec field_at(enums::FormFieldId formFieldId, int column, int width) {
        auto fieldSpec = form::field(formFieldId, width);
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
                if (fields[j].formFieldId == fieldSpec.formFieldId) {
                    throw "Duplicate field ID in form group";
                }
                if (column < fields[j].column + fields[j].width && fields[j].column < next) {
                    throw "Overlapping row fields";
                }
            }
            fields[i] = {
                .width = fieldSpec.width,
                .column = column,
                .formFieldId = fieldSpec.formFieldId,
            };
        }
        return fields;
    }

    consteval forms::FormFieldKey anchor(enums::FormFieldId formFieldId, forms::FormGroupKey formGroupKey = {}) {
        return {
            .formGroupKey = formGroupKey,
            .formFieldId = formFieldId,
        };
    }

    struct Extension {
        enums::Placement placement;
        enums::FormGroupId formGroupId;
        std::span<const Field> fields;
        std::optional<forms::FormFieldKey> anchor;
    };

    template<std::size_t Size>
    struct Group {
        enums::Placement placement;
        enums::FormGroupId formGroupId;
        std::array<Field, Size> fields;
        std::optional<forms::FormFieldKey> anchor;

        constexpr Extension View() const & {
            return {
                .placement = this->placement,
                .formGroupId = this->formGroupId,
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

    consteval auto left(enums::FormGroupId formGroupId, auto content) {
        auto fields = form::as_row(content);
        return Group<fields.size()>{
            .placement = enums::Placement::Left,
            .formGroupId = formGroupId,
            .fields = fields,
            .anchor = std::nullopt,
        };
    }

    consteval auto right(enums::FormGroupId formGroupId, auto content) {
        auto fields = form::as_row(content);
        return Group<fields.size()>{
            .placement = enums::Placement::Right,
            .formGroupId = formGroupId,
            .fields = fields,
            .anchor = std::nullopt,
        };
    }

    consteval auto below(enums::FormGroupId formGroupId, forms::FormFieldKey formFieldKey, auto content) {
        auto fields = form::as_row(content);
        return Group<fields.size()>{
            .placement = enums::Placement::Below,
            .formGroupId = formGroupId,
            .fields = fields,
            .anchor = formFieldKey,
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