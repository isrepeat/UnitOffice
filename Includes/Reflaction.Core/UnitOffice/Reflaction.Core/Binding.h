#pragma once
#include "Accessor.h"

#include <functional>
#include <stdexcept>
#include <utility>
#include <memory>

namespace unitoffice::reflaction::core {
    template<class TRoot, class TValue>
    class ReadBinding {
    public:
        using Root_t = TRoot;
        using Value_t = TValue;
        using GetFn_t = std::function<TValue(const TRoot&)>;
        using RefFn_t = std::function<const TValue*(const TRoot&)>;

        explicit ReadBinding(GetFn_t getFn, RefFn_t refFn = {})
            : getFn{ std::move(getFn) }
            , refFn{ std::move(refFn) } {
            if (!this->getFn) {
                throw std::invalid_argument("Missing binding getter");
            }
        }

        //
        // Api
        //
        TValue Get(const TRoot& root) const {
            return this->getFn(root);
        }

        const TValue* TryGetRef(const TRoot& root) const {
            return this->refFn ? this->refFn(root) : nullptr;
        }

        const TValue* TryGetRef(const TRoot&&) const = delete;

    private:
        GetFn_t getFn;
        RefFn_t refFn;
    };

    template<class TRoot, class TValue>
    class Binding : public ReadBinding<TRoot, TValue> {
    public:
        using Root_t = TRoot;
        using Value_t = TValue;
        using Base_t = ReadBinding<TRoot, TValue>;
        using MutableRefFn_t = std::function<TValue*(TRoot&)>;
        using SetFn_t = std::function<bool(TRoot&, const TValue&)>;

        explicit Binding(
            typename Base_t::GetFn_t getFn,
            SetFn_t setFn = {},
            typename Base_t::RefFn_t refFn = {},
            MutableRefFn_t mutableRefFn = {}
        )
            : Base_t{ std::move(getFn), std::move(refFn) }
            , setFn{ std::move(setFn) }
            , mutableRefFn{ std::move(mutableRefFn) } {
        }

        template<class TFirst, class... TRest>
        explicit Binding(const Path<TFirst, TRest...>& path)
            : Base_t{
                [path](const TRoot& root) -> TValue {
                    return path.Get(root);
                },
                [path](const TRoot& root) {
                    return core::Bind(root, path).TryGetRef();
                },
            } {
            using Path_t = Path<TFirst, TRest...>;
            static_assert(std::is_same_v<TRoot, typename Path_t::Root_t>);
            static_assert(std::is_same_v<TValue, std::remove_const_t<typename Path_t::Value_t>>);
            if constexpr (concepts::ReferenceablePath<Path_t>) {
                this->mutableRefFn = [path](TRoot& root) {
                    return std::addressof(path.Ref(root));
                };
            }
            if constexpr (concepts::WritablePath<Path_t>) {
                this->setFn = [path](TRoot& root, const TValue& value) {
                    return core::Bind(root, path).Set(value);
                };
            }
        }

        //
        // Api
        //
        TValue* TryGetMutableRef(TRoot& root) const {
            return this->mutableRefFn ? this->mutableRefFn(root) : nullptr;
        }

        bool CanWrite() const noexcept {
            return static_cast<bool>(this->setFn);
        }

        bool Set(TRoot& root, const TValue& value) const {
            return this->setFn && this->setFn(root, value);
        }

    private:
        SetFn_t setFn;
        MutableRefFn_t mutableRefFn;
    };
}