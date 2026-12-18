#pragma once
#include <type_traits>
#include <stdexcept>
#include <variant>

namespace unitoffice::reflaction::core {
    template<class TObject, class TResult, class TSetter = std::monostate>
    struct Property {
        using Root_t = TObject;
        using Value_t = std::remove_cvref_t<TResult>;
        static constexpr bool writable = !std::is_same_v<TSetter, std::monostate>;

        TResult (TObject::*getter)() const;
        TSetter setter{};

        constexpr explicit Property(TResult (TObject::*getter)() const, TSetter setter = {})
            : getter{ getter }
            , setter{ setter } {
            if (!getter) {
                throw std::invalid_argument("Null getter");
            }
            if constexpr (writable) {
                static_assert(std::is_member_function_pointer_v<TSetter>);
                static_assert(std::is_invocable_v<TSetter, TObject&, const Value_t&>);
                if (!setter) {
                    throw std::invalid_argument("Null setter");
                }
            }
        }

        constexpr TResult Get(const TObject& object) const {
            return (object.*this->getter)();
        }

        constexpr bool Set(TObject& object, const Value_t& value) const requires writable {
            using Result_t = std::invoke_result_t<TSetter, TObject&, const Value_t&>;
            if constexpr (std::is_same_v<Result_t, bool>) {
                return (object.*this->setter)(value);
            } else {
                static_assert(std::is_void_v<Result_t>);
                (object.*this->setter)(value);
                return true;
            }
        }
    };
}