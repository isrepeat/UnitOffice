#pragma once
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

    template<class TPath, class TSchema = std::monostate, bool Collection = false>
    struct Field {
        using Root_t = typename TPath::Root_t;
        using Value_t = typename TPath::Value_t;
        static constexpr bool optional = details::Value_t<Value_t>::optional;
        static constexpr bool collection = Collection;
        static constexpr bool nested = !Collection && !std::is_same_v<TSchema, std::monostate>;
        static constexpr bool computed = false;
        static constexpr bool writable = std::is_assignable_v<Value_t&, const Value_t&>;

        std::wstring_view name;
        TPath path;
        TSchema schema;
        bool isDefault{};
    };

    template<class TFirst, class... TRest, class TSchema = std::monostate>
    consteval Field<Path<TFirst, TRest...>, TSchema> field(
        std::wstring_view name,
        Path<TFirst, TRest...> path,
        TSchema schema = {}
    ) {
        if constexpr (!std::is_same_v<TSchema, std::monostate>) {
            using Value_t = typename Path<TFirst, TRest...>::Value_t;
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
    struct Property {
        using Root_t = TObject;
        using Value_t = std::remove_cvref_t<TResult>;
        static constexpr bool collection = false;
        static constexpr bool nested = false;
        static constexpr bool computed = true;
        static constexpr bool writable = !std::is_same_v<TSetter, std::monostate>;

        std::wstring_view name;
        TResult (TObject::*getter)() const;
        TSetter setter;
        bool isDefault{};
    };

    template<class TObject, class TResult, class TSetter = std::monostate>
    consteval Property<TObject, TResult, TSetter> field(std::wstring_view name, TResult (TObject::*getter)() const, TSetter setter = {}) {
        if (!getter) {
            throw "Null getter";
        }
        if constexpr (!std::is_same_v<TSetter, std::monostate>) {
            static_assert(std::is_member_function_pointer_v<TSetter>);
            static_assert(std::is_invocable_v<TSetter, TObject&, const std::remove_cvref_t<TResult>&>);
            if (!setter) {
                throw "Null setter";
            }
        }
        return { name, getter, setter };
    }

    template<class... TArgs>
    consteval auto defaultField(std::wstring_view name, TArgs... args) {
        auto result = core::field(name, args...);
        static_assert(!decltype(result)::nested && !decltype(result)::collection);
        result.isDefault = true;
        return result;
    }
}