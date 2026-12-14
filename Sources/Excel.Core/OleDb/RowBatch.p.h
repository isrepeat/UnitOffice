#pragma once
#include <Windows.h>
#include <oledb.h>

#include <array>

namespace unitoffice::excel::core::oledb {
    struct RowBatch {
        IRowset* rowsetImpl;
        DBCOUNTITEM count{};
        std::array<HROW, 64> handles{};

        ~RowBatch() {
            if (this->count) {
                this->rowsetImpl->ReleaseRows(this->count, this->handles.data(), nullptr, nullptr, nullptr);
            }
        }
    };
}