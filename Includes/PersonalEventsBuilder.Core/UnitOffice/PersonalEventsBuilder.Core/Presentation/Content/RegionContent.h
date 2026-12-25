#pragma once
#include "ButtonContent.h"
#include "FieldContent.h"
#include "TableContent.h"

#include <type_traits>
#include <concepts>
#include <optional>
#include <utility>
#include <variant>
#include <memory>

namespace unitoffice::personaleventsbuilder::core::presentation::content {
    namespace concepts {
        template<typename T>
        concept IsSharedContent = requires {
            typename T::element_type;
            requires std::same_as<std::remove_cv_t<T>, std::shared_ptr<typename T::element_type>>;
        };

        template<typename T>
        concept HasBounds = requires(const T& content) {
            { content.Bounds() } -> std::same_as<framework::grid::geometry::GridArea>;
        };

        template<typename T>
        concept IsMeasurableContent = HasBounds<T> || (IsSharedContent<T> && HasBounds<typename T::element_type>);
    } // namespace concepts

    class RegionContent final {
        using Storage_t = std::variant<std::shared_ptr<FieldContent>, ButtonContent, TableContent>;

        template<typename T>
        using Stored_t = std::conditional_t<std::constructible_from<Storage_t, std::shared_ptr<T>>, std::shared_ptr<T>, T>;

    public:
        template<typename T> requires std::constructible_from<Storage_t, T>
        explicit RegionContent(T content)
            : storage{ std::move(content) } {
        }

        //
        // Api
        //
        template<typename T>
        T& Get() & {
            return RegionContent::st_Unwrap(std::get<Stored_t<T>>(this->storage));
        }

        template<typename T>
        const T& Get() const & {
            return RegionContent::st_Unwrap(std::get<Stored_t<T>>(this->storage));
        }

        // Снимок раскладки разделяет редактируемые поля с группой.
        template<typename T>
        T* FindShared() const noexcept {
            const auto* value = std::get_if<std::shared_ptr<T>>(&this->storage);
            return value ? value->get() : nullptr;
        }

        std::optional<framework::grid::geometry::GridArea> Measure() const {
            return std::visit([](const auto& value) -> std::optional<framework::grid::geometry::GridArea> {
                const auto& content = RegionContent::st_Unwrap(value);
                if constexpr (concepts::HasBounds<decltype(content)>) {
                    return content.Bounds();
                }
                return std::nullopt;
            }, this->storage);
        }

        decltype(auto) Visit(auto&& visitor) && {
            return std::visit(std::forward<decltype(visitor)>(visitor), std::move(this->storage));
        }

    private:
        template<typename T>
        static decltype(auto) st_Unwrap(T& value) {
            if constexpr (concepts::IsSharedContent<T>) {
                if (!value) {
                    throw std::bad_variant_access{};
                }
                return *value;
            } else {
                return (value);
            }
        }

    private:
        Storage_t storage;
    };
}