#include "UnitOffice/PersonalEventsBuilder.Core/EventForm.h"

#include <UniversalDevKit/Helpers/Text/Unicode.h>

#include <stdexcept>

namespace unitoffice::personaleventsbuilder::core {
    namespace details {
        using FormGroupCatalog = std::map<model::FormGroupId, std::vector<std::wstring>>;

        static const wchar_t* GetDocumentType(DocumentKind documentKind) {
            switch (documentKind) {
            case DocumentKind::MedicalBoardCertificate:
                return L"Довідка ВЛК";
            case DocumentKind::MedicalCard:
                return L"Медична карта";
            }
            throw std::invalid_argument("Unknown document kind");
        }

        static const FormGroupCatalog& GetFormGroupCatalog() {
            static const FormGroupCatalog groupFields{
                { model::FormGroupId::Primary, {
                    L"person.rank",
                    L"person.fullName",
                    L"person.taxId",
                    L"position.code",
                    L"position.title",
                    L"report.rank",
                    L"report.fullName",
                    L"report.positionCode",
                    L"incoming.number",
                    L"incoming.date",
                    L"document.type",
                    L"document.number",
                    L"document.date",
                } },
                { model::FormGroupId::EventPlace, {
                    L"event.place",
                } },
                { model::FormGroupId::DestinationPlace, {
                    L"destinationPlace.name",
                    L"destinationPlace.shortName",
                } },
                { model::FormGroupId::SourcePlace, {
                    L"sourcePlace.name",
                    L"sourcePlace.shortName",
                } },
                { model::FormGroupId::ArrivalDate, {
                    L"arrival.date",
                } },
                { model::FormGroupId::StatusChangeDate, {
                    L"status.changeDate",
                } },
                { model::FormGroupId::DepartureTerm, {
                    L"departure.term",
                } },
            };
            return groupFields;
        }
    }

    EventForm::EventForm() {
        for (const auto& [group, keys] : details::GetFormGroupCatalog()) {
            for (const auto& key : keys) {
                this->values.emplace(key, std::make_shared<std::wstring>());
            }
        }
    }

    //
    // Api
    //
    const std::shared_ptr<std::wstring>& EventForm::GetField(const std::wstring& key) const {
        const auto it = this->values.find(key);
        if (it == this->values.end()) {
            throw std::invalid_argument("Unknown form field: " + universaldevkit::helpers::text::Unicode::ToUtf8(key));
        }
        return it->second;
    }

    const std::optional<EventForm::DocumentList>& EventForm::GetDocumentList(const std::wstring& itemsSource) const {
        if (itemsSource != L"AdditionalDocumentsList") {
            throw std::invalid_argument("Unknown form list: " + universaldevkit::helpers::text::Unicode::ToUtf8(itemsSource));
        }
        return this->additionalDocuments;
    }

    void EventForm::AddAdditionalDocument(const std::wstring& type) {
        this->additionalDocuments.value().emplace(this->nextDocumentId, EventForm::st_CreateDocumentFields(type));
        ++this->nextDocumentId;
    }

    bool EventForm::RemoveAdditionalDocument(int documentId) {
        return this->additionalDocuments && this->additionalDocuments->erase(documentId) != 0;
    }

    void EventForm::ResetAdditionalDocuments(const std::optional<AdditionalDocumentsDefinition>& additionalDocumentsDefinition) {
        std::optional<DocumentList> documents;
        if (additionalDocumentsDefinition) {
            auto& documentList = documents.emplace();
            for (const auto documentKind : additionalDocumentsDefinition->initialDocuments) {
                documentList.emplace(this->nextDocumentId++, EventForm::st_CreateDocumentFields(details::GetDocumentType(documentKind)));
            }
        }
        this->additionalDocuments.swap(documents);
    }

    const std::vector<std::wstring>& EventForm::st_GetGroupFields(model::FormGroupId formGroupId) {
        return details::GetFormGroupCatalog().at(formGroupId);
    }

    //
    // Internal
    //
    EventForm::DocumentFields EventForm::st_CreateDocumentFields(const std::wstring& type) {
        return {
            { L"type", std::make_shared<std::wstring>(type) },
            { L"number", std::make_shared<std::wstring>() },
            { L"date", std::make_shared<std::wstring>() },
        };
    }
}