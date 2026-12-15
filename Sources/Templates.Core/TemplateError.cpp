#include "UnitOffice/Templates.Core/TemplateError.h"

#include <format>

namespace unitoffice::templates::core {
    TemplateError::TemplateError(std::wstring_view source, Location location, std::wstring_view reason)
        : std::runtime_error{ "Template error" }
        , location{ location }
        , message{ std::format(L"{}({}, {}): {}", source, location.line, location.column, reason) } {
    }
}