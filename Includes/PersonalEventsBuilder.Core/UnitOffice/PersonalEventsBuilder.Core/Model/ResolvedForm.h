#pragma once
#include "PlacedField.h"
#include "FormColumn.h"

#include <vector>
#include <map>

namespace unitoffice::personaleventsbuilder::core::model {
    struct ResolvedForm {
        std::vector<PlacedField> fields;
        std::map<int, FormColumn> mainColumns;
        int firstColumn = 0;
        int lastColumn = 0;
        double center = 0;
        int rowCount = 1;
    };
}