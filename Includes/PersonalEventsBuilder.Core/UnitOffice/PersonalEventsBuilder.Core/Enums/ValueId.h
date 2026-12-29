#pragma once
#include <string_view>

namespace unitoffice::personaleventsbuilder::core::enums {
    enum class ValueId {
        None,
        PersonName,
        PersonRank,
        PersonTaxId,
        PersonPositionCode,
        PersonPositionTitle,
        ReportAuthorName,
        ReportAuthorRank,
        ReportAuthorPositionCode,
        ReportIncomingNumber,
        ReportIncomingDate,
        HospitalName,
        HospitalShortName,
        DocumentType,
        DocumentNumber,
        DocumentDate,
        EventPlace,
        ArrivalDate,
        DepartureDate,
        DepartureTerm,
        StatusChangeDate,
        ReportAuthorTaxId,
        ReportAuthorPositionTitle,
    };

    constexpr std::wstring_view ValueName(ValueId valueId) {
        switch (valueId) {
        case ValueId::PersonName:
            return L"fullName";
        case ValueId::PersonRank:
            return L"rank";
        case ValueId::PersonTaxId:
            return L"taxId";
        case ValueId::PersonPositionCode:
            return L"positionCode";
        case ValueId::PersonPositionTitle:
            return L"position";
        case ValueId::ReportAuthorName:
            return L"reportName";
        case ValueId::ReportAuthorRank:
            return L"reportRank";
        case ValueId::ReportAuthorPositionCode:
            return L"reportPositionCode";
        case ValueId::ReportIncomingNumber:
            return L"incomingNumber";
        case ValueId::ReportIncomingDate:
            return L"incomingDate";
        case ValueId::HospitalName:
            return L"hospital";
        case ValueId::HospitalShortName:
            return L"hospitalShortName";
        case ValueId::DocumentType:
            return L"documentType";
        case ValueId::DocumentNumber:
            return L"documentNumber";
        case ValueId::DocumentDate:
            return L"documentDate";
        case ValueId::EventPlace:
            return L"eventPlace";
        case ValueId::ArrivalDate:
            return L"arrivalDate";
        case ValueId::DepartureDate:
            return L"departureDate";
        case ValueId::DepartureTerm:
            return L"departureTerm";
        case ValueId::StatusChangeDate:
            return L"statusChangeDate";
        case ValueId::ReportAuthorTaxId:
            return L"reportTaxId";
        case ValueId::ReportAuthorPositionTitle:
            return L"reportPositionTitle";
        default:
            return {};
        }
    }
}