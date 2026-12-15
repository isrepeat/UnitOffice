#include "EventBuilder.p.h"

#include <winrt/Windows.Foundation.h>

#include <UniversalDevKit/Diagnostic/Logging.h>
#include <UnitOffice/Templates.Core/TemplateError.h>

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

    EventBuilder::EventBuilder(winrt::hstring const& personnelPath, WinRt::OperationManager const& operationManager, WinRt::ResourceLookup const& resourceLookup)
        : operationManager{ operationManager ? operationManager : throw winrt::hresult_invalid_argument() }
        , eventBuilder{
            std::wstring{ personnelPath },
            winrt::get_self<implementation::OperationManager>(operationManager)->operationManager,
            [resourceLookup](std::wstring_view culture, std::wstring_view key) -> std::optional<std::wstring> {
                const auto value = resourceLookup(winrt::hstring{ culture }, winrt::hstring{ key });
                if (!value) {
                    return std::nullopt;
                }
                return std::wstring{ winrt::unbox_value<winrt::hstring>(value) };
            },
            [this] {
                this->draftChanged(*this, nullptr);
            }
        } {
    }

    WinRt::IGridLayoutData EventBuilder::GetFormLayout() {
        return interop::st_ToWinRt(this->eventBuilder.GetFormLayout());
    }

    WinRt::IGridLayoutData EventBuilder::AddDocument() {
        this->eventBuilder.AddDocument();
        return this->GetFormLayout();
    }

    bool EventBuilder::HasPreview() const {
        return !this->eventBuilder.SelectedMode().previewTemplateId.empty();
    }

    Windows::Foundation::IAsyncOperation<winrt::hstring> EventBuilder::RenderPreviewAsync(winrt::hstring directory, bool reload) {
        auto lifetime = this->get_strong();
        winrt::hstring text;
        auto operation = this->eventBuilder.BeginPreview(
            std::wstring{ directory },
            reload,
            [&text](const std::wstring& previewText) {
                text = winrt::hstring{ previewText };
            }
        );
        try {
            if (!(co_await udk::OperationRunner::RunAsync(std::move(operation)))) {
                throw winrt::hresult_canceled();
            }
        } catch (const ::unitoffice::templates::core::TemplateError& templateError) {
            throw winrt::hresult_invalid_argument{ winrt::hstring{ templateError.message } };
        }
        co_return text;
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

    winrt::event_token EventBuilder::DraftChanged(Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler) {
        return this->draftChanged.add(handler);
    }

    void EventBuilder::DraftChanged(winrt::event_token const& token) noexcept {
        this->draftChanged.remove(token);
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