#include "UnitOffice/PersonalEventsBuilder.Core/EventForm.h"

#include <UniversalDevKit/Helpers/Text/Unicode.h>

#include <stdexcept>

namespace unitoffice::personaleventsbuilder::core {
    const std::map<int, EventForm::DocumentFields>& EventForm::GetDocumentList(const std::wstring& itemsSource) const {
        if (itemsSource != L"AdditionalDocumentsList") {
            throw std::invalid_argument("Unknown form list: " + universaldevkit::helpers::text::Unicode::ToUtf8(itemsSource));
        }
        return this->additionalDocuments;
    }

    void EventForm::AddAdditionalDocument(const std::wstring& type) {
        this->additionalDocuments.emplace(this->nextDocumentId, EventForm::st_CreateDocumentFields(type));
        ++this->nextDocumentId;
    }

    EventForm::DocumentFields EventForm::st_CreateDocumentFields(const std::wstring& type) {
        return {
            { L"type", std::make_shared<std::wstring>(type) },
            { L"number", std::make_shared<std::wstring>() },
            { L"date", std::make_shared<std::wstring>() },
        };
    }

    void EventForm::ResetAdditionalDocuments(bool enabled) {
        std::map<int, DocumentFields> documents;
        if (enabled) {
            documents.emplace(this->nextDocumentId, EventForm::st_CreateDocumentFields(L"Довідка ВЛК"));
            documents.emplace(this->nextDocumentId + 1, EventForm::st_CreateDocumentFields(L"Медична карта"));
            this->nextDocumentId += 2;
        }
        this->additionalDocuments.swap(documents);
    }

    bool EventForm::RemoveAdditionalDocument(int documentId) {
        return this->additionalDocuments.erase(documentId) != 0;
    }

    const std::shared_ptr<std::wstring>& EventForm::GetField(const std::wstring& key, int features) const {
        const auto it = this->values.find(key);
        if (it == this->values.end()) {
            throw std::invalid_argument("Unknown form field: " + universaldevkit::helpers::text::Unicode::ToUtf8(key));
        }
        if ((features & it->second.requiredFeatures) != it->second.requiredFeatures) {
            throw std::invalid_argument("Unavailable form field: " + universaldevkit::helpers::text::Unicode::ToUtf8(key));
        }
        return it->second.value;
    }
}