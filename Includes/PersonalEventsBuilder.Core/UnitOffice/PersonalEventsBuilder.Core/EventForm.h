#pragma once
#include <initializer_list>
#include <stdexcept>
#include <memory>
#include <string>
#include <map>

namespace unitoffice::personaleventsbuilder::core {
    enum FormFeature : unsigned {
        None = 0,
        Document = 1,
        Treatment = 2
    };

    class EventForm {
    public:
        EventForm() {
            this->DefineFields(None, {L"person.fullName", L"person.rank", L"document.number", L"document.date"});
            this->DefineFields(Document, {L"L1", L"L2", L"B1", L"B2"});
            this->DefineFields(Treatment, {L"R1", L"R2", L"C1", L"C2"});
            this->DefineFields(Document | Treatment, {L"D1", L"D2", L"D3"});
        }

        const std::shared_ptr<std::wstring>& GetField(const std::wstring& key, unsigned features) const {
            const auto it = this->values.find(key);
            if (it == this->values.end()) {
                throw std::invalid_argument("Unknown form field: " + EventForm::EncodeKey(key));
            }
            if ((features & it->second.requiredFeatures) != it->second.requiredFeatures) {
                throw std::invalid_argument("Unavailable form field: " + EventForm::EncodeKey(key));
            }
            return it->second.value;
        }

        static unsigned Features(const std::wstring& profile) noexcept {
            if (profile == L"DocumentAndTreatment") {
                return Document | Treatment;
            }
            if (profile == L"Document") {
                return Document;
            }
            return profile == L"Treatment" ? Treatment : None;
        }

    private:
        struct Field {
            unsigned requiredFeatures;
            std::shared_ptr<std::wstring> value;
        };

        void DefineFields(unsigned requiredFeatures, std::initializer_list<const wchar_t*> keys) {
            for (const auto* key : keys) {
                this->values.emplace(key, Field{requiredFeatures, std::make_shared<std::wstring>()});
            }
        }

        static std::string EncodeKey(const std::wstring& key) {
            std::string result;
            for (const auto ch : key) {
                result.push_back(ch > 127 ? '?' : static_cast<char>(ch));
            }
            return result;
        }

        std::map<std::wstring, Field> values;
    };
}