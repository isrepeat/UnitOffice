#pragma once
#include <Windows.h>

#include <UniversalDevKit/Helpers/System/HResult.h>

namespace unitoffice::excel::core::oledb {
    struct ComApartment {
        HRESULT result = ::CoInitializeEx(nullptr, COINIT_MULTITHREADED);

        ComApartment() {
            if (this->result != RPC_E_CHANGED_MODE) {
                universaldevkit::helpers::system::HResult::st_Check(this->result, "COM initialization");
            }
        }

        ComApartment(const ComApartment&) = delete;
        ComApartment& operator=(const ComApartment&) = delete;

        ~ComApartment() {
            if (SUCCEEDED(this->result)) {
                ::CoUninitialize();
            }
        }
    };
}