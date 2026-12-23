#pragma once
#include "PathConcepts.h"
#include "Property.h"
#include "Path.h"

#include <string_view>
#include <typeindex>
#include <optional>
#include <variant>
#include <string>
#include <vector>

namespace unitoffice::reflaction::core {
    namespace details {
        template<class T>
        struct Value {
            using Type_t = T;
            static constexpr bool optional = false;
        };

        template<class T>
        struct Value<std::optional<T>> {
            using Type_t = T;
            static constexpr bool optional = true;
        };

        template<class T>
        using Value_t = Value<std::remove_cv_t<T>>;

        template<class T>
        inline constexpr bool isProperty = false;

        template<class TObject, class TResult, class TSetter>
        inline constexpr bool isProperty<Property<TObject, TResult, TSetter>> = true;
    } // namespace details

    struct FieldInfo {
        std::wstring name;
        std::type_index typeIndex;
        bool isReadable;
        bool isWritable;
        bool isOptional;
        bool isDefault;
        bool isCollection;
        std::vector<FieldInfo> children;
    };

    template<class TPath, class TSchema = std::monostate, bool TCollection = false, class TMetadata = std::monostate>
    struct Field {
        using Root_t = typename TPath::Root_t;
        using Value_t = typename TPath::Value_t;
        static constexpr bool optional = details::Value_t<Value_t>::optional;
        static constexpr bool collection = TCollection;
        static constexpr bool nested = !TCollection && !std::is_same_v<TSchema, std::monostate>;
        static constexpr bool computed = details::isProperty<TPath>;
        static constexpr bool writable = concepts::WritablePath<TPath>;

        std::wstring_view name;
        TPath path;
        TSchema schema;
        bool isDefault{};
        [[no_unique_address]] TMetadata metadata{};

        template<class T>
        consteval auto With(T value) const {
            return Field<TPath, TSchema, TCollection, T>{
                this->name,
                this->path,
                this->schema,
                this->isDefault,
                value,
            };
        }
    };

    template<concepts::ReadablePath TPath, class TSchema = std::monostate>
    consteval Field<TPath, TSchema> field(
        std::wstring_view name,
        TPath path,
        TSchema schema = {}
    ) {
        if constexpr (!std::is_same_v<TSchema, std::monostate>) {
            using Value_t = typename TPath::Value_t;
            static_assert(std::is_lvalue_reference_v<decltype(path.Get(std::declval<const typename TPath::Root_t&>()))>);
            static_assert(std::is_same_v<typename details::Value_t<Value_t>::Type_t, typename TSchema::Root_t>);
        }
        return {
            name,
            path,
            schema
        };
    }

    template<class T, class TObject, class TSchema = std::monostate>
        requires std::is_object_v<T>
    consteval Field<Path<T TObject::*>, TSchema> field(std::wstring_view name, T TObject::* member, TSchema schema = {}) {
        return core::field(name, Path{ member }, schema);
    }

    template<class TObject, class TResult, class TSetter = std::monostate>
    consteval Field<Property<TObject, TResult, TSetter>> field(std::wstring_view name, TResult (TObject::*getter)() const, TSetter setter = {}) {
        return core::field(name, Property<TObject, TResult, TSetter>{ getter, setter });
    }

    template<class... TArgs>
    consteval auto defaultField(std::wstring_view name, TArgs... args) {
        auto result = core::field(name, args...);
        static_assert(!decltype(result)::nested && !decltype(result)::collection);
        result.isDefault = true;
        return result;
    }
}