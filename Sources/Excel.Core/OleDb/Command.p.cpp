#include "Command.p.h"

#include <msdasc.h>

#include <UniversalDevKit/Helpers/System/HResult.h>

#include "Parameter.p.h"
#include "Accessor.p.h"

#include <limits>
#include <vector>

namespace unitoffice::excel::core::oledb {
    Command::Command(const std::wstring& connectionString, const std::wstring& sql)
        : source{ Command::st_Open(connectionString) } {
        Microsoft::WRL::ComPtr<IDBCreateSession> sessions;
        universaldevkit::helpers::system::HResult::st_Check(this->source->QueryInterface(IID_PPV_ARGS(&sessions)), "OLE DB IDBCreateSession");
        Microsoft::WRL::ComPtr<IDBCreateCommand> commands;
        universaldevkit::helpers::system::HResult::st_Check(sessions->CreateSession(nullptr, IID_IDBCreateCommand, &commands), "OLE DB CreateSession");
        universaldevkit::helpers::system::HResult::st_Check(commands->CreateCommand(nullptr, IID_ICommandText, &this->commandTextImpl), "OLE DB CreateCommand");
        universaldevkit::helpers::system::HResult::st_Check(this->commandTextImpl->SetCommandText(DBGUID_DEFAULT, sql.c_str()), "OLE DB SetCommandText");
    }

    //
    // Api
    //
    Microsoft::WRL::ComPtr<IRowset> Command::Execute(std::span<const std::wstring> parameters) const {
        Microsoft::WRL::ComPtr<IRowset> rowset;
        if (parameters.empty()) {
            universaldevkit::helpers::system::HResult::st_Check(this->commandTextImpl->Execute(nullptr, IID_IRowset, nullptr, nullptr, &rowset), "OLE DB Execute");
            return rowset;
        }

        // Номера параметров начинаются с единицы. Буфер владеет строками до завершения Execute.
        std::vector<Parameter> parameterValues(parameters.size());
        std::vector<DBBINDING> bindings(parameters.size());
        for (std::size_t index = 0; index < parameters.size(); ++index) {
            const auto& text = parameters[index];
            if (text.size() > (std::numeric_limits<UINT>::max)() / sizeof(wchar_t)) {
                throw std::length_error("OLE DB parameter is too long");
            }
            parameterValues[index].value = ::SysAllocStringLen(text.data(), static_cast<UINT>(text.size()));
            if (!parameterValues[index].value) {
                throw std::bad_alloc{};
            }
            auto& binding = bindings[index];
            binding.iOrdinal = index + 1;
            binding.obValue = index * sizeof(Parameter);
            binding.dwPart = DBPART_VALUE;
            binding.dwMemOwner = DBMEMOWNER_CLIENTOWNED;
            binding.eParamIO = DBPARAMIO_INPUT;
            binding.cbMaxLen = sizeof(BSTR);
            binding.wType = DBTYPE_BSTR;
        }

        // Один набор позиционных параметров для одного исполнения команды.
        Accessor accessor{ this->commandTextImpl.Get(), DBACCESSOR_PARAMETERDATA, bindings, parameterValues.size() * sizeof(Parameter) };
        DBPARAMS params{ parameterValues.data(), 1, accessor.handle };
        universaldevkit::helpers::system::HResult::st_Check(this->commandTextImpl->Execute(nullptr, IID_IRowset, &params, nullptr, &rowset), "OLE DB parameterized Execute");
        return rowset;
    }

    //
    // Internal
    //
    Microsoft::WRL::ComPtr<IDBInitialize> Command::st_Open(const std::wstring& connectionString) {
        // Получаем интерфейс источника по строке подключения.
        Microsoft::WRL::ComPtr<IDataInitialize> initializer;
        universaldevkit::helpers::system::HResult::st_Check(
            ::CoCreateInstance(
                CLSID_MSDAINITIALIZE,
                nullptr,
                CLSCTX_INPROC_SERVER,
                IID_PPV_ARGS(&initializer)
            ),
            "OLE DB data initialization service"
        );
        Microsoft::WRL::ComPtr<IDBInitialize> source;
        universaldevkit::helpers::system::HResult::st_Check(
            initializer->GetDataSource(
                nullptr,
                CLSCTX_INPROC_SERVER,
                connectionString.c_str(),
                IID_IDBInitialize,
                &source
            ),
            "OLE DB GetDataSource"
        );

        // Провайдер открывает источник после применения всех свойств.
        universaldevkit::helpers::system::HResult::st_Check(source->Initialize(), "OLE DB Initialize");
        return source;
    }
}