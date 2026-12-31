#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include <type_traits>
#include <utility>

namespace unitoffice::personaleventsbuilder::core::framework::pipeline {
    template<const auto& SOURCE, class TConnection, const auto& TARGET>
    struct Connect {
        static constexpr auto& source = SOURCE;
        static constexpr auto& target = TARGET;

        using Input_t = typename std::remove_cvref_t<decltype(source.Root())>::Object_t;
        using Output_t = typename std::remove_cvref_t<decltype(target.Root())>::Object_t;

        template<class... TArguments>
        static constexpr auto Describe(TArguments&&... arguments) {
            return TConnection::Describe(source, target, std::forward<TArguments>(arguments)...);
        }

        template<class... TArguments>
        static void Execute(const Input_t& input, Output_t& output, TArguments&&... arguments) {
            datatransfer::core::Transfer transfer{ Describe(std::forward<TArguments>(arguments)...) };
            transfer.Bind(source.Root(), input);
            transfer.Bind(target.Root(), output);
            transfer.Execute();
        }
    };
}