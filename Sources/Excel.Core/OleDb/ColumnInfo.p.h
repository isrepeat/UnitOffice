#pragma once
#include <Windows.h>
#include <oledb.h>

namespace unitoffice::excel::core::oledb {
    struct ColumnInfo {
        OLECHAR* names{};
        DBORDINAL count{};
        DBCOLUMNINFO* columns{};

        ~ColumnInfo() {
            ::CoTaskMemFree(this->columns);
            ::CoTaskMemFree(this->names);
        }
    };
}