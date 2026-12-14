#include "UnitOffice/Excel.Core/Workbook.h"

#include "OleDb/Query.p.h"

#include <stdexcept>
#include <utility>

namespace unitoffice::excel::core {
    //
    // Api
    //
    Table<std::wstring> Workbook::st_Query(
        const std::wstring& path,
        const std::wstring& sql,
        std::span<const std::wstring> parameters,
        std::stop_token stopToken
    ) {
        if (stopToken.stop_requested()) {
            return Table<std::wstring>::st_FromRows({}, {});
        }

        // Ограничения источника Excel и текстовых параметров ACE.
        if (path.find(L'"') != std::wstring::npos || path.find(L'\0') != std::wstring::npos) {
            throw std::invalid_argument("Invalid workbook path");
        }
        for (const auto& value : parameters) {
            if (value.size() > 255) {
                throw std::length_error("Excel text parameter exceeds 255 characters");
            }
        }

        // Открываем сохранённую книгу только для чтения.
        const auto source = L"Provider=Microsoft.ACE.OLEDB.12.0;Mode=Read;Data Source=\"" + path
            + L"\";Extended Properties=\"Excel 12.0 Xml;HDR=YES;IMEX=1\";";
        auto result = oledb::Query::st_Execute(source, sql, parameters, stopToken);
        return Table<std::wstring>::st_FromRows(std::move(result.columns), std::move(result.rows));
    }
}