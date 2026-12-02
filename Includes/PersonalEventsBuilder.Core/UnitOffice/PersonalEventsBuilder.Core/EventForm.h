#pragma once
#include "EventModeCatalog.h"

#include <optional>
#include <memory>
#include <string>
#include <vector>
#include <map>

namespace unitoffice::personaleventsbuilder::core {
    class EventForm {
    public:
        using DocumentFields = std::map<std::wstring, std::shared_ptr<std::wstring>>;

        using DocumentList = std::map<int, DocumentFields>;

        EventForm();

        //
        // Api
        //
        const std::shared_ptr<std::wstring>& GetField(const std::wstring& key) const;
        const std::optional<DocumentList>& GetDocumentList(const std::wstring& itemsSource) const;
        void AddAdditionalDocument(const std::wstring& type);
        bool RemoveAdditionalDocument(int documentId);
        void ResetAdditionalDocuments(const std::optional<AdditionalDocumentsDefinition>& additionalDocumentsDefinition);

        static const std::vector<std::wstring>& st_GetGroupFields(model::FormGroupId formGroupId);

    private:
        static DocumentFields st_CreateDocumentFields(const std::wstring& type);

    private:
        int nextDocumentId = 1;
        DocumentFields values;
        std::optional<DocumentList> additionalDocuments;
    };
}