#pragma once
#include "IdentityPath.h"
#include "PathConcepts.h"
#include "Field.h"

#include <type_traits>
#include <utility>
#include <memory>

namespace unitoffice::reflaction::core {
    template<class TObject, class TPath>
    struct Accessor {
        using Object_t = TObject;
        using Path_t = TPath;
        using Value_t = std::remove_const_t<typename TPath::Value_t>;

        TObject& object;
        TPath path;

        constexpr decltype(auto) Get() const requires concepts::ReadablePath<TPath, TObject> {
            return this->path.Get(std::as_const(this->object));
        }

        constexpr bool CanWrite() const {
            if constexpr (!concepts::WritablePath<TPath, TObject>) {
                return false;
            } else if constexpr (requires { this->path.CanWrite(); }) {
                return this->path.CanWrite();
            } else {
                return true;
            }
        }

        template<class TValue>
            requires concepts::WritablePath<TPath, TObject> && requires(const TPath& path, TObject& object, TValue&& value) {
                path.Set(object, std::forward<TValue>(value));
            }
        constexpr bool Set(TValue&& value) const {
            using Result_t = decltype(this->path.Set(this->object, std::forward<TValue>(value)));
            if constexpr (std::is_void_v<Result_t>) {
                this->path.Set(this->object, std::forward<TValue>(value));
                return true;
            } else {
                static_assert(std::is_same_v<Result_t, bool>);
                return this->path.Set(this->object, std::forward<TValue>(value));
            }
        }

        constexpr Value_t& Ref() const requires concepts::ReferenceablePath<TPath, TObject> {
            return this->path.Ref(this->object);
        }

        constexpr const Value_t* TryGetRef() const {
            if constexpr (requires { this->path.TryGetRef(std::as_const(this->object)); }) {
                return this->path.TryGetRef(std::as_const(this->object));
            } else if constexpr (std::is_lvalue_reference_v<decltype(this->Get())>) {
                return std::addressof(this->Get());
            } else {
                return nullptr;
            }
        }

        constexpr Value_t* TryGetMutableRef() const {
            if constexpr (concepts::ReferenceablePath<TPath, TObject>) {
                return std::addressof(this->Ref());
            } else if constexpr (!std::is_const_v<TObject> && requires { this->path.TryGetMutableRef(this->object); }) {
                return this->path.TryGetMutableRef(this->object);
            } else {
                return nullptr;
            }
        }
    };

    template<class TPath>
    constexpr TPath AsPath(TPath path) {
        return path;
    }

    template<class TObject, class TValue>
        requires std::is_object_v<TValue>
    constexpr Path<TValue TObject::*> AsPath(TValue TObject::* member) {
        return Path{ member };
    }

    template<class TPath, class TSchema, bool TCollection, class TMetadata>
    constexpr TPath AsPath(const Field<TPath, TSchema, TCollection, TMetadata>& field) {
        return field.path;
    }

    template<class TObject, class TProperty, class TPath = decltype(core::AsPath(std::declval<TProperty>()))>
        requires concepts::ReadablePath<TPath, TObject>
    constexpr Accessor<TObject, TPath> Bind(TObject& object, const TProperty& property) {
        return { object, core::AsPath(property) };
    }

    template<class TObject>
    constexpr auto Bind(TObject& object) {
        return core::Bind(object, IdentityPath<std::remove_const_t<TObject>>{});
    }
}