#pragma once
#include "PresentedTable.h"

#include <variant>

namespace unitoffice::personaleventsbuilder::core {
    using GridContent = std::variant<std::monostate, PresentedTable>;
}