#pragma once
#include <winrt/PersonalEventsBuilder.WinRt.enums.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>
#include <winrt/Windows.Foundation.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Forms/FormModel.h>

#include <string_view>
#include <utility>
#include <memory>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct FormField : winrt::implements<FormField, WinRt::IFormField> {
        using FormFieldDesc_t = ::unitoffice::personaleventsbuilder::core::presentation::forms::FormFieldDesc;
        using ChangedFn_t = ::unitoffice::personaleventsbuilder::core::presentation::forms::FieldValue::ChangedFn_t;
        using Handler_t = Windows::Foundation::EventHandler<winrt::hstring>;

        explicit FormField(FormFieldDesc_t formFieldDesc)
            : formFieldDesc{ std::move(formFieldDesc) } {
        }

        WinRt::FormFieldDesc FormFieldDesc() const {
            return {
                .Caption = winrt::hstring{ this->formFieldDesc.caption },
                .Placement = static_cast<WinRt::enums::Placement>(this->formFieldDesc.placement),
                .IsReadOnly = this->formFieldDesc.isReadOnly,
            };
        }

        winrt::hstring Value() const {
            return winrt::hstring{ this->formFieldDesc.fieldValue->Get() };
        }

        void Value(winrt::hstring const& value) {
            if (this->formFieldDesc.fieldValue->Get() != std::wstring_view{ value }) {
                this->formFieldDesc.SetValue(std::wstring{ value });
            }
        }

        winrt::event_token ValueChanged(Handler_t const& handler) {
            if (!this->subscription) {
                this->subscription = this->formFieldDesc.fieldValue->Subscribe([weak = this->get_weak()] {
                    if (auto self = weak.get()) {
                        self->valueChanged(*self, self->Value());
                    }
                });
            }
            return this->valueChanged.add(handler);
        }

        void ValueChanged(winrt::event_token const& token) noexcept {
            this->valueChanged.remove(token);
        }

    private:
        FormFieldDesc_t formFieldDesc;
        winrt::event<Handler_t> valueChanged;
        std::shared_ptr<ChangedFn_t> subscription;
    };
}