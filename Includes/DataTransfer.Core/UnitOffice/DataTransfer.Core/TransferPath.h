#pragma once
#include <UnitOffice/Reflaction.Core/Field.h>

#include <type_traits>

namespace unitoffice::datatransfer::core {
    namespace details {
        template<class T>
        constexpr auto MakePath(T property) {
            if constexpr (std::is_member_object_pointer_v<T>) {
                return reflaction::core::Path{ property };
            } else if constexpr (requires { property.path; }) {
                return property.path;
            } else {
                return property;
            }
        }
    } // namespace details

    template<class TDesc, class TPath>
    struct TransferPath {
        using Object_t = typename TDesc::Object_t;
        static_assert(std::is_same_v<typename TPath::Root_t, Object_t>, "Path belongs to another participant");

        const TDesc* desc;
        TPath path;

        template<class T>
        constexpr auto operator/(T property) const {
            const auto nested = this->path / details::MakePath(property);
            return TransferPath<TDesc, std::remove_cv_t<decltype(nested)>>{ this->desc, nested };
        }

        decltype(auto) Read(const Object_t& object) const {
            if constexpr (requires { this->path.Get(object); }) {
                return this->path.Get(object);
            } else {
                return (object.*this->path.getter)();
            }
        }
    };
}