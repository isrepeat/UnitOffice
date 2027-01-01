#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../../Traits/PathTraitsSpecializations.p.h"
#include "../Contracts/IPersonalSource.p.h"
#include "../Contracts/IPersonal.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions::operators {
    namespace dt = datatransfer::core;

    template<class TColumns, bool INCLUDE_POSITION = true>
    struct ReadPersonal {
        static constexpr dt::TransferEntityDesc<contracts::IPersonalSource::Value_t> row{};
        static constexpr dt::TransferEntityDesc<data::Personal> person{};

        static constexpr auto author = dt::TransferDesc{
            row / TColumns::fullName >> person / &data::Personal::fullName / &data::DeclinableText::nominative,
            row / TColumns::rank >> person / &data::Personal::rank / &data::DeclinableText::nominative,
            row / TColumns::taxId >> person / &data::Personal::taxId,
        };

        static constexpr auto mapping = [] {
            if constexpr (INCLUDE_POSITION) {
                return dt::TransferDesc{
                    author,
                    row / TColumns::positionCode >> person / &data::Personal::positionCode,
                    row / TColumns::position >> person / &data::Personal::positionTitle / &data::DeclinableText::nominative,
                };
            } else {
                return author;
            }
        }();

        data::Personal operator()(const contracts::IPersonalSource::Value_t& source) const {
            data::Personal result{};
            dt::Transfer transfer{ mapping };
            transfer.Bind(row, source);
            transfer.Bind(person, result);
            transfer.Execute();
            return result;
        }
    };
}