#pragma once
#include <wrl/client.h>
#include <Windows.h>
#include <oledb.h>

#include <string>
#include <span>

namespace unitoffice::excel::core::oledb {
    class Command {
    public:
        Command(const std::wstring& connectionString, const std::wstring& sql);

        //
        // Api
        //
        Microsoft::WRL::ComPtr<IRowset> Execute(std::span<const std::wstring> parameters) const;

    private:
        static Microsoft::WRL::ComPtr<IDBInitialize> st_Open(const std::wstring& connectionString);

    private:
        Microsoft::WRL::ComPtr<IDBInitialize> source;
        Microsoft::WRL::ComPtr<ICommandText> commandTextImpl;
    };
}