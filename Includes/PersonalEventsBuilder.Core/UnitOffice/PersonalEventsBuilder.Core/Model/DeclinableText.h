#pragma once
#include <utility>
#include <string>

namespace unitoffice::personaleventsbuilder::core::model {
    struct DeclinableText {
        std::wstring dative;
        std::wstring genitive;
        std::wstring locative;
        std::wstring vocative;
        std::wstring accusative;
        std::wstring nominative;
        std::wstring instrumental;

        bool SetText(std::wstring value) {
            if (value == this->nominative) {
                return false;
            }
            *this = {};
            this->nominative = std::move(value);
            return true;
        }

        const std::wstring& GetGenitive() const noexcept {
            return this->OrNominative(this->genitive);
        }

        const std::wstring& GetDative() const noexcept {
            return this->OrNominative(this->dative);
        }

        const std::wstring& GetAccusative() const noexcept {
            return this->OrNominative(this->accusative);
        }

        const std::wstring& GetInstrumental() const noexcept {
            return this->OrNominative(this->instrumental);
        }

        const std::wstring& GetLocative() const noexcept {
            return this->OrNominative(this->locative);
        }

        const std::wstring& GetVocative() const noexcept {
            return this->OrNominative(this->vocative);
        }

        bool operator==(const DeclinableText&) const = default;

    private:
        const std::wstring& OrNominative(const std::wstring& value) const noexcept;
    };
}