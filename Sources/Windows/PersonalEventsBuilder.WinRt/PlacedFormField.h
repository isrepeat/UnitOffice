#pragma once
#include <winrt/PersonalEventsBuilder.WinRt.Model.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Model/FormGroupTemplate.h>
#include <UnitOffice/PersonalEventsBuilder.Core/Model/PlacedField.h>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    namespace core = ::unitoffice::personaleventsbuilder::core;

    struct PlacedFormField : winrt::implements<PlacedFormField, WinRt::IPlacedFormField> {
        PlacedFormField(const core::model::PlacedField& placedField, const core::model::FormGroupTemplate& formGroupTemplate)
            : removableDocumentId{ placedField.removableDocumentId }
            , value{ placedField.value } {
            const auto& field = formGroupTemplate.fields[placedField.fieldIndex];
            this->captionResourceKey = field.CaptionResourceKey();
            this->id = winrt::hstring{field.id.empty() ? field.field : field.id};
            this->labelKey = winrt::hstring{formGroupTemplate.labelKey};
            this->placement = static_cast<WinRt::Model::FormPlacement>(formGroupTemplate.placement);
        }

        int RemovableDocumentId() const {
            return this->removableDocumentId;
        }

        winrt::hstring CaptionResourceKey() const {
            return this->captionResourceKey;
        }

        winrt::hstring Id() const {
            return this->id;
        }

        winrt::hstring LabelKey() const {
            return this->labelKey;
        }

        WinRt::Model::FormPlacement Placement() const {
            return this->placement;
        }

        winrt::hstring Value() const {
            return winrt::hstring{*this->value};
        }

        void Value(const winrt::hstring& value) {
            this->value->assign(value);
        }

    private:
        int removableDocumentId;
        winrt::hstring captionResourceKey;
        winrt::hstring id;
        winrt::hstring labelKey;
        WinRt::Model::FormPlacement placement;
        std::shared_ptr<std::wstring> value;
    };
}