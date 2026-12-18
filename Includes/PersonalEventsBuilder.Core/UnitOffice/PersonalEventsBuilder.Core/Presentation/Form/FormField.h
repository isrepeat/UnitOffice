#pragma once
#include "../../Enums/Placement.h"
#include "../../Data/Field.h"

#include "FormFieldLayoutDesc.h"

#include <string_view>
#include <stdexcept>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    class FormField final {
    public:
        FormField(const FormFieldLayoutDesc& formFieldLayoutDesc, enums::Placement placement)
            : formFieldLayoutDesc{ formFieldLayoutDesc }
            , placement{ placement }
            , field{ formFieldLayoutDesc.fieldDesc } {
        }

        //
        // Api
        //
        const FormFieldLayoutDesc& GetDesc() const noexcept {
            return this->formFieldLayoutDesc;
        }

        const data::FieldDesc<std::wstring>& GetTransferDesc() const noexcept {
            return this->field.GetTransferDesc();
        }

        bool IsReadOnly() const noexcept {
            return this->formFieldLayoutDesc.isReadOnly;
        }

        std::wstring& GetData() {
            if (this->IsReadOnly()) {
                throw std::logic_error("Field is read-only");
            }
            return this->field.GetData();
        }

        const std::wstring& GetData() const noexcept {
            return this->field.GetData();
        }

        enums::Placement GetPlacement() const noexcept {
            return this->placement;
        }

        const std::wstring& GetValue() const noexcept {
            return this->GetData();
        }

        bool SetValue(std::wstring_view value) {
            if (this->GetValue() == value) {
                return false;
            }
            this->GetData() = value;
            return true;
        }

    private:
        FormFieldLayoutDesc formFieldLayoutDesc;
        enums::Placement placement;

        data::Field<std::wstring> field;
    };
}