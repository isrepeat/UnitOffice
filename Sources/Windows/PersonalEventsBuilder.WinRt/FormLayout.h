#pragma once
#include <winrt/Windows.Foundation.Collections.h>

#include <UnitOffice/PersonalEventsBuilder.Core/FormTemplate.h>

#include "PlacedFormField.h"
#include "Table.h"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    namespace core = ::unitoffice::personaleventsbuilder::core;

    struct FormLayout : winrt::implements<FormLayout, WinRt::IFormLayout> {
        FormLayout(
            const core::model::ResolvedForm& resolvedForm,
            const core::FormTemplate& formTemplate,
            unitoffice::excel::core::Table<unitoffice::personaleventsbuilder::core::model::EventColumnMetadata> eventTable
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
            this->candidates = winrt::make<Table>(std::move(eventTable), resolvedForm.mainColumns);
        }

        auto Fields() const {
            return this->fields;
        }
        auto Candidates() const {
            return this->candidates;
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
        WinRt::ITable candidates{nullptr};
        winrt::Windows::Foundation::Collections::IVectorView<WinRt::IPlacedFormField> fields{nullptr};
    };
}