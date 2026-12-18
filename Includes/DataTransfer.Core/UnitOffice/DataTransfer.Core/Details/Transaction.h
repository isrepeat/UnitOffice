#pragma once
#include <functional>
#include <utility>
#include <vector>

namespace unitoffice::datatransfer::core::details {
    struct Transaction {
        Transaction() = default;
        Transaction(const Transaction&) = delete;
        Transaction& operator=(const Transaction&) = delete;

        ~Transaction() {
            for (auto it = this->exchanges.rbegin(); it != this->exchanges.rend(); ++it) {
                (*it)();
            }
        }

        template<class TValue>
        void Write(TValue& target, const TValue& value) {
            // Сначала резервируем запись отката. После обмена она хранит прежнее значение.
            this->exchanges.emplace_back([&target, replacement = value]() mutable noexcept {
                std::ranges::swap(target, replacement);
            });
            this->exchanges.back()();
        }

        void Commit() noexcept {
            this->exchanges.clear();
        }

    private:
        std::vector<std::function<void()>> exchanges;
    };
}