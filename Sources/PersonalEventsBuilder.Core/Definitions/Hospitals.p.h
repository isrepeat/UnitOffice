#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FieldDesc.h"

namespace unitoffice::personaleventsbuilder::core::definitions::hospitals {
    namespace form = presentation::form;

    namespace fields {
        inline constexpr form::FieldDesc hospital{
            .regionId = enums::RegionId::FieldHospital,
            .caption = L"Tr_Field_hospital",
        };
        inline constexpr form::FieldDesc hospitalShortName{
            .regionId = enums::RegionId::FieldHospitalShortName,
            .caption = L"Tr_Field_hospital_shortName",
        };
    }
}