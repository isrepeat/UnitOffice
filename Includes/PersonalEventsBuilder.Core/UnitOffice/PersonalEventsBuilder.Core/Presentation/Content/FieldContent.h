#pragma once
#include <UniversalDevKit/Helpers/Event/Signal.h>

#include "../Form/FormFieldLayoutDesc.h"
#include "../../Enums/Placement.h"
#include "../../Data/Values.h"

#include <string_view>
#include <stdexcept>
#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::content {
    class FieldContent final {
    public:
        using ValueChanged_t = universaldevkit::helpers::event::Signal<void()>;
        using Subscription_t = std::shared_ptr<universaldevkit::helpers::event::ISubscriptionToken>;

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
            return this->valueStore->Get(this->formFieldLayoutDesc.valueId);
        }

        void Bind(const std::shared_ptr<data::ValueStore>& valueStore) {
            this->valueStore = valueStore;
        }

        [[nodiscard]] Subscription_t SubscribeValueChanged(const ValueChanged_t::HandlerFunc_t& handlerFunc) {
            return this->valueStore->Subscribe(this->formFieldLayoutDesc.valueId, handlerFunc);
        }

        bool SetValue(std::wstring_view newValue) {
            if (this->GetValue() == newValue) {
                return false;
            }
            if (this->formFieldLayoutDesc.isReadOnly) {
                throw std::logic_error("Field is read-only");
            }
            return this->valueStore->Set(this->formFieldLayoutDesc.valueId, newValue);
        }

    private:
        form::FormFieldLayoutDesc formFieldLayoutDesc;
        enums::Placement placement;

        std::shared_ptr<data::ValueStore> valueStore = std::make_shared<data::ValueStore>();
    };
}