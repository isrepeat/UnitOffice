#pragma once
#include "Path.h"

#include <functional>
#include <stdexcept>
#include <utility>

namespace unitoffice::reflaction::core {
    template<class TRoot, class TValue>
    class Binding {
    public:
        using Root_t = TRoot;
        using Value_t = TValue;
        using GetFn_t = std::function<TValue(const TRoot&)>;
        using SetFn_t = std::function<bool(TRoot&, const TValue&)>;

        explicit Binding(GetFn_t getFn, SetFn_t setFn = {})
            : getFn{ std::move(getFn) }
            , setFn{ std::move(setFn) } {
            if (!this->getFn) {
                throw std::invalid_argument("Missing binding getter");
            }
        }

        template<class TFirst, class... TRest>
        explicit Binding(const Path<TFirst, TRest...>& path)
            : getFn{ [path](const TRoot& root) -> TValue { return path.Get(root); } } {
            using Path_t = Path<TFirst, TRest...>;
            static_assert(std::is_same_v<TRoot, typename Path_t::Root_t>);
            static_assert(std::is_same_v<TValue, std::remove_const_t<typename Path_t::Value_t>>);
            if constexpr (std::is_assignable_v<typename Path_t::Value_t&, const TValue&>) {
                this->setFn = [path](TRoot& root, const TValue& value) {
                    path.Set(root, value);
                    return true;
                };
            }
        }

        //
        // Api
        //
        TValue Get(const TRoot& root) const {
            return this->getFn(root);
        }

        bool CanWrite() const noexcept {
            return static_cast<bool>(this->setFn);
        }

        bool Set(TRoot& root, const TValue& value) const {
            return this->setFn && this->setFn(root, value);
        }

    private:
        GetFn_t getFn;
        SetFn_t setFn;
    };
}