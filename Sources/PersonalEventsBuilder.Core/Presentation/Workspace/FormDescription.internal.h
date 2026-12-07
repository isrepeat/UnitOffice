#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/FormFieldId.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/FormGroupId.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/Placement.h"

#include <optional>
#include <limits>
#include <array>
#include <span>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form {
    struct Field {
        enums::FormFieldId id;
        int column;
        int width;
    };

    struct FieldSpec {
        enums::FormFieldId id;
        int width;
        std::optional<int> column;
    };

    consteval FieldSpec field(enums::FormFieldId id, int width) {
        if (width <= 0) {
            throw "Field width must be positive";
        }
        return { id, width, std::nullopt };
    }

    consteval FieldSpec field_at(enums::FormFieldId id, int column, int width) {
        auto spec = form::field(id, width);
        spec.column = column;
        return spec;
    }

    consteval auto row(FieldSpec first, auto... rest) {
        const std::array specs{ first, rest... };
        std::array<Field, 1 + sizeof...(rest)> fields{};
        int next = 0;
        for (std::size_t i = 0; i < specs.size(); ++i) {
            const auto& spec = specs[i];
            const int column = spec.column.value_or(next);
            if (spec.width <= 0 || column > std::numeric_limits<int>::max() - spec.width) {
                throw "Invalid field extent";
            }
            next = column + spec.width;
            for (std::size_t j = 0; j < i; ++j) {
                if (column < fields[j].column + fields[j].width && fields[j].column < next) {
                    throw "Overlapping row fields";
                }
            }
            fields[i] = { spec.id, column, spec.width };
        }
        return fields;
    }

    struct Anchor {
        enums::FormFieldId id;
    };

    consteval Anchor anchor(enums::FormFieldId id) {
        return { id };
    }

    struct Extension {
        enums::FormGroupId id;
        enums::Placement placement;
        std::span<const Field> fields;
        std::optional<enums::FormFieldId> anchor;
    };

    template<std::size_t Size>
    struct Group {
        enums::FormGroupId id;
        enums::Placement placement;
        std::array<Field, Size> fields;
        std::optional<enums::FormFieldId> anchor;

        constexpr Extension View() const & {
            return { this->id, this->placement, this->fields, this->anchor };
        }
    };

    consteval auto as_row(FieldSpec fieldSpec) {
        return form::row(fieldSpec);
    }

    template<std::size_t Size>
    consteval auto as_row(std::array<Field, Size> fields) {
        return fields;
    }

    consteval auto left(enums::FormGroupId id, auto content) {
        auto fields = form::as_row(content);
        return Group<fields.size()>{ id, enums::Placement::Left, fields, std::nullopt };
    }

    consteval auto right(enums::FormGroupId id, auto content) {
        auto fields = form::as_row(content);
        return Group<fields.size()>{ id, enums::Placement::Right, fields, std::nullopt };
    }

    consteval auto below(enums::FormGroupId id, Anchor anchor, auto content) {
        auto fields = form::as_row(content);
        return Group<fields.size()>{ id, enums::Placement::Below, fields, anchor.id };
    }

    template<typename... Groups>
    struct ExtensionSet {
        std::tuple<Groups...> groups;

        constexpr auto Views() const & {
            return std::apply([](const auto&... group) {
                return std::array{ group.View()... };
            }, this->groups);
        }

        auto Views() const && = delete;
    };

    consteval auto extensions(auto... groups) {
        return ExtensionSet{ std::tuple{ groups... } };
    }
}