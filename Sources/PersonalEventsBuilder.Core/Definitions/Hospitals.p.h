#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"

namespace unitoffice::personaleventsbuilder::core::definitions::hospitals {
    namespace form = presentation::form;

    namespace fields {
        inline constexpr data::FieldDesc<std::wstring> hospital{};
        inline constexpr data::FieldDesc<std::wstring> hospitalShortName{};
    }

    namespace layouts {
        inline constexpr form::FormFieldLayoutDesc hospital{
            .fieldDesc = fields::hospital,
            .regionId = enums::RegionId::FieldHospital,
            .caption = L"Tr_Field_hospital",
        };
        inline constexpr form::FormFieldLayoutDesc hospitalShortName{
            .fieldDesc = fields::hospitalShortName,
            .regionId = enums::RegionId::FieldHospitalShortName,
            .caption = L"Tr_Field_hospital_shortName",
        };
    }
}