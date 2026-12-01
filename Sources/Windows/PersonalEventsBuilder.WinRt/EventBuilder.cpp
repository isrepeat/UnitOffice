#include "EventBuilder.h"

#include <UniversalDevKit/Diagnostic/Logging.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>

#include "EventBuilder.g.cpp"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    namespace core = ::unitoffice::personaleventsbuilder::core;

    struct PlacedFormField : winrt::implements<PlacedFormField, WinRt::IPlacedFormField> {
        PlacedFormField(const core::PlacedField& placedField, const core::FormGroupTemplate& formGroupTemplate)
            : value(placedField.value) {
            const auto& area = placedField.area;
            const auto& field = formGroupTemplate.fields[placedField.fieldIndex];
            this->position = {winrt::hstring{field.id.empty() ? field.field : field.id}, winrt::hstring{formGroupTemplate.labelKey},
                static_cast<WinRt::FormPlacement>(formGroupTemplate.placement),
                area.column, area.row, area.right - area.column, area.bottom - area.row};
        }

        WinRt::FormPosition Position() const {
            return this->position;
        }

        winrt::hstring Value() const {
            return winrt::hstring{*this->value};
        }

        void Value(const winrt::hstring& value) {
            this->value->assign(value);
        }

    private:
        std::shared_ptr<std::wstring> value;
        WinRt::FormPosition position;
    };

    struct FormLayout : winrt::implements<FormLayout, WinRt::IFormLayout> {
        FormLayout(const core::ResolvedForm& resolvedForm, const core::FormTemplate& formTemplate)
            : firstColumn(resolvedForm.firstColumn), lastColumn(resolvedForm.lastColumn), center(resolvedForm.center), rowCount(resolvedForm.rowCount) {
            std::vector<WinRt::IPlacedFormField> items;
            for (const auto& field : resolvedForm.fields) {
                items.push_back(winrt::make<PlacedFormField>(field, formTemplate.Group(field.groupIndex)));
            }
            this->fields = winrt::single_threaded_vector(std::move(items)).GetView();
            std::vector<WinRt::FormColumn> columns;
            for (const auto& [start, index] : resolvedForm.mainColumns) {
                const auto& field = resolvedForm.fields[index];
                const bool primary = formTemplate.Group(field.groupIndex).placement == core::FormPlacement::Primary;
                columns.push_back({start, field.area.right - start, primary ? static_cast<int>(field.fieldIndex) : -1});
            }
            this->mainColumns = winrt::single_threaded_vector(std::move(columns)).GetView();
        }

        auto Fields() const {
            return this->fields;
        }
        auto MainColumns() const {
            return this->mainColumns;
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
        winrt::Windows::Foundation::Collections::IVectorView<WinRt::IPlacedFormField> fields{nullptr};
        winrt::Windows::Foundation::Collections::IVectorView<WinRt::FormColumn> mainColumns{nullptr};
        int firstColumn;
        int lastColumn;
        double center;
        int rowCount;
    };

    void EventBuilder::SetFormTemplate(
        winrt::array_view<WinRt::FormGroupTemplate const> groups,
        winrt::array_view<WinRt::FormFieldTemplate const> fields
    ) {
        std::vector<core::FormGroupTemplate> definitions;
        for (const auto& group : groups) {
            definitions.push_back({static_cast<core::FormPlacement>(group.Placement), static_cast<unsigned>(group.RequiredFeatures),
                std::wstring(group.Anchor), std::wstring(group.LabelKey), group.Row, group.Column, group.Vertical, {}});
        }
        for (const auto& field : fields) {
            definitions.at(field.GroupIndex).fields.push_back({std::wstring(field.Id), std::wstring(field.Field), field.Width, field.Height});
        }
        this->formTemplate = core::FormTemplate(std::move(definitions));
    }

    WinRt::IFormLayout EventBuilder::ResolveFormLayout() {
        const auto resolvedForm = this->eventBuilder.ResolveFormLayout(this->formTemplate);
        return winrt::make<FormLayout>(resolvedForm, this->formTemplate);
    }

    using StringListView = winrt::Windows::Foundation::Collections::IVectorView<winrt::hstring>;

    struct CandidateTable : winrt::implements<CandidateTable, WinRt::ICandidateTable> {
        explicit CandidateTable(const ::unitoffice::excel::core::Table& table) {
            std::vector<StringListView> rows;
            for (const auto& row : table.Rows()) {
                rows.push_back(CandidateTable::ProjectStrings(row.cells));
            }
            this->rows = winrt::single_threaded_vector(std::move(rows)).GetView();
        }

        winrt::Windows::Foundation::Collections::IVectorView<StringListView> Rows() const {
            return this->rows;
        }

    private:
        static StringListView ProjectStrings(const std::vector<std::wstring>& strings) {
            std::vector<winrt::hstring> values(strings.begin(), strings.end());
            return winrt::single_threaded_vector(std::move(values)).GetView();
        }

        winrt::Windows::Foundation::Collections::IVectorView<StringListView> rows{nullptr};
    };

    WinRt::ICandidateTable EventBuilder::GetCandidateTable() {
        return winrt::make<CandidateTable>(this->eventBuilder.GetCandidateTable());
    }

    static WinRt::EventModeDefinition ProjectMode(const core::EventModeDefinition& definition) {
        return {
            winrt::hstring{definition.id.value},
            static_cast<WinRt::EventModeGroup>(definition.group),
            static_cast<WinRt::EventModeSet>(definition.set),
            winrt::hstring{definition.formProfileName}
        };
    }

    WinRt::EventModeDefinition EventBuilder::SelectedMode() {
        return ProjectMode(this->eventBuilder.SelectedMode());
    }

    winrt::com_array<WinRt::EventModeDefinition> EventBuilder::GetModes() {
        auto const& modes = this->eventBuilder.Catalog().Modes();
        std::vector<WinRt::EventModeDefinition> definitions;
        for (const auto& mode : modes) {
            definitions.push_back(ProjectMode(mode));
        }
        return winrt::com_array<WinRt::EventModeDefinition>(definitions.begin(), definitions.end());
    }

    void EventBuilder::SelectMode(winrt::hstring const& id) {
        this->eventBuilder.SelectMode({std::wstring{id}});
    }

    void EventBuilder::AddModesFromJson(winrt::hstring const& json) {
        auto entries = winrt::Windows::Data::Json::JsonObject::Parse(json).GetNamedArray(L"modes");
        std::vector<core::EventModeDefinition> definitions;
        for (const auto& entry : entries) {
            auto object = entry.GetObject();
            auto id = object.GetNamedString(L"id");
            auto group = object.GetNamedString(L"group");
            auto set = object.GetNamedString(L"set");
            auto formProfileName = object.HasKey(L"formProfileName")
                ? object.GetNamedString(L"formProfileName")
                : object.GetNamedString(L"formProfile", L"Primary");
            core::EventModeGroup eventModeGroup;
            if (group == L"Arrival") {
                eventModeGroup = core::EventModeGroup::Arrival;
            } else if (group == L"Departure") {
                eventModeGroup = core::EventModeGroup::Departure;
            } else if (group == L"StatusChange") {
                eventModeGroup = core::EventModeGroup::StatusChange;
            } else {
                throw winrt::hresult_invalid_argument(L"Unknown mode group: " + group);
            }
            if (set != L"Base" && set != L"Extended") {
                throw winrt::hresult_invalid_argument(L"Unknown mode set: " + set);
            }
            definitions.push_back({
                {std::wstring{id}},
                eventModeGroup,
                set == L"Base" ? core::EventModeSet::Base : core::EventModeSet::Extended,
                std::wstring{formProfileName}
            });
        }
        this->eventBuilder.Catalog().AddModes(definitions);
    }

    EventBuilder::EventBuilder() = default;

    bool EventBuilder::InitializeLogging(winrt::hstring const& filePath) {
        universaldevkit::diagnostic::LoggerOptions loggerOptions;
        loggerOptions.filePath = filePath.c_str();
        return universaldevkit::diagnostic::Logger::TryInitialize(loggerOptions);
    }

    void EventBuilder::LogInfo(winrt::hstring const& message) {
        UDK_LOG_INFO("PersonalEventsBuilder", L"{}", message.c_str());
        universaldevkit::diagnostic::Logger::Flush();
    }

    void EventBuilder::LogError(winrt::hstring const& message) {
        UDK_LOG_ERROR("PersonalEventsBuilder", L"{}", message.c_str());
        universaldevkit::diagnostic::Logger::Flush();
    }

    winrt::hstring EventBuilder::GetMessage() {
        return winrt::hstring{this->eventBuilder.GetMessage()};
    }
}