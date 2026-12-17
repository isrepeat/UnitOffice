#pragma once
#include "../Presentation/Form/FieldSpec.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions::hospitals {
    namespace form = presentation::form;

    namespace fields {
        inline constexpr form::FieldSpec hospital{
            .regionId = enums::RegionId::FieldHospital,
            .caption = L"Tr_Field_hospital",
        };
        inline constexpr form::FieldSpec hospitalShortName{
            .regionId = enums::RegionId::FieldHospitalShortName,
            .caption = L"Tr_Field_hospital_shortName",
        };
    }
}