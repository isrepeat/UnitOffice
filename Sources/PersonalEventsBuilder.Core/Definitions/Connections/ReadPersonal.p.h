#pragma once
#include "../../Traits/PathTraitsSpecializations.p.h"
#include "../Contracts/IPersonalSource.p.h"
#include "../Contracts/IPersonal.p.h"

#include <cstddef>

namespace unitoffice::personaleventsbuilder::core::definitions::connections {
    namespace dt = datatransfer::core;

    struct ReadAuthor {
        template<class TEntity>
        static constexpr auto Describe(const contracts::IPersonalSource& source, const contracts::IPersonal<TEntity>& target, std::size_t index) {
            const auto row = source.table / excel::core::Rows::At(index);
            return dt::TransferDesc{
                row / source.columns.fullName >> target.entity / &data::Personal::fullName / &data::DeclinableText::nominative,
                row / source.columns.rank >> target.entity / &data::Personal::rank / &data::DeclinableText::nominative,
                row / source.columns.taxId >> target.entity / &data::Personal::taxId,
            };
        }
    };

    struct ReadPersonal {
        template<class TEntity>
        static constexpr auto Describe(const contracts::IPersonalSource& source, const contracts::IPersonal<TEntity>& target, std::size_t index) {
            const auto row = source.table / excel::core::Rows::At(index);
            return dt::TransferDesc{
                ReadAuthor::Describe(source, target, index),
                row / source.columns.positionCode >> target.entity / &data::Personal::positionCode,
                row / source.columns.position >> target.entity / &data::Personal::positionTitle / &data::DeclinableText::nominative,
            };
        }
    };
}