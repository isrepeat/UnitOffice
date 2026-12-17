#pragma once
#include "../../Enums/Placement.h"

#include "FieldDesc.h"

#include <string_view>
#include <stdexcept>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    class Field final : private FieldDesc {
    public:
        Field(const FieldDesc& fieldDesc, enums::Placement placement)
            : FieldDesc{ fieldDesc }
            , placement{ placement } {
        }

        const FieldDesc& GetDesc() const noexcept {
            return *this;
        }

        enums::Placement GetPlacement() const noexcept {
            return this->placement;
        }

        const std::wstring& GetValue() const noexcept {
            return this->value;
        }

        bool SetValue(std::wstring_view value) {
            if (this->value == value) {
                return false;
            }
            if (this->isReadOnly) {
                throw std::logic_error("Field is read-only");
            }
            this->value = value;
            return true;
        }

    private:
        enums::Placement placement;
        std::wstring value;
    };
}