#pragma once
#include "Model/FormFeature.h"

#include <initializer_list>
#include <memory>
#include <string>
#include <map>

namespace unitoffice::personaleventsbuilder::core {
    class EventForm {
    public:
        using DocumentFields = std::map<std::wstring, std::shared_ptr<std::wstring>>;

        EventForm() {
            this->DefineFields(model::FormFeature::None, {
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
                });
            this->DefineFields(model::FormFeature::EventPlace, {
                L"event.place",
                });
            this->DefineFields(model::FormFeature::DestinationPlace, {
                L"destinationPlace.name",
                L"destinationPlace.shortName",
                });
            this->DefineFields(model::FormFeature::SourcePlace, {
                L"sourcePlace.name",
                L"sourcePlace.shortName",
                });
            this->DefineFields(model::FormFeature::ArrivalDate, {
                L"arrival.date",
                });
            this->DefineFields(model::FormFeature::StatusChangeDate, {
                L"status.changeDate",
                });
            this->DefineFields(model::FormFeature::DepartureTerm, {
                L"departure.term",
                });
        }

        const std::shared_ptr<std::wstring>& GetField(const std::wstring& key, int features) const;

        const std::map<int, DocumentFields>& GetDocumentList(const std::wstring& itemsSource) const;
        void AddAdditionalDocument(const std::wstring& type);
        bool RemoveAdditionalDocument(int documentId);
        void ResetAdditionalDocuments(bool enabled);

    private:
        struct Field {
            int requiredFeatures;
            std::shared_ptr<std::wstring> value;
        };

        void DefineFields(int requiredFeatures, std::initializer_list<const wchar_t*> keys) {
            for (const auto* key : keys) {
                this->values.emplace(key, Field{requiredFeatures, std::make_shared<std::wstring>()});
            }
        }

        std::map<std::wstring, Field> values;
        static DocumentFields st_CreateDocumentFields(const std::wstring& type);

        int nextDocumentId = 1;
        std::map<int, DocumentFields> additionalDocuments;
    };
}