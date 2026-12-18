#pragma once
#include "../TransferTraits.h"

#include <functional>
#include <utility>
#include <memory>
#include <vector>

namespace unitoffice::datatransfer::core::details {
    struct Transaction {
        Transaction() = default;
        Transaction(const Transaction&) = delete;
        Transaction& operator=(const Transaction&) = delete;

        ~Transaction() {
            for (auto it = this->rollbacks.rbegin(); it != this->rollbacks.rend(); ++it) {
                (*it)();
            }
        }

        template<concepts::TransferOperation TOperation>
        void Apply(TOperation operation) {
            // Регистрируем откат до вызова сеттера, который может изменить объект и выбросить исключение.
            auto pending = std::make_shared<TOperation>(std::move(operation));
            this->rollbacks.emplace_back([pending]() noexcept {
                pending->Rollback();
            });
            pending->Apply();
        }

        void Commit() noexcept {
            this->rollbacks.clear();
        }

    private:
        std::vector<std::function<void()>> rollbacks;
    };
}