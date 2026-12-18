#pragma once
#include <vector>

namespace unitoffice::personaleventsbuilder::core::data {
    template<class TRecord>
    struct Table {
        std::vector<TRecord> rows;
    };
}