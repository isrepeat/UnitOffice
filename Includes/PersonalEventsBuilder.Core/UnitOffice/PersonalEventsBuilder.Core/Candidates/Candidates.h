#pragma once
#include "../Model/Hospital.h"
#include "../Model/Person.h"

#include <variant>
#include <vector>

namespace unitoffice::personaleventsbuilder::core {
    using Candidates_t = std::variant<
        std::monostate,
        std::vector<model::Person>,
        std::vector<model::Hospital>
    >;
}