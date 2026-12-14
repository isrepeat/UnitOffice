#include "Query.p.h"

#include "ComApartment.p.h"
#include "Command.p.h"
#include "Rowset.p.h"

#include <stdexcept>

#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oledb.lib")
#pragma comment(lib, "uuid.lib")

namespace unitoffice::excel::core::oledb {
    //
    // Api
    //
    QueryResult Query::st_Execute(
        const std::wstring& connectionString,
        const std::wstring& sql,
        std::span<const std::wstring> parameters,
        std::stop_token stopToken
    ) {
        if (stopToken.stop_requested()) {
            return {};
        }

        // Источник и все созданные им интерфейсы освобождаются до выхода из COM.
        ComApartment comApartment;
        Command command{ connectionString, sql };
        if (stopToken.stop_requested()) {
            return {};
        }

        // Синхронный вызов провайдера может завершиться уже после запроса отмены.
        auto rowset = command.Execute(parameters);
        if (stopToken.stop_requested()) {
            return {};
        }
        if (!rowset) {
            throw std::runtime_error("OLE DB query did not return a rowset");
        }
        return Rowset::st_ReadRows(rowset.Get(), stopToken);
    }
}