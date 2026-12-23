#pragma once
#include <array>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    template<typename... TGroups>
    struct ExtensionSet {
        std::tuple<TGroups...> groups;

        constexpr auto Views() const & {
            return std::apply(
                [](const auto&... group) {
                    return std::array{
                        group.View()...,
                    };
                },
                this->groups
            );
        }

        auto Views() const && = delete;
    };
}