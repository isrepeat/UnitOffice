#pragma once
#include <winrt/Windows.Foundation.Collections.h>

#include <UnitOffice/PersonalEventsBuilder.Core/FormTemplate.h>

#include "PlacedFormField.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    namespace core = ::unitoffice::personaleventsbuilder::core;

    struct FormLayout : winrt::implements<FormLayout, WinRt::IFormLayout> {
        FormLayout(
            const core::model::ResolvedForm& resolvedForm,
            const core::FormTemplate& formTemplate
        )
            : rowCount{ resolvedForm.rowCount }
            , lastColumn{ resolvedForm.lastColumn }
            , firstColumn{ resolvedForm.firstColumn }
            , center{ resolvedForm.center } {
            std::vector<WinRt::IPlacedFormField> items;
            for (const auto& field : resolvedForm.fields) {
                items.push_back(winrt::make<PlacedFormField>(field, formTemplate.Group(field.groupIndex)));
            }
            this->fields = winrt::single_threaded_vector(std::move(items)).GetView();
        }

        auto Fields() const {
            return this->fields;
        }
        int FirstColumn() const {
            return this->firstColumn;
        }
        int LastColumn() const {
            return this->lastColumn;
        }
        int RowCount() const {
            return this->rowCount;
        }
        double Center() const {
            return this->center;
        }

    private:
        int rowCount;
        int lastColumn;
        int firstColumn;
        double center;
        winrt::Windows::Foundation::Collections::IVectorView<WinRt::IPlacedFormField> fields{nullptr};
    };
}