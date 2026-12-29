#include "EventBuilder.p.h"

#include <winrt/Windows.Foundation.h>

#include <UniversalDevKit/Diagnostic/Logging.h>
#include <UnitOffice/Templates.Core/TemplateError.h>

#include "Interop/GridLayoutInterop.p.h"
#include "Interop/EventModeInterop.p.h"
#include "Udk/Operations/OperationManager.p.h"
#include "Udk/Operations/OperationRunner.p.h"
#include "WorkspaceLayout.p.h"
#include "EventBuilder.g.cpp"

#include <utility>
#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    EventBuilder::EventBuilder(WinRt::Udk::Operations::OperationManager const& operationManager, WinRt::ResourceLookupFn const& resourceLookupFn)
        : operationManager{ operationManager ? operationManager : throw winrt::hresult_invalid_argument() }
        , eventBuilder{ [resourceLookupFn](std::wstring_view culture, std::wstring_view key) -> std::optional<std::wstring> {
            const auto value = resourceLookupFn(winrt::hstring{ culture }, winrt::hstring{ key });
            if (!value) {
                return std::nullopt;
            }
            return std::wstring{ winrt::unbox_value<winrt::hstring>(value) };
        } } {
        this->previewSubscription = this->eventBuilder.SubscribePreviewChanged([weak = this->get_weak()] {
            if (const auto owner = weak.get()) {
                owner->previewChanged(*owner, nullptr);
            }
        });
    }

    winrt::event_token EventBuilder::PreviewChanged(Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler) {
        return this->previewChanged.add(handler);
    }

    void EventBuilder::PreviewChanged(winrt::event_token const& token) noexcept {
        this->previewChanged.remove(token);
    }

    bool EventBuilder::HasPreview() const {
        return !this->eventBuilder.SelectedMode().previewTemplateId.empty();
    }

    Windows::Foundation::IAsyncOperation<winrt::hstring> EventBuilder::RenderPreviewAsync(winrt::hstring directory, bool reload) {
        auto lifetime = this->get_strong();
        auto& manager = winrt::get_self<Udk::Operations::implementation::OperationManager>(this->operationManager)->operationManager;
        winrt::hstring text;
        auto operation = this->eventBuilder.BeginPreview(
            manager,
            std::wstring{ directory },
            reload,
            [&text](std::wstring previewText) {
                text = winrt::hstring{ previewText };
            }
        );
        try {
            if (!(co_await ::unitoffice::personaleventsbuilder::core::udk::operations::OperationRunner::RunAsync(std::move(operation)))) {
                throw winrt::hresult_canceled();
            }
        } catch (const ::unitoffice::templates::core::TemplateError& templateError) {
            throw winrt::hresult_invalid_argument{ winrt::hstring{ templateError.message } };
        }
        co_return text;
    }

    Windows::Foundation::IAsyncOperation<bool> EventBuilder::LoadSourcesAsync() {
        auto lifetime = this->get_strong();
        auto& manager = winrt::get_self<Udk::Operations::implementation::OperationManager>(this->operationManager)->operationManager;
        co_return co_await ::unitoffice::personaleventsbuilder::core::udk::operations::OperationRunner::RunAsync(this->eventBuilder.BeginSourceLoad(manager));
    }

    Windows::Foundation::IAsyncOperation<bool> EventBuilder::SearchCandidatesAsync(WinRt::enums::RegionId searchField, winrt::hstring text) {
        auto lifetime = this->get_strong();
        auto& manager = winrt::get_self<Udk::Operations::implementation::OperationManager>(this->operationManager)->operationManager;
        auto operation = this->eventBuilder.BeginSearch(
            manager,
            static_cast<::unitoffice::personaleventsbuilder::core::enums::RegionId>(searchField),
            std::wstring{ text }
        );
        co_return co_await ::unitoffice::personaleventsbuilder::core::udk::operations::OperationRunner::RunAsync(std::move(operation));
    }

    WinRt::IGridLayoutData EventBuilder::GetCandidateLayout() {
        return interop::ToWinRt(this->eventBuilder.GetWorkspace().GetLayoutData().candidatesTableLayout);
    }

    WinRt::IWorkspaceLayout EventBuilder::GetWorkspaceLayout() {
        return winrt::make<WorkspaceLayout>(this->eventBuilder.GetWorkspace().GetLayoutData());
    }

    void EventBuilder::ApplyCandidate(uint32_t index) {
        this->eventBuilder.GetWorkspace().ApplyCandidate(index);
    }

    WinRt::IGridLayoutData EventBuilder::AddDocument() {
        this->eventBuilder.GetWorkspace().AddDocument();
        return interop::ToWinRt(this->eventBuilder.GetWorkspace().GetLayoutData().formLayout);
    }

    WinRt::EventModeDefinition EventBuilder::SelectedMode() {
        return interop::ToWinRt(this->eventBuilder.SelectedMode());
    }

    winrt::com_array<WinRt::EventModeDefinition> EventBuilder::GetModes() {
        auto const& modes = this->eventBuilder.Catalog().Modes();
        std::vector<WinRt::EventModeDefinition> definitions;
        for (const auto& mode : modes) {
            definitions.push_back(interop::ToWinRt(mode));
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