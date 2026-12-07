#pragma once
#include "../../Enums/FormFieldId.h"
#include "../../Enums/FormGroupId.h"
#include "../Grid/GridLayoutData.h"

#include <cstddef>

namespace unitoffice::personaleventsbuilder::core::presentation::forms {
    struct FormLayout : grid::GridLayoutData<enums::FormFieldId> {
        std::vector<enums::FormGroupId> belowGroups;

        const grid::GridRegion<enums::FormFieldId>* FindRegion(enums::FormFieldId id, std::size_t occurrence = 0) const {
            for (const auto& region : this->regions) {
                if (region.content == id) {
                    if (occurrence == 0) {
                        return &region;
                    }
                    --occurrence;
                }
            }
            return nullptr;
        }
    };
}