#pragma once
#include <type_traits>
#include <concepts>

namespace unitoffice::reflaction::core::concepts {
    template<class TPath, class TObject = typename TPath::Root_t>
    concept ReadablePath = requires(const TPath& path, const TObject& object) {
        typename TPath::Value_t;
        requires std::same_as<std::remove_cvref_t<decltype(path.Get(object))>, std::remove_cv_t<typename TPath::Value_t>>;
    };

    template<class TPath, class TObject = typename TPath::Root_t>
    concept WritablePath = !std::is_const_v<TObject> && requires(const TPath& path, TObject& object, const typename TPath::Value_t& value) {
        path.Set(object, value);
    };

    template<class TPath, class TObject = typename TPath::Root_t>
    concept ReferenceablePath = !std::is_const_v<TObject> && requires(const TPath& path, TObject& object) {
        { path.Ref(object) } -> std::same_as<std::remove_const_t<typename TPath::Value_t>&>;
    };
}