#pragma once
#include <stdexcept>
#include <utility>

namespace unitoffice::personaleventsbuilder::core::data {
    template<class TValue>
    struct FieldDesc;

    template<class TValue>
    class Field {
    public:
        explicit Field(const FieldDesc<TValue>& fieldDesc, TValue value = {}, bool isReadOnly = false)
            : fieldDesc{ &fieldDesc }
            , value{ std::move(value) }
            , isReadOnly{ isReadOnly } {
        }

        Field(const FieldDesc<TValue>&&, TValue = {}, bool = false) = delete;

        //
        // Api
        //
        const FieldDesc<TValue>& GetTransferDesc() const noexcept {
            return *this->fieldDesc;
        }

        const TValue& GetValue() const noexcept {
            return this->value;
        }

        void SetValue(const TValue& value) {
            if (this->isReadOnly) {
                throw std::logic_error("Field is read-only");
            }
            this->value = value;
        }

    private:
        const FieldDesc<TValue>* fieldDesc;
        TValue value;
        bool isReadOnly;
    };
}