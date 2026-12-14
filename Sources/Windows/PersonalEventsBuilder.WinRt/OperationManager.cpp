#include "OperationManager.p.h"

#include <winrt/Windows.Foundation.h>

#include "OperationManager.g.cpp"

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    OperationManager::OperationManager()
        : operationManager{ [this] {
            this->changed(*this, nullptr);
        } } {
    }

    winrt::com_array<WinRt::OperationInfo> OperationManager::GetActiveOperations() const {
        const auto activeOperationInfos = this->operationManager.GetActiveOperations();
        winrt::com_array<WinRt::OperationInfo> operationInfos(activeOperationInfos.size());
        for (std::size_t index = 0; index < activeOperationInfos.size(); ++index) {
            const auto& operationInfo = activeOperationInfos[index];
            operationInfos[index] = {
                .Id = operationInfo.id,
                .OperationType = static_cast<WinRt::enums::OperationType>(operationInfo.operationTypeId),
                .Detail = winrt::hstring{ operationInfo.detail },
                .Cancellable = operationInfo.cancellable,
                .CancellationRequested = operationInfo.cancellationRequested,
                .Progress = operationInfo.progress,
            };
        }
        return operationInfos;
    }

    double OperationManager::LastDuration() const noexcept {
        return this->operationManager.GetLastDuration();
    }

    bool OperationManager::LastFailed() const noexcept {
        return this->operationManager.GetLastFailed();
    }

    void OperationManager::CancelOperation(uint64_t id) {
        this->operationManager.CancelOperation(id);
    }

    winrt::event_token OperationManager::Changed(Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler) {
        return this->changed.add(handler);
    }

    void OperationManager::Changed(winrt::event_token const& token) noexcept {
        this->changed.remove(token);
    }
}