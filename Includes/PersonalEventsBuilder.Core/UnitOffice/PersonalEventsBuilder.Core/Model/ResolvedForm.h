#pragma once
#include "PlacedField.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core::model {
    struct ResolvedForm {
        std::vector<PlacedField> fields;
        int firstColumn = 0;
        int lastColumn = 0;
        double center = 0;
        int rowCount = 1;
    };
}