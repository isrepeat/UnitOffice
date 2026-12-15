#pragma once
#include "Placeholder.h"

#include <variant>
#include <string>
#include <vector>

namespace unitoffice::templates::core {
    using Paragraph_t = std::vector<std::variant<std::wstring, Placeholder>>;
}