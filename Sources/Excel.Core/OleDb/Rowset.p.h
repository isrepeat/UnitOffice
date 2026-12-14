#pragma once
#include <Windows.h>
#include <oledb.h>

#include "QueryResult.p.h"

#include <stop_token>

namespace unitoffice::excel::core::oledb {
    class Rowset {
    public:
        //
        // Api
        //
        static QueryResult st_ReadRows(IRowset* rowsetImpl, std::stop_token stopToken);

    private:
        static std::vector<DBBINDING> st_BindColumns(IRowset* rowsetImpl, std::vector<std::wstring>& names);
    };
}