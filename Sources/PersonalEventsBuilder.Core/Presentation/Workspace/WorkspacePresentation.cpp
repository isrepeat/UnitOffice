#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include "../../Definitions/FormComposition.p.h"

#include <algorithm>
#include <stdexcept>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        using Layout_t = grid::GridLayout<forms::FormRegionData_t>;
        using Group_t = grid::GridGroup<forms::FormRegionData_t>;

        Group_t CreateFieldGroup(enums::GroupId groupId, std::span<const form::Field> fields, enums::Placement placement) {
            Group_t group{ groupId, {} };
            for (const auto& field : fields) {
                group.items.push_back({
                    .id = field.regionId,
                    .region = {
                        .bounds = { field.column, 0, field.width, field.height },
                        .data = forms::FormFieldDesc{
                            .caption = field.caption,
                            .placement = placement,
                        },
                        .presentation = { .showBackgroundGridLines = false },
                    },
                });
            }
            return group;
        }

        const form::Extension& FindExtension(enums::GroupId groupId) {
            const auto& extensions = form::composition::extensionViews;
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
    forms::FormLayout_t WorkspacePresentation::st_CreateFormLayout(std::span<const enums::GroupId> groups) {
        forms::FormLayout_t data{};
        data.contentBounds = geometry::formBounds;
        details::Layout_t layout{ data };
        const auto root = layout.Add(
            details::CreateFieldGroup(enums::GroupId::Form, form::composition::primary, enums::Placement::Primary),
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
        for (const auto& button : form::composition::buttons) {
            layout.Add(button.CreateGroup(), button.gridPlacement);
        }
        return data;
    }

    void WorkspacePresentation::st_AppendDocument(forms::FormLayout_t& layout) {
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