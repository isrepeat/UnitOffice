#pragma once
#include "../Geometry/WorkspaceGeometry.p.h"

#include "ExtensionSet.p.h"
#include "FieldSpec.p.h"
#include "Group.p.h"

#include <cstddef>
#include <limits>
#include <array>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form {
    class FormDescription {
    public:
        FormDescription() = delete;

        template<const auto&... Specs>
        static consteval auto st_Row() {
            return std::array{
                Specs...,
            };
        }

        template<std::size_t Size>
        static consteval auto st_Resolve(enums::GroupId groupId, const std::array<FieldSpec, Size>& fieldSpecs) {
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
                };
            }
            return fields;
        }

        static consteval grid::RegionKey st_Anchor(grid::GroupKey groupKey, enums::RegionId regionId) {
            return {
                .group = groupKey,
                .id = regionId,
            };
        }

        static consteval auto st_Left(enums::GroupId groupId, auto content) {
            auto fields = FormDescription::st_Resolve(groupId, content);
            return Group<fields.size()>{
                .placement = enums::Placement::Left,
                .groupId = groupId,
                .fields = fields,
                .anchor = std::nullopt,
            };
        }

        static consteval auto st_Right(enums::GroupId groupId, auto content) {
            auto fields = FormDescription::st_Resolve(groupId, content);
            return Group<fields.size()>{
                .placement = enums::Placement::Right,
                .groupId = groupId,
                .fields = fields,
                .anchor = std::nullopt,
            };
        }

        static consteval auto st_Below(enums::GroupId groupId, grid::RegionKey regionKey, auto content) {
            auto fields = FormDescription::st_Resolve(groupId, content);
            return Group<fields.size()>{
                .placement = enums::Placement::Below,
                .groupId = groupId,
                .fields = fields,
                .anchor = regionKey,
            };
        }

        static consteval auto st_Extensions(auto... groups) {
            return ExtensionSet{
                std::tuple{ groups... },
            };
        }
    };
}