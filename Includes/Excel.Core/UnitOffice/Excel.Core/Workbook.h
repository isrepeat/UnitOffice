#pragma once
#include <UnitOffice/Excel.Core/Export.g.h>

#include "Query.h"
#include "Table.h"

#include <stop_token>

namespace unitoffice::excel::core {
    class Workbook {
    public:
        //
        // Api
        //
        static UNIVERSALDEVKIT_EXCEL_CORE_API Table<std::wstring> st_Query(
            const std::wstring& path,
            const std::wstring& sql,
            std::span<const std::wstring> parameters = {},
            std::stop_token stopToken = {}
        );

        template<class... TArguments>
        static Table<std::wstring> st_Query(
            const std::wstring& path,
            const Query<TArguments...>& query,
            std::span<const std::wstring> parameters = {},
            std::stop_token stopToken = {}
        ) {
            return Workbook::st_Query(
                path,
                query.BuildSql(),
                parameters,
                stopToken
            );
        }
    };
}