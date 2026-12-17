#pragma once
#include <array>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form {
    template<typename... Groups>
    struct ExtensionSet {
        std::tuple<Groups...> groups;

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