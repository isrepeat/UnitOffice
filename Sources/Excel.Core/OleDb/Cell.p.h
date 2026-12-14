#pragma once
#include <Windows.h>
#include <oledb.h>

#include <string>

namespace unitoffice::excel::core::oledb {
    struct Cell {
        VARIANT value{};
        DBSTATUS status{};

        Cell() = default;
        Cell(const Cell&) = delete;
        Cell& operator=(const Cell&) = delete;

        ~Cell();
        std::wstring TakeText();
    };
}