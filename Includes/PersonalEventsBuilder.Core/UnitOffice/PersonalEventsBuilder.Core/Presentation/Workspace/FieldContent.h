#pragma once
#include "../Form/FormFieldLayoutDesc.h"
#include "../../Enums/Placement.h"

#include <string_view>
#include <stdexcept>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    class FieldContent final {
    public:
        FieldContent(const form::FormFieldLayoutDesc& formFieldLayoutDesc, enums::Placement placement)
            : formFieldLayoutDesc{ formFieldLayoutDesc }
            , placement{ placement } {
        }

        //
        // Api
        //
        const form::FormFieldLayoutDesc& GetDesc() const noexcept {
            return this->formFieldLayoutDesc;
        }

        enums::Placement GetPlacement() const noexcept {
            return this->placement;
        }

        const std::wstring& GetValue() const noexcept {
            return this->value;
        }

        bool SetValue(std::wstring_view newValue) {
            if (this->GetValue() == newValue) {
                return false;
            }
            if (this->formFieldLayoutDesc.isReadOnly) {
                throw std::logic_error("Field is read-only");
            }
            this->value = newValue;
            return true;
        }

    private:
        form::FormFieldLayoutDesc formFieldLayoutDesc;
        enums::Placement placement;
        std::wstring value;
    };
}