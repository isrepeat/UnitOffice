#pragma once
#include <type_traits>
#include <concepts>
#include <utility>

namespace unitoffice::datatransfer::core::operations {
    template<class T>
        requires std::is_copy_constructible_v<T> && std::is_nothrow_destructible_v<T> && requires(T& a, T& b) {
            { std::ranges::swap(a, b) } noexcept;
        }
    struct ReplaceOperation {
        T& target;
        T replacement;

        void Apply() noexcept {
            std::ranges::swap(this->target, this->replacement);
        }

        void Rollback() noexcept {
            std::ranges::swap(this->target, this->replacement);
        }
    };
}