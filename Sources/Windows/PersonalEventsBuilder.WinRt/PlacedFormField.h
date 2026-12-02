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
            const auto& area = placedField.area;
            const auto& field = formGroupTemplate.fields[placedField.fieldIndex];
            this->captionResourceKey = field.CaptionResourceKey();
            this->position = {winrt::hstring{field.id.empty() ? field.field : field.id}, winrt::hstring{formGroupTemplate.labelKey},
                static_cast<WinRt::Model::FormPlacement>(formGroupTemplate.placement),
                area.column, area.row, area.right - area.column, area.bottom - area.row};
        }

        int RemovableDocumentId() const {
            return this->removableDocumentId;
        }

        winrt::hstring CaptionResourceKey() const {
            return this->captionResourceKey;
        }

        WinRt::Model::FormPosition Position() const {
            return this->position;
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
        WinRt::Model::FormPosition position;
        std::shared_ptr<std::wstring> value;
    };
}