#pragma once
#include <UnitOffice/Reflaction.Core/Accessor.h>

#include <type_traits>

namespace unitoffice::datatransfer::core {
    template<class TDesc, class TPath>
    struct TransferPath {
        using Object_t = typename TDesc::Object_t;
        static_assert(std::is_same_v<typename TPath::Root_t, Object_t>, "Path belongs to another participant");

        const TDesc* desc;
        TPath path;

        template<class T>
            requires requires(const TPath& path, T property) { path / reflaction::core::AsPath(property); }
        constexpr auto operator/(T property) const {
            const auto nested = this->path / reflaction::core::AsPath(property);
            return TransferPath<TDesc, std::remove_cv_t<decltype(nested)>>{ this->desc, nested };
        }

        constexpr auto Bind(Object_t& object) const {
            return reflaction::core::Bind(object, this->path);
        }

        constexpr auto Bind(const Object_t& object) const {
            return reflaction::core::Bind(object, this->path);
        }

        decltype(auto) Read(const Object_t& object) const {
            return this->Bind(object).Get();
        }
    };
}