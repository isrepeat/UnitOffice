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

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct FormField : winrt::implements<FormField, WinRt::IFormField, Microsoft::UI::Xaml::Data::INotifyPropertyChanged> {
        using FormFieldDesc_t = ::unitoffice::personaleventsbuilder::core::presentation::forms::FormFieldDesc;
        using Handler_t = Microsoft::UI::Xaml::Data::PropertyChangedEventHandler;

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
            return winrt::hstring{ *this->formFieldDesc.value };
        }

        void Value(winrt::hstring const& value) {
            if (*this->formFieldDesc.value != std::wstring_view{ value }) {
                if (this->formFieldDesc.isReadOnly) {
                    throw winrt::hresult_illegal_method_call();
                }
                *this->formFieldDesc.value = std::wstring_view{ value };
                this->propertyChanged(*this, Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{ L"Value" });
            }
        }

        winrt::event_token PropertyChanged(Handler_t const& handler) {
            return this->propertyChanged.add(handler);
        }

        void PropertyChanged(winrt::event_token const& token) noexcept {
            this->propertyChanged.remove(token);
        }

    private:
        FormFieldDesc_t formFieldDesc;
        winrt::event<Handler_t> propertyChanged;
    };
}