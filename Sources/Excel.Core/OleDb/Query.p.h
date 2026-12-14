#pragma once
#include "QueryResult.p.h"

#include <stop_token>
#include <string>
#include <span>

namespace unitoffice::excel::core::oledb {
    class Query {
    public:
        //
        // Api
        //
        // Текстовые параметры связываются с маркерами ? по порядку.
        static QueryResult st_Execute(
            const std::wstring& connectionString,
            const std::wstring& sql,
            std::span<const std::wstring> parameters = {},
            std::stop_token stopToken = {}
        );
    };
}