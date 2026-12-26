#include "RenderContext.p.h"

#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../Data/Declensions.p.h"

#include <stdexcept>

namespace unitoffice::personaleventsbuilder::core::preview {
    namespace details {
        namespace dt = datatransfer::core;
        using RegionId_t = enums::RegionId;

        struct FromTreatment {
            static constexpr dt::TransferEntityDesc<data::Personal> person{};
            static constexpr dt::TransferEntityDesc<data::Report> report{};
            static constexpr dt::TransferEntityDesc<data::Hospital> hospital{};
            static constexpr dt::TransferEntityDesc<std::wstring> arrivalDate{};
            static constexpr dt::TransferEntityDesc<data::Document> primaryDocument{};
            static constexpr dt::TransferEntityDesc<std::vector<data::Document>> documents{};
            static constexpr dt::TransferEntityDesc<RenderContext> context{};

            static constexpr auto transfer = dt::TransferDesc{
                person >> context / &RenderContext::person,
                report >> context / &RenderContext::report,
                hospital >> context / &RenderContext::hospital,
                arrivalDate >> context / &RenderContext::eventDate,
                primaryDocument >> context / &RenderContext::primaryDocument,
                documents >> context / &RenderContext::documents,
            };
        };

        struct FormGroup {
            const presentation::layout::GridLayout_t& formLayout;
            presentation::layout::GroupKey groupKey;

            const std::wstring& Get(RegionId_t regionId) const {
                const auto* region = this->formLayout.Find({ this->groupKey, regionId });
                const auto* field = region ? region->content.FindShared<presentation::content::FieldContent>() : nullptr;
                if (!field) {
                    throw std::logic_error("Missing preview field");
                }
                return field->GetValue();
            }

            data::Document ReadDocument() const {
                return {
                    .date = this->Get(RegionId_t::FieldDocumentDate),
                    .type = this->Get(RegionId_t::FieldDocumentType),
                    .number = this->Get(RegionId_t::FieldDocumentNumber),
                };
            }
        };
    } // namespace details

    RenderContext RenderContext::st_FromTreatment(const presentation::layout::GridLayout_t& formLayout, const data::Declensions* declensions) {
        using Transfer_t = details::FromTreatment;
        using GroupId_t = enums::GroupId;
        using RegionId_t = enums::RegionId;

        // Читаем подтверждённые значения в потоке владельца формы.
        const details::FormGroup main{ formLayout, { GroupId_t::Form } };
        const details::FormGroup facility{ formLayout, { GroupId_t::FormHospital } };
        const details::FormGroup arrival{ formLayout, { GroupId_t::FormArrivalDate } };
        data::Personal personal{
            .taxId = main.Get(RegionId_t::FieldTaxId),
            .positionCode = main.Get(RegionId_t::FieldPositionCode),
            .rank = { .nominative = main.Get(RegionId_t::FieldRank) },
            .fullName = { .nominative = main.Get(RegionId_t::FieldName) },
            .positionTitle = { .nominative = main.Get(RegionId_t::FieldPositionTitle) },
        };
        data::Report report{
            .author = {
                .positionCode = main.Get(RegionId_t::FieldReportPositionCode),
                .rank = { .nominative = main.Get(RegionId_t::FieldReportRank) },
                .fullName = { .nominative = main.Get(RegionId_t::FieldReportName) },
            },
            .incomingDate = main.Get(RegionId_t::FieldIncomingDate),
            .incomingNumber = main.Get(RegionId_t::FieldIncomingNumber),
        };
        data::Hospital hospital{
            .shortName = facility.Get(RegionId_t::FieldHospitalShortName),
            .name = { .nominative = facility.Get(RegionId_t::FieldHospital) },
        };

        // Дополняем только совпавшие со справочниками значения.
        if (declensions) {
            declensions->Apply(personal);
            declensions->Apply(report.author);
            declensions->Apply(hospital);
        }

        // Порядок дополнительных документов совпадает с порядком строк формы.
        const auto primaryDocument = main.ReadDocument();
        std::vector<data::Document> documents;
        for (const auto& entry : formLayout.entries) {
            if (entry.key && entry.key->groupKey.groupId == GroupId_t::FormExDocument && entry.key->regionId == RegionId_t::FieldDocumentType) {
                documents.push_back(details::FormGroup{ formLayout, entry.key->groupKey }.ReadDocument());
            }
        }

        // Собираем независимый снимок для фонового рендера.
        RenderContext renderContext;
        datatransfer::core::Transfer transfer{ Transfer_t::transfer };
        transfer.Bind(Transfer_t::person, personal);
        transfer.Bind(Transfer_t::report, report);
        transfer.Bind(Transfer_t::hospital, hospital);
        transfer.Bind(Transfer_t::arrivalDate, arrival.Get(RegionId_t::FieldArrivalDate));
        transfer.Bind(Transfer_t::primaryDocument, primaryDocument);
        transfer.Bind(Transfer_t::documents, documents);
        transfer.Bind(Transfer_t::context, renderContext);
        transfer.Execute();
        return renderContext;
    }
}