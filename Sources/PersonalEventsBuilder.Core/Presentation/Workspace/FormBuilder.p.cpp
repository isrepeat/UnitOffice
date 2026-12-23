#include "FormBuilder.p.h"

#include "../Grid/GridLayout.p.h"

#include "FormComposition.p.h"

#include <algorithm>
#include <stdexcept>
#include <memory>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        using Layout_t = grid::GridLayout<RegionContent_t>;
        using Group_t = grid::GridGroup<RegionContent_t>;

        Group_t CreateFieldGroup(
            enums::GroupId groupId,
            std::span<const grid::GridRegion<const form::FormFieldLayoutDesc*>> fields,
            enums::Placement placement
        ) {
            Group_t group{ groupId, {} };
            for (const auto& [bounds, formFieldLayoutDesc, presentation] : fields) {
                group.items.push_back({
                    .id = formFieldLayoutDesc->regionId,
                    .region = {
                        .bounds = bounds,
                        .content = std::make_shared<FieldContent>(*formFieldLayoutDesc, placement),
                        .presentation = presentation,
                    },
                });
            }
            return group;
        }

        Group_t CreateButtonGroup(const grid::GridRegion<const form::FormButtonLayoutDesc*>& gridRegion) {
            const auto& [bounds, formButtonLayoutDesc, presentation] = gridRegion;
            return {
                .id = formButtonLayoutDesc->groupId,
                .items = {{
                    .id = formButtonLayoutDesc->regionId,
                    .region = {
                        .bounds = bounds,
                        .content = ButtonContent{ formButtonLayoutDesc->regionId },
                        .presentation = presentation,
                    },
                }},
            };
        }

        const form::Extension& FindExtension(enums::GroupId groupId) {
            const auto& extensions = FormComposition::extensionViews;
            const auto found = std::ranges::find(extensions, groupId, &form::Extension::groupId);
            if (found == extensions.end()) {
                throw std::invalid_argument("Unknown form group");
            }
            return *found;
        }
    } // namespace details

    //
    // Api
    //
    GridLayout_t FormBuilder::st_CreateLayout(std::span<const enums::GroupId> groups) {
        GridLayout_t data{};
        data.contentBounds = FormComposition::formBounds;
        details::Layout_t layout{ data };
        const auto root = layout.Add(
            details::CreateFieldGroup(enums::GroupId::Form, FormComposition::primary, enums::Placement::Primary),
            grid::GridPoint{ 0, 0 }
        );

        // Слева добавляем группы в обратном порядке, начиная с ближайшей к основной строке.
        auto left = root;
        for (auto it = groups.rbegin(); it != groups.rend(); ++it) {
            const auto& extension = details::FindExtension(*it);
            if (extension.placement == enums::Placement::Left) {
                left = layout.Add(
                    details::CreateFieldGroup(extension.groupId, extension.fields, extension.placement),
                    grid::GridPlacement{ left, enums::GridDirection::Left }
                );
            }
        }

        // Справа группы следуют в порядке, заданном режимом.
        auto right = root;
        for (const auto id : groups) {
            const auto& extension = details::FindExtension(id);
            if (extension.placement == enums::Placement::Right) {
                right = layout.Add(
                    details::CreateFieldGroup(extension.groupId, extension.fields, extension.placement),
                    grid::GridPlacement{ right, enums::GridDirection::Right }
                );
            }
        }

        // Размещаем кнопки относительно полей формы.
        for (const auto& button : FormComposition::buttons) {
            layout.Add(details::CreateButtonGroup(button), button.content->gridPlacement);
        }
        return data;
    }

    void FormBuilder::st_AppendDocument(GridLayout_t& layout) {
        const auto& extension = details::FindExtension(enums::GroupId::FormExDocument);
        details::Layout_t{ layout }.Add(
            details::CreateFieldGroup(extension.groupId, extension.fields, extension.placement),
            grid::GridPlacement{
                .anchor = extension.anchor.value(),
                .direction = enums::GridDirection::Below,
                .collisionPolicy = enums::CollisionPolicy::FindFree,
            }
        );
    }
}