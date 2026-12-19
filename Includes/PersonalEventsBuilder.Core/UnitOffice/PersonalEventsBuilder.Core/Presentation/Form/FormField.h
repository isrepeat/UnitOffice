#pragma once
#include "../../Enums/Placement.h"

#include "FormFieldLayoutDesc.h"

#include <string_view>
#include <stdexcept>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    class FormField final {
    public:
        FormField(const FormFieldLayoutDesc& formFieldLayoutDesc, enums::Placement placement)
            : formFieldLayoutDesc{ formFieldLayoutDesc }
            , placement{ placement } {
        }

        //
        // Api
        //
        const FormFieldLayoutDesc& GetDesc() const noexcept {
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
        FormFieldLayoutDesc formFieldLayoutDesc;
        enums::Placement placement;
        std::wstring value;
    };
}