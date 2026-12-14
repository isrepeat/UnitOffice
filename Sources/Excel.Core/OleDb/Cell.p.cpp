#include "Cell.p.h"

#include <UniversalDevKit/Helpers/System/HResult.h>

#include <stdexcept>

namespace unitoffice::excel::core::oledb {
    Cell::~Cell() {
        ::VariantClear(&this->value);
    }

    std::wstring Cell::TakeText() {
        if (this->status == DBSTATUS_S_ISNULL) {
            return {};
        }
        if (this->status != DBSTATUS_S_OK) {
            throw std::runtime_error("OLE DB column read failed, status " + std::to_string(this->status));
        }
        if (this->value.vt == VT_EMPTY || this->value.vt == VT_NULL) {
            return {};
        }
        if (this->value.vt != VT_BSTR) {
            universaldevkit::helpers::system::HResult::st_Check(::VariantChangeType(&this->value, &this->value, 0, VT_BSTR), "OLE DB text conversion");
        }
        const auto text = this->value.bstrVal;
        std::wstring result = text ? std::wstring{ text, ::SysStringLen(text) } : std::wstring{};
        ::VariantClear(&this->value);
        return result;
    }
}