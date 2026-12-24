#pragma once
#include "ButtonContent.h"
#include "FieldContent.h"
#include "TableContent.h"

#include <variant>
#include <memory>

namespace unitoffice::personaleventsbuilder::core::presentation::content {
    using RegionContent_t = std::variant<std::shared_ptr<FieldContent>, ButtonContent, TableContent>;
}