#pragma once
#include "FormFieldTemplate.h"
#include "FormPlacement.h"

#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::model {
    struct FormGroupTemplate {
        FormPlacement placement;
        int requiredFeatures;
        std::wstring anchor;
        std::wstring labelKey;
        std::wstring itemsSource;
        int row;
        int column;
        bool vertical;
        std::vector<FormFieldTemplate> fields;
    };
}