#include "Rowset.p.h"

#include <wrl/client.h>

#include <UniversalDevKit/Helpers/System/HResult.h>

#include "ColumnInfo.p.h"
#include "Accessor.p.h"
#include "RowBatch.p.h"
#include "Cell.p.h"

#include <cstddef>

namespace unitoffice::excel::core::oledb {
    //
    // Api
    //
    QueryResult Rowset::st_ReadRows(IRowset* rowsetImpl, std::stop_token stopToken) {
        // Один буфер значений переиспользуется для всех строк.
        QueryResult result;
        auto bindings = Rowset::st_BindColumns(rowsetImpl, result.columns);
        if (bindings.empty()) {
            return result;
        }
        std::vector<Cell> cells(bindings.size());
        Accessor accessor{ rowsetImpl, DBACCESSOR_ROWDATA, bindings, cells.size() * sizeof(Cell) };

        // Последняя неполная порция тоже содержит данные при DB_S_ENDOFROWSET.
        while (!stopToken.stop_requested()) {
            RowBatch batch{ rowsetImpl };
            auto handles = batch.handles.data();
            const auto status = rowsetImpl->GetNextRows(DB_NULL_HCHAPTER, 0, batch.handles.size(), &batch.count, &handles);
            universaldevkit::helpers::system::HResult::st_Check(status, "OLE DB GetNextRows");
            for (DBCOUNTITEM index = 0; index < batch.count; ++index) {
                if (stopToken.stop_requested()) {
                    return {};
                }
                universaldevkit::helpers::system::HResult::st_Check(rowsetImpl->GetData(handles[index], accessor.handle, cells.data()), "OLE DB GetData");
                auto& row = result.rows.emplace_back();
                row.reserve(cells.size());
                for (auto& cell : cells) {
                    row.push_back(cell.TakeText());
                }
            }
            if (!batch.count || status == DB_S_ENDOFROWSET) {
                return result;
            }
        }
        return {};
    }

    //
    // Internal
    //
    std::vector<DBBINDING> Rowset::st_BindColumns(IRowset* rowsetImpl, std::vector<std::wstring>& names) {
        Microsoft::WRL::ComPtr<IColumnsInfo> info;
        universaldevkit::helpers::system::HResult::st_Check(rowsetImpl->QueryInterface(IID_PPV_ARGS(&info)), "OLE DB IColumnsInfo");
        ColumnInfo columnInfo;
        universaldevkit::helpers::system::HResult::st_Check(info->GetColumnInfo(&columnInfo.count, &columnInfo.columns, &columnInfo.names), "OLE DB GetColumnInfo");

        // Пропускаем служебную закладку с номером ноль.
        std::vector<DBBINDING> bindings;
        for (DBORDINAL index = 0; index < columnInfo.count; ++index) {
            const auto& column = columnInfo.columns[index];
            if (!column.iOrdinal) {
                continue;
            }
            names.emplace_back(column.pwszName ? column.pwszName : L"");
            const auto offset = bindings.size() * sizeof(Cell);
            auto& binding = bindings.emplace_back();
            binding.iOrdinal = column.iOrdinal;
            binding.obValue = offset + offsetof(Cell, value);
            binding.obStatus = offset + offsetof(Cell, status);
            binding.dwPart = DBPART_STATUS | DBPART_VALUE;
            binding.dwMemOwner = DBMEMOWNER_CLIENTOWNED;
            binding.eParamIO = DBPARAMIO_NOTPARAM;
            binding.cbMaxLen = sizeof(VARIANT);
            binding.wType = DBTYPE_VARIANT;
        }
        return bindings;
    }
}