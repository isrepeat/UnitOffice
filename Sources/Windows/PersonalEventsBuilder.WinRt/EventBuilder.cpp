#include "EventBuilder.h"

#include <UniversalDevKit/Diagnostic/Logging.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>

#include "EventBuilder.g.cpp"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    namespace core = ::unitoffice::personaleventsbuilder::core;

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