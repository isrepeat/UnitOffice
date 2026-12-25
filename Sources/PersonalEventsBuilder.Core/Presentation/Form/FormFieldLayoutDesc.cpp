#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Content/FieldContent.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Layout/RegionCreationContext.h"

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    std::shared_ptr<content::FieldContent> FormFieldLayoutDesc::CreateContent(const layout::RegionCreationContext& regionCreationContext) const {
        return std::make_shared<content::FieldContent>(*this, regionCreationContext.placement);
    }
}