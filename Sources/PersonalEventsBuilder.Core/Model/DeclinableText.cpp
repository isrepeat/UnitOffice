#include "UnitOffice/PersonalEventsBuilder.Core/Model/DeclinableText.h"

#include <UniversalDevKit/Diagnostic/Logging.h>

namespace unitoffice::personaleventsbuilder::core::model {
    const std::wstring& DeclinableText::OrNominative(const std::wstring& value) const noexcept {
        if (!value.empty() || this->nominative.empty()) {
            return value;
        }
        UDK_LOG_WARNING("PersonalEventsBuilder", L"Нет запрошенной падежной формы. В предпросмотре использован именительный падеж.");
        return this->nominative;
    }
}