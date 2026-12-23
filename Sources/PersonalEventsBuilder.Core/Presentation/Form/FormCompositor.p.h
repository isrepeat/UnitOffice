#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Style/StyleResolver.h"

#include "FormButtonLayoutDesc.p.h"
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

        template<const auto&... TDescs>
        static consteval auto st_Row() {
            return std::array{
                &TDescs...,
            };
        }

        template<typename TField, std::size_t TSize>
        static consteval auto st_Resolve(const std::array<const TField*, TSize>& formFieldLayoutDescs) {
            std::array<grid::GridRegion<const FormFieldLayoutDesc*>, TSize> fields{};
            // Размещаем поля подряд в порядке объявления.
            int column = 0;
            for (std::size_t i = 0; i < formFieldLayoutDescs.size(); ++i) {
                const auto& formFieldLayoutDesc = *formFieldLayoutDescs[i];
                const auto style = style::StyleResolver::st_Resolve(formFieldLayoutDesc);
                const int width = style.width.value();
                if (column > std::numeric_limits<int>::max() - width) {
                    throw "Invalid field extent";
                }
                for (std::size_t j = 0; j < i; ++j) {
                    if (fields[j].content->regionId == formFieldLayoutDesc.regionId) {
                        throw "Duplicate field ID in form group";
                    }
                }
                fields[i] = {
                    .bounds = { column, 0, width, style.height.value() },
                    .content = &formFieldLayoutDesc,
                    .presentation = { .showBackgroundGridLines = false },
                };
                column += width;
            }
            return fields;
        }

        template<std::size_t TSize>
        static consteval auto st_Resolve(const std::array<FormButtonLayoutDesc, TSize>& buttons) {
            std::array<grid::GridRegion<const FormButtonLayoutDesc*>, TSize> regions{};
            for (std::size_t i = 0; i < TSize; ++i) {
                const auto buttonStyle = style::StyleResolver::st_Resolve(buttons[i]);
                regions[i] = {
                    .bounds = { 0, 0, buttonStyle.width.value(), buttonStyle.height.value() },
                    .content = &buttons[i],
                };
            }
            return regions;
        }

        static consteval grid::RegionKey st_Anchor(grid::GroupKey groupKey, enums::RegionId regionId) {
            return {
                .group = groupKey,
                .id = regionId,
            };
        }

        static consteval auto st_Left(enums::GroupId groupId, auto content) {
            auto fields = FormCompositor::st_Resolve(content);
            return Group<fields.size()>{
                .placement = enums::Placement::Left,
                .groupId = groupId,
                .fields = fields,
                .anchor = std::nullopt,
            };
        }

        static consteval auto st_Right(enums::GroupId groupId, auto content) {
            auto fields = FormCompositor::st_Resolve(content);
            return Group<fields.size()>{
                .placement = enums::Placement::Right,
                .groupId = groupId,
                .fields = fields,
                .anchor = std::nullopt,
            };
        }

        static consteval auto st_Below(enums::GroupId groupId, grid::RegionKey regionKey, auto content) {
            auto fields = FormCompositor::st_Resolve(content);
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