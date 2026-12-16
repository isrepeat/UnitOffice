#pragma once
#include "Path.h"

#include <string_view>
#include <typeindex>
#include <variant>
#include <string>
#include <vector>

namespace unitoffice::reflaction::core {
    struct FieldInfo {
        std::wstring name;
        std::type_index typeIndex;
        bool isReadable;
        bool isWritable;
        std::vector<FieldInfo> children;
    };

    template<class TPath, class TSchema = std::monostate>
    struct Field {
        using Root_t = typename TPath::Root_t;
        using Value_t = typename TPath::Value_t;
        static constexpr bool nested = !std::is_same_v<TSchema, std::monostate>;

        std::wstring_view name;
        TPath path;
        TSchema schema;
    };

    template<class TFirst, class... TRest, class TSchema = std::monostate>
    consteval Field<Path<TFirst, TRest...>, TSchema> field(
        std::wstring_view name,
        Path<TFirst, TRest...> path,
        TSchema schema = {}
    ) {
        if constexpr (!std::is_same_v<TSchema, std::monostate>) {
            using Value_t = typename Path<TFirst, TRest...>::Value_t;
            static_assert(std::is_same_v<std::remove_const_t<Value_t>, typename TSchema::Root_t>);
        }
        return {
            name,
            path,
            schema
        };
    }

    template<class T, class TObject, class TSchema = std::monostate>
    consteval Field<Path<T TObject::*>, TSchema> field(std::wstring_view name, T TObject::* member, TSchema schema = {}) {
        return core::field(name, Path{ member }, schema);
    }
}