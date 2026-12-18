#pragma once
#include "../../Enums/Placement.h"

#include "FormFieldLayoutDesc.h"

#include <string_view>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    class FormField final {
    public:
        FormField(const FormFieldLayoutDesc& formFieldLayoutDesc, enums::Placement placement)
            : formFieldLayoutDesc{ formFieldLayoutDesc }
            , placement{ placement }
            , field{ formFieldLayoutDesc.fieldDesc, {}, formFieldLayoutDesc.isReadOnly } {
        }

        //
        // Api
        //
        const FormFieldLayoutDesc& GetDesc() const noexcept {
            return this->formFieldLayoutDesc;
        }

        data::Field<std::wstring>& GetData() noexcept {
            return this->field;
        }

        const data::Field<std::wstring>& GetData() const noexcept {
            return this->field;
        }

        enums::Placement GetPlacement() const noexcept {
            return this->placement;
        }

        const std::wstring& GetValue() const noexcept {
            return this->field.GetValue();
        }

        bool SetValue(std::wstring_view value) {
            if (this->GetValue() == value) {
                return false;
            }
            this->field.SetValue(std::wstring{ value });
            return true;
        }

    private:
        FormFieldLayoutDesc formFieldLayoutDesc;
        enums::Placement placement;

        data::Field<std::wstring> field;
    };
}