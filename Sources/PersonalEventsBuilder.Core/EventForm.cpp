#include "UnitOffice/PersonalEventsBuilder.Core/EventForm.h"

#include <UniversalDevKit/Helpers/Text/Unicode.h>

#include <stdexcept>

namespace unitoffice::personaleventsbuilder::core {
    const std::shared_ptr<std::wstring>& EventForm::GetField(const std::wstring& key, int features) const {
        const auto it = this->values.find(key);
        if (it == this->values.end()) {
            throw std::invalid_argument("Unknown form field: " + universaldevkit::helpers::text::Unicode::ToUtf8(key));
        }
        if ((features & it->second.requiredFeatures) != it->second.requiredFeatures) {
            throw std::invalid_argument("Unavailable form field: " + universaldevkit::helpers::text::Unicode::ToUtf8(key));
        }
        return it->second.value;
    }
}