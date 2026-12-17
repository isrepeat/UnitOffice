#pragma once
#include "Geometry/FormGeometry.p.h"
#include "ExtensionSet.p.h"
#include "Group.p.h"

#include <cstddef>
#include <limits>
#include <array>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    class FormCompositor {
    public:
        FormCompositor() = delete;

        template<const auto&... Descs>
        static consteval auto st_Row() {
            return std::array{
                Descs...,
            };
        }

        template<std::size_t Size>
        static consteval auto st_Resolve(enums::GroupId groupId, const std::array<FieldDesc, Size>& fieldDescs) {
            std::array<grid::GridRegion<FieldDesc>, Size> fields{};
            // Размещаем поля подряд в порядке объявления.
            int column = 0;
            for (std::size_t i = 0; i < fieldDescs.size(); ++i) {
                const auto& fieldDesc = fieldDescs[i];
                const auto style = geometry::styleSheet.Resolve(geometry::Context{ enums::Element::Field, groupId, fieldDesc.regionId });
                const int width = style.width.value();
                if (column > std::numeric_limits<int>::max() - width) {
                    throw "Invalid field extent";
                }
                for (std::size_t j = 0; j < i; ++j) {
                    if (fields[j].data.regionId == fieldDesc.regionId) {
                        throw "Duplicate field ID in form group";
                    }
                }
                fields[i] = {
                    .bounds = { column, 0, width, style.height.value() },
                    .data = fieldDesc,
                    .presentation = { .showBackgroundGridLines = false },
                };
                column += width;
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
            auto fields = FormCompositor::st_Resolve(groupId, content);
            return Group<fields.size()>{
                .placement = enums::Placement::Left,
                .groupId = groupId,
                .fields = fields,
                .anchor = std::nullopt,
            };
        }

        static consteval auto st_Right(enums::GroupId groupId, auto content) {
            auto fields = FormCompositor::st_Resolve(groupId, content);
            return Group<fields.size()>{
                .placement = enums::Placement::Right,
                .groupId = groupId,
                .fields = fields,
                .anchor = std::nullopt,
            };
        }

        static consteval auto st_Below(enums::GroupId groupId, grid::RegionKey regionKey, auto content) {
            auto fields = FormCompositor::st_Resolve(groupId, content);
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