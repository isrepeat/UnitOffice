#include "UnitOffice/Excel.Core/Workbook.h"

#import "libid:2A75196C-D9EB-4129-B803-931327F72D5C" rename_namespace("ado") rename("EOF", "EndOfFile")
#include <Windows.h>
#include <comdef.h>

#include <system_error>

#ifdef _DEBUG
#pragma comment(lib, "comsuppwd.lib")
#else
#pragma comment(lib, "comsuppw.lib")
#endif

namespace unitoffice::excel::core {
    namespace {
        struct ComApartment {
            HRESULT result = ::CoInitializeEx(nullptr, COINIT_MULTITHREADED);

            ComApartment() {
                if (FAILED(this->result) && this->result != RPC_E_CHANGED_MODE) {
                    throw std::system_error(this->result, std::system_category(), "COM initialization failed");
                }
            }

            ~ComApartment() {
                if (SUCCEEDED(this->result)) {
                    ::CoUninitialize();
                }
            }
        };
    }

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
        if (path.find(L'"') != std::wstring::npos) {
            throw std::invalid_argument("Invalid workbook path");
        }

        // Соединение живёт только до завершения чтения в текущем COM-апартаменте.
        try {
            ComApartment comApartment;
            ado::_ConnectionPtr connection{ __uuidof(ado::Connection) };
            const auto source = L"Provider=Microsoft.ACE.OLEDB.12.0;Mode=Read;Data Source=\"" + path
                + L"\";Extended Properties=\"Excel 12.0 Xml;HDR=YES;IMEX=1\";";
            connection->Open(source.c_str(), L"", L"", ado::adConnectUnspecified);

            // ACE связывает параметры в порядке появления знаков вопроса в SQL.
            ado::_CommandPtr command{ __uuidof(ado::Command) };
            command->ActiveConnection = connection;
            command->CommandType = ado::adCmdText;
            command->CommandText = sql.c_str();
            for (const auto& value : parameters) {
                if (value.size() > 255) {
                    throw std::length_error("Excel text parameter exceeds 255 characters");
                }
                command->Parameters->Append(command->CreateParameter(L"", ado::adVarWChar, ado::adParamInput, 255, _variant_t{ value.c_str() }));
            }

            // Копируем значения до освобождения Recordset.
            if (stopToken.stop_requested()) {
                return Table<std::wstring>::st_FromRows({}, {});
            }
            auto records = command->Execute(nullptr, nullptr, ado::adCmdText);
            std::vector<std::wstring> columns;
            std::vector<ado::FieldPtr> fields;
            const auto count = records->Fields->Count;
            for (long index = 0; index < count; ++index) {
                auto field = records->Fields->Item[_variant_t{ index }];
                columns.emplace_back(static_cast<const wchar_t*>(field->Name));
                fields.push_back(field);
            }
            std::vector<Table<std::wstring>::Row_t> rows;
            while (!records->EndOfFile) {
                if (stopToken.stop_requested()) {
                    return Table<std::wstring>::st_FromRows({}, {});
                }
                auto& row = rows.emplace_back();
                for (const auto& field : fields) {
                    auto value = field->Value;
                    if (value.vt == VT_NULL || value.vt == VT_EMPTY) {
                        row.emplace_back();
                    } else {
                        value.ChangeType(VT_BSTR);
                        row.emplace_back(value.bstrVal, ::SysStringLen(value.bstrVal));
                    }
                }
                records->MoveNext();
            }
            return Table<std::wstring>::st_FromRows(std::move(columns), std::move(rows));
        } catch (const _com_error& error) {
            throw std::system_error(error.Error(), std::system_category(), "Excel ADO query failed");
        }
    }
}