#pragma once
#include <string>
#include <vector>

namespace unitoffice::excel::core::oledb {
    struct QueryResult {
        std::vector<std::wstring> columns;
        std::vector<std::vector<std::wstring>> rows;
    };
}