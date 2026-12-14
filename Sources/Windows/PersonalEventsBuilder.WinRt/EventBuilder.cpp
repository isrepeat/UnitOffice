#include "EventBuilder.p.h"

#include <winrt/Windows.Foundation.h>

#include <UniversalDevKit/Diagnostic/Logging.h>

#include "Interop/GridLayoutInterop.p.h"
#include "Interop/EventModeInterop.p.h"
#include "Udk/OperationRunner.p.h"
#include "EventBuilder.g.cpp"
#include "OperationManager.p.h"
#include "FormField.p.h"

#include <utility>
#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    namespace udk = ::unitoffice::personaleventsbuilder::core::udk;

    EventBuilder::EventBuilder(winrt::hstring const& personnelPath, WinRt::OperationManager const& operationManager)
        : operationManager{ operationManager ? operationManager : throw winrt::hresult_invalid_argument() }
        , eventBuilder{ std::wstring{ personnelPath }, winrt::get_self<implementation::OperationManager>(operationManager)->operationManager } {
    }

    WinRt::IGridLayoutData EventBuilder::GetFormLayout() {
        return interop::st_ToWinRt(this->eventBuilder.GetFormLayout());
    }

    WinRt::IGridLayoutData EventBuilder::AddDocument() {
        this->eventBuilder.AddDocument();
        return this->GetFormLayout();
    }

    Windows::Foundation::IAsyncOperation<bool> EventBuilder::LoadSourcesAsync() {
        auto lifetime = this->get_strong();
        if (this->loadingSources) {
            throw winrt::hresult_illegal_method_call();
        }
        struct LoadingGuard {
            bool& loadingSources;

            ~LoadingGuard() {
                this->loadingSources = false;
            }
        };
        this->loadingSources = true;
        LoadingGuard loadingGuard{ this->loadingSources };
        co_return co_await udk::OperationRunner::RunAsync(this->eventBuilder.BeginSourceLoad());
    }

    Windows::Foundation::IAsyncAction EventBuilder::ConfirmFieldAsync(WinRt::IFormField field) {
        // Core сверяет привязку с текущим черновиком до перехода в пул потоков.
        if (!field) {
            throw winrt::hresult_invalid_argument();
        }
        auto lifetime = this->get_strong();
        auto operation = this->eventBuilder.ConfirmField(field.as<INativeFormField>()->FieldValue());
        if (operation) {
            co_await udk::OperationRunner::RunAsync(
                std::move(*operation),
                [this] {
                    this->candidatesChanged(*this, nullptr);
                }
            );
        }
    }

    winrt::event_token EventBuilder::CandidatesChanged(Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler) {
        return this->candidatesChanged.add(handler);
    }

    void EventBuilder::CandidatesChanged(winrt::event_token const& token) noexcept {
        this->candidatesChanged.remove(token);
    }

    void EventBuilder::ApplyCandidate(int32_t index) {
        this->eventBuilder.ApplyCandidate(index);
    }

    WinRt::IGridLayoutData EventBuilder::GetCandidateLayout() {
        return interop::st_ToWinRt(this->eventBuilder.GetCandidateLayout());
    }

    WinRt::EventModeDefinition EventBuilder::SelectedMode() {
        return interop::st_ToWinRt(this->eventBuilder.SelectedMode());
    }

    winrt::com_array<WinRt::EventModeDefinition> EventBuilder::GetModes() {
        auto const& modes = this->eventBuilder.Catalog().Modes();
        std::vector<WinRt::EventModeDefinition> definitions;
        for (const auto& mode : modes) {
            definitions.push_back(interop::st_ToWinRt(mode));
        }
        return winrt::com_array<WinRt::EventModeDefinition>(definitions.begin(), definitions.end());
    }

    void EventBuilder::SelectMode(winrt::hstring const& id) {
        this->eventBuilder.SelectMode({std::wstring{id}});
    }

    bool EventBuilder::st_InitializeLogging(winrt::hstring const& filePath) {
        universaldevkit::diagnostic::LoggerOptions loggerOptions;
        loggerOptions.filePath = filePath.c_str();
        return universaldevkit::diagnostic::Logger::TryInitialize(loggerOptions);
    }

    void EventBuilder::st_LogInfo(winrt::hstring const& message) {
        UDK_LOG_INFO("PersonalEventsBuilder", L"{}", message.c_str());
        universaldevkit::diagnostic::Logger::Flush();
    }

    void EventBuilder::st_LogError(winrt::hstring const& message) {
        UDK_LOG_ERROR("PersonalEventsBuilder", L"{}", message.c_str());
        universaldevkit::diagnostic::Logger::Flush();
    }
}