#pragma once
#include <type_traits>
#include <functional>
#include <stdexcept>
#include <utility>

namespace unitoffice::datatransfer::core::operations {
    template<class TObject, class TValue, class TSetterFn, class TRestoreFn>
    struct SetterOperation {
        static_assert(std::is_nothrow_invocable_v<TRestoreFn&, TObject&, TValue&>, "Restore must be noexcept");

        TObject& target;
        TValue previous;
        TValue replacement;
        TSetterFn setterFn;
        TRestoreFn restoreFn;

        void Apply() {
            using Result_t = std::invoke_result_t<TSetterFn&, TObject&, const TValue&>;
            if constexpr (std::is_same_v<Result_t, bool>) {
                if (!std::invoke(this->setterFn, this->target, std::as_const(this->replacement))) {
                    throw std::runtime_error("Transfer setter rejected value");
                }
            } else {
                static_assert(std::is_void_v<Result_t>, "Setter must return void or bool");
                std::invoke(this->setterFn, this->target, std::as_const(this->replacement));
            }
        }

        void Rollback() noexcept {
            std::invoke(this->restoreFn, this->target, this->previous);
        }
    };
}