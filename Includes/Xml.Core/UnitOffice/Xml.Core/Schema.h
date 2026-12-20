#pragma once
#include <UnitOffice/Reflaction.Core/Collections/CollectionBinding.h>

namespace unitoffice::xml::core {
    struct Attribute {};
    struct Element {};

    template<class TObject, class TValue>
    consteval auto attribute(std::wstring_view name, TValue TObject::* member) {
        return reflaction::core::field(name, member).With(Attribute{});
    }

    template<class TObject, class TValue, class TSchema>
    consteval auto element(std::wstring_view name, TValue TObject::* member, TSchema schema) {
        return reflaction::core::field(name, member, schema).With(Element{});
    }

    template<class TObject, class TValue, class TSchema>
    consteval auto collection(std::wstring_view name, TValue TObject::* member, TSchema schema) {
        return reflaction::core::collections::collection(name, member, schema).With(Element{});
    }
}