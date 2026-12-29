#pragma once

#include <boost/describe.hpp>
#include <optional>
#include <string>
#include <vector>

namespace omnisphere::models
{
    struct SalesDocumentLine
    {
        int Entry = 0;
        std::string DocumentCode;
        int LineNum = 0;
        std::string ItemCode;
        std::string ItemName;
        double Quantity = 1.0;
        double UnitPrice = 0.0;
        double Discount = 0.0;
        double TaxRate = 16.0;
        double LineTotal = 0.0;
        std::optional<std::string> Notes;
        std::string Status = "OPEN";
    };

    BOOST_DESCRIBE_STRUCT(SalesDocumentLine, (), (
        Entry, DocumentCode, LineNum, ItemCode, ItemName,
        Quantity, UnitPrice, Discount, TaxRate, LineTotal, Notes, Status
    ))

    struct SalesDocument
    {
        int Entry = 0;
        std::string Code;
        std::string DocType = "ORDER"; // QUOTATION | ORDER | RESERVE_INVOICE | INVOICE | CREDIT_NOTE
        std::string Status = "OPEN";   // DRAFT | OPEN | PAID | CANCELLED | CLOSED
        std::string StoreCode;
        std::optional<std::string> NodeCode;
        std::optional<std::string> CustomerCode;
        std::optional<std::string> CustomerTaxId;
        std::optional<std::string> BaseDocumentCode;
        std::optional<std::string> TableCode;
        std::optional<std::string> Folio;
        std::optional<std::string> ValidUntil;
        double Subtotal = 0.0;
        double TaxTotal = 0.0;
        double DiscountTotal = 0.0;
        double GrandTotal = 0.0;
        bool IsPaid = false;
        std::optional<std::string> PaymentMethodCode;
        std::optional<std::string> PaymentReference;
        std::optional<std::string> CancelReason;
        std::string CreatedBy = "SYSTEM";
        std::string CreateDate;
        std::optional<std::string> LastUpdatedBy;
        std::optional<std::string> UpdateDate;

        // Objeto hijo completo (Agregado Encabezado-Detalle)
        std::vector<SalesDocumentLine> Lines;
    };

    BOOST_DESCRIBE_STRUCT(SalesDocument, (), (
        Entry, Code, DocType, Status, StoreCode, NodeCode,
        CustomerCode, CustomerTaxId, BaseDocumentCode, TableCode,
        Folio, ValidUntil, Subtotal, TaxTotal, DiscountTotal, GrandTotal,
        IsPaid, PaymentMethodCode, PaymentReference, CancelReason,
        CreatedBy, CreateDate, LastUpdatedBy, UpdateDate
    ))
} // namespace omnisphere::models

