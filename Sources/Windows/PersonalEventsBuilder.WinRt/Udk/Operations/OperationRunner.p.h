#pragma once
#include <winrt/Windows.Foundation.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Udk/Operations/Operation.h>

#include <functional>
#include <exception>
#include <optional>
#include <utility>

namespace unitoffice::personaleventsbuilder::core::udk::operations {
    struct OperationRunner {
        template<class TResult>
        static winrt::Windows::Foundation::IAsyncOperation<bool> RunAsync(
            Operation<TResult> operation,
            std::function<void()> onApplied = {}
        ) {
            // Локальная область завершается в потоке владельца до завершения корутины.
            auto operationScope = std::move(operation.operationScope);
            const auto stopToken = operationScope.StopToken();
            winrt::apartment_context owner;
            std::exception_ptr failure;
            std::optional<TResult> result;

            // Даже при ошибке возвращаем управление владельцу операции.
            co_await winrt::resume_background();
            try {
                if (!stopToken.stop_requested()) {
                    result.emplace(operation.execute(stopToken));
                }
            } catch (...) {
                failure = std::current_exception();
            }

            // Отменённая операция не меняет состояние и не уведомляет представление.
            co_await owner;
            if (stopToken.stop_requested()) {
                co_return false;
            }
            if (failure) {
                std::rethrow_exception(failure);
            }
            operation.apply(std::move(*result));
            if (onApplied) {
                onApplied();
            }
            co_return true;
        }
    };
}