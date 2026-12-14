#pragma once
#include <unknwn.h>
#undef GetCurrentTime
#include <winrt/PersonalEventsBuilder.WinRt.enums.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>
#include <winrt/Microsoft.UI.Xaml.Data.h>
#include <winrt/Windows.Foundation.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Forms/FormModel.h>

#include <string_view>
#include <utility>
#include <memory>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    // Доступ к привязке остаётся внутри DLL и не попадает в публичный контракт WinRT.
    struct __declspec(uuid("8BFCF201-9426-43F7-BFFB-A81991EC2B16")) INativeFormField : ::IUnknown {
        virtual const ::unitoffice::personaleventsbuilder::core::presentation::forms::FieldValue& STDMETHODCALLTYPE FieldValue() noexcept = 0;
    };

    struct FormField : winrt::implements<FormField, WinRt::IFormField, Microsoft::UI::Xaml::Data::INotifyPropertyChanged, INativeFormField> {
        using FormFieldDesc_t = ::unitoffice::personaleventsbuilder::core::presentation::forms::FormFieldDesc;
        using ChangedFn_t = ::unitoffice::personaleventsbuilder::core::presentation::forms::FieldValue::ChangedFn_t;
        using Handler_t = Microsoft::UI::Xaml::Data::PropertyChangedEventHandler;

        explicit FormField(FormFieldDesc_t formFieldDesc)
            : formFieldDesc{ std::move(formFieldDesc) } {
        }

        const ::unitoffice::personaleventsbuilder::core::presentation::forms::FieldValue& STDMETHODCALLTYPE FieldValue() noexcept override {
            return *this->formFieldDesc.fieldValue;
        }

        WinRt::FormFieldDesc FormFieldDesc() const {
            return {
                .Caption = winrt::hstring{ this->formFieldDesc.caption },
                .Placement = static_cast<WinRt::enums::Placement>(this->formFieldDesc.placement),
                .IsReadOnly = this->formFieldDesc.isReadOnly,
                .TriggersCandidateSearch = this->formFieldDesc.triggersCandidateSearch,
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

        winrt::event_token PropertyChanged(Handler_t const& handler) {
            if (!this->subscription) {
                this->subscription = this->formFieldDesc.fieldValue->Subscribe([weak = this->get_weak()] {
                    if (auto self = weak.get()) {
                        self->propertyChanged(*self, Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{ L"Value" });
                    }
                });
            }
            return this->propertyChanged.add(handler);
        }

        void PropertyChanged(winrt::event_token const& token) noexcept {
            this->propertyChanged.remove(token);
            if (!this->propertyChanged) {
                this->subscription.reset();
            }
        }

    private:
        FormFieldDesc_t formFieldDesc;
        winrt::event<Handler_t> propertyChanged;
        std::shared_ptr<ChangedFn_t> subscription;
    };
}