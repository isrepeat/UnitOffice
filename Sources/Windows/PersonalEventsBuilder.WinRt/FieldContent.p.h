#pragma once
#include <unknwn.h>
#undef GetCurrentTime
#include <winrt/PersonalEventsBuilder.WinRt.enums.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>
#include <winrt/Microsoft.UI.Xaml.Data.h>
#include <winrt/Windows.Foundation.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Content/FieldContent.h>
#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>

#include <string_view>
#include <stdexcept>
#include <utility>
#include <memory>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct FieldContent : winrt::implements<FieldContent, WinRt::IFieldContent, Microsoft::UI::Xaml::Data::INotifyPropertyChanged> {
        using Field_t = ::unitoffice::personaleventsbuilder::core::presentation::content::FieldContent;
        using HandlerFn_t = Microsoft::UI::Xaml::Data::PropertyChangedEventHandler;

        explicit FieldContent(std::shared_ptr<Field_t> field)
            : field{ std::move(field) } {
            this->subscription = this->field->SubscribeValueChanged([weak = this->get_weak()] {
                if (auto self = weak.get()) {
                    self->propertyChanged(*self, Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{ L"Value" });
                }
            });
        }

        WinRt::FormFieldDesc FormFieldDesc() const {
            return {
                .Id = static_cast<WinRt::enums::RegionId>(this->field->GetDesc().regionId),
                .Caption = winrt::hstring{ this->field->GetDesc().caption },
                .Placement = static_cast<WinRt::enums::Placement>(this->field->GetPlacement()),
                .IsReadOnly = this->field->GetDesc().isReadOnly,
                .TriggersCandidateSearch = ::unitoffice::personaleventsbuilder::core::EventBuilder::st_SupportsSearch(this->field->GetDesc().regionId),
            };
        }

        winrt::hstring Value() const {
            return winrt::hstring{ this->field->GetValue() };
        }

        void Value(winrt::hstring const& value) {
            try {
                if (!this->field->SetValue(std::wstring_view{ value })) {
                    return;
                }
            } catch (const std::logic_error&) {
                throw winrt::hresult_illegal_method_call();
            }
        }

        winrt::event_token PropertyChanged(HandlerFn_t const& handlerFn) {
            return this->propertyChanged.add(handlerFn);
        }

        void PropertyChanged(winrt::event_token const& token) noexcept {
            this->propertyChanged.remove(token);
        }

    private:
        std::shared_ptr<Field_t> field;
        winrt::event<HandlerFn_t> propertyChanged;
        ::unitoffice::personaleventsbuilder::core::data::EventDraft::SubscriptionToken_t subscription;
    };
}