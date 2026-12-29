#pragma once

#include <boost/describe.hpp>
#include <optional>
#include <string>
#include <vector>

namespace omnisphere::dtos
{
    struct SalesDocumentLineInput
    {
        std::string DocumentCode;
        int LineNum = 1;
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

    BOOST_DESCRIBE_STRUCT(SalesDocumentLineInput, (), (
        DocumentCode, LineNum, ItemCode, ItemName,
        Quantity, UnitPrice, Discount, TaxRate, LineTotal, Notes, Status
    ))

    struct CreateSalesDocument
    {
        std::string Code;
        std::string DocType = "ORDER";
        std::string Status = "OPEN";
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
        std::string CreatedBy = "SYSTEM";
        std::string CreateDate;

        std::vector<SalesDocumentLineInput> Lines;
    };

    BOOST_DESCRIBE_STRUCT(CreateSalesDocument, (), (
        Code, DocType, Status, StoreCode, NodeCode,
        CustomerCode, CustomerTaxId, BaseDocumentCode, TableCode,
        Folio, ValidUntil, Subtotal, TaxTotal, DiscountTotal, GrandTotal,
        IsPaid, PaymentMethodCode, PaymentReference, CreatedBy, CreateDate
    ))

    struct UpdateSalesDocument
    {
        std::string Code;
        std::optional<std::string> Status;
        std::optional<std::string> Folio;
        std::optional<double> Subtotal;
        std::optional<double> TaxTotal;
        std::optional<double> DiscountTotal;
        std::optional<double> GrandTotal;
        std::optional<bool> IsPaid;
        std::optional<std::string> PaymentMethodCode;
        std::optional<std::string> PaymentReference;
        std::optional<std::string> CancelReason;
        std::string LastUpdatedBy = "SYSTEM";
        std::string UpdateDate;

        std::optional<std::vector<SalesDocumentLineInput>> Lines;
    };

    BOOST_DESCRIBE_STRUCT(UpdateSalesDocument, (), (
        Status, Folio, Subtotal, TaxTotal, DiscountTotal, GrandTotal,
        IsPaid, PaymentMethodCode, PaymentReference, CancelReason,
        LastUpdatedBy, UpdateDate
    ))

    struct GetSalesDocument
    {
        std::optional<int> Entry;
        std::optional<std::string> Code;
        std::optional<std::string> DocType;
        std::optional<std::string> Status;
        std::optional<std::string> StoreCode;
        std::optional<std::string> CustomerCode;
        std::optional<std::string> TableCode;
    };
} // namespace omnisphere::dtos

