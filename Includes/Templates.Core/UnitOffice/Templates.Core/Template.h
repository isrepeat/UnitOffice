#pragma once
#include "Paragraph.h"

#include <string>
#include <vector>

namespace unitoffice::templates::core {
    struct Template {
        std::wstring source;
        std::wstring id;
        std::wstring culture;
        std::vector<Paragraph_t> paragraphs;
    };
}