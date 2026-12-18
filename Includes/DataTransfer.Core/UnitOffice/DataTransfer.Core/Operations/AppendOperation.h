#pragma once
#include <type_traits>
#include <stdexcept>
#include <cstddef>
#include <utility>
#include <vector>

namespace unitoffice::datatransfer::core::operations {
    template<class T>
    struct AppendOperation {
        static_assert(std::is_nothrow_move_constructible_v<T> || std::is_copy_constructible_v<T>);

        std::vector<T>& target;
        std::vector<T> items;
        std::size_t previousSize = target.size();

        void Apply() {
            if (this->items.size() > this->target.max_size() - this->previousSize) {
                throw std::length_error("Transfer exceeds vector capacity");
            }
            this->target.reserve(this->previousSize + this->items.size());
            for (auto&& item : this->items) {
                this->target.push_back(std::move_if_noexcept(item));
            }
        }

        void Rollback() noexcept {
            while (this->target.size() > this->previousSize) {
                this->target.pop_back();
            }
        }
    };
}