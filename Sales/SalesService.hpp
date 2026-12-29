#pragma once

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <OmniCore/Base/BaseService.hpp>
#include <OmniCore/Store/StoreService.hpp>
#include <OmniData/DataMapper.hpp>

#include "Sales/DTOs/SalesDTOs.hpp"
#include "Sales/Models/SalesDocument.hpp"
#include "Sales/Repositories/SalesRepository.hpp"

namespace omnisphere::services
{
    /**
     * @brief Servicio Comercial Unificado (OmniERP::SalesService).
     * Gestiona Cotizaciones (QUOTATION), Pedidos (ORDER), Facturas de Reserva (RESERVE_INVOICE)
     * y Facturas (INVOICE) como agregados completos Encabezado-Detalle.
     */
    class SalesService
        : public BaseService<
              omnisphere::repositories::SalesRepository,
              omnisphere::models::SalesDocument,
              omnisphere::dtos::CreateSalesDocument,
              omnisphere::dtos::UpdateSalesDocument,
              omnisphere::dtos::GetSalesDocument>
    {
    private:
        std::shared_ptr<omnisphere::services::StoreService> m_storeService;

        static void RecalculateTotals(omnisphere::dtos::CreateSalesDocument& doc)
        {
            double subtotal = 0.0;
            double taxTotal = 0.0;
            double discountTotal = 0.0;

            int lineNum = 1;
            for (auto& line : doc.Lines)
            {
                if (line.LineNum <= 0) line.LineNum = lineNum;
                ++lineNum;

                const double gross = line.Quantity * line.UnitPrice;
                const double net = gross - line.Discount;
                const double tax = net * (line.TaxRate / 100.0);
                line.LineTotal = net + tax;

                subtotal += net;
                discountTotal += line.Discount;
                taxTotal += tax;
            }

            doc.Subtotal = subtotal;
            doc.DiscountTotal = discountTotal;
            doc.TaxTotal = taxTotal;
            doc.GrandTotal = subtotal + taxTotal;
        }

        void ValidateStore(const omnisphere::models::SecurityContext& ctx, const std::string& storeCode) const
        {
            if (m_storeService && !storeCode.empty())
            {
                auto store = m_storeService->GetStoreDetail(ctx, storeCode);
                if (!store || !store->IsActive)
                {
                    throw std::runtime_error("SalesService: Store does not exist or is inactive.");
                }
            }
        }

    public:
        using Base = BaseService<
            omnisphere::repositories::SalesRepository,
            omnisphere::models::SalesDocument,
            omnisphere::dtos::CreateSalesDocument,
            omnisphere::dtos::UpdateSalesDocument,
            omnisphere::dtos::GetSalesDocument>;

        explicit SalesService(
            std::shared_ptr<omnisphere::repositories::SalesRepository> repo,
            std::shared_ptr<omnisphere::services::StoreService> storeService = nullptr,
            std::shared_ptr<omnisphere::services::Authorization> authService = nullptr,
            std::shared_ptr<omnisphere::services::LicenseService> licenseService = nullptr
        )
            : Base(std::move(repo), std::move(authService), "ERP.SALES", "", std::move(licenseService))
            , m_storeService(std::move(storeService))
        {
        }

        // --- Casos de Uso Comerciales ---
        std::optional<omnisphere::models::SalesDocument> CreateQuotation(
            const omnisphere::models::SecurityContext& ctx,
            omnisphere::dtos::CreateSalesDocument cmd
        ) const
        {
            EnforceAccess(ctx, "CREATE");
            ValidateStore(ctx, cmd.StoreCode);
            if (cmd.Lines.empty())
            {
                throw std::invalid_argument("SalesService::CreateQuotation: At least one line item is required.");
            }
            cmd.DocType = "QUOTATION";
            cmd.Status = "OPEN";
            if (!ctx.userCode.empty()) cmd.CreatedBy = ctx.userCode;
            RecalculateTotals(cmd);

            if (!Create(ctx, cmd)) return std::nullopt;
            return GetDocumentDetail(ctx, cmd.Code);
        }

        std::optional<omnisphere::models::SalesDocument> CreateSalesOrder(
            const omnisphere::models::SecurityContext& ctx,
            omnisphere::dtos::CreateSalesDocument cmd
        ) const
        {
            EnforceAccess(ctx, "CREATE");
            ValidateStore(ctx, cmd.StoreCode);
            if (cmd.Lines.empty())
            {
                throw std::invalid_argument("SalesService::CreateSalesOrder: At least one line item is required.");
            }
            cmd.DocType = "ORDER";
            if (cmd.Status.empty()) cmd.Status = "OPEN";
            if (!ctx.userCode.empty()) cmd.CreatedBy = ctx.userCode;
            RecalculateTotals(cmd);

            if (!Create(ctx, cmd)) return std::nullopt;
            return GetDocumentDetail(ctx, cmd.Code);
        }

        std::optional<omnisphere::models::SalesDocument> ConvertQuotationToOrder(
            const omnisphere::models::SecurityContext& ctx,
            const std::string& quotationCode
        ) const
        {
            EnforceAccess(ctx, "CREATE", quotationCode);
            auto quote = GetDocumentDetail(ctx, quotationCode);
            if (!quote || quote->DocType != "QUOTATION" || quote->Status != "OPEN")
            {
                throw std::runtime_error("SalesService::ConvertQuotationToOrder: Open quotation not found.");
            }

            omnisphere::dtos::CreateSalesDocument orderCmd;
            orderCmd.DocType = "ORDER";
            orderCmd.Status = "OPEN";
            orderCmd.StoreCode = quote->StoreCode;
            orderCmd.NodeCode = quote->NodeCode;
            orderCmd.CustomerCode = quote->CustomerCode;
            orderCmd.CustomerTaxId = quote->CustomerTaxId;
            orderCmd.BaseDocumentCode = quote->Code;
            orderCmd.TableCode = quote->TableCode;
            for (const auto& l : quote->Lines)
            {
                orderCmd.Lines.push_back({
                    "", l.LineNum, l.ItemCode, l.ItemName,
                    l.Quantity, l.UnitPrice, l.Discount, l.TaxRate, l.LineTotal, l.Notes, "OPEN"
                });
            }

            auto created = CreateSalesOrder(ctx, std::move(orderCmd));
            if (created)
            {
                omnisphere::dtos::UpdateSalesDocument closeQuote;
                closeQuote.Code = quotationCode;
                closeQuote.Status = "CLOSED";
                if (!ctx.userCode.empty()) closeQuote.LastUpdatedBy = ctx.userCode;
                Update(ctx, closeQuote);
            }
            return created;
        }

        std::optional<omnisphere::models::SalesDocument> EmitInvoice(
            const omnisphere::models::SecurityContext& ctx,
            const std::string& orderCode,
            const std::string& customerTaxId,
            bool isReserveInvoice = false
        ) const
        {
            EnforceAccess(ctx, "CREATE", orderCode);
            auto order = GetDocumentDetail(ctx, orderCode);
            if (!order || order->Status == "CANCELLED")
            {
                throw std::runtime_error("SalesService::EmitInvoice: Valid source order not found.");
            }
            if (customerTaxId.empty())
            {
                throw std::invalid_argument("SalesService::EmitInvoice: CustomerTaxId is required.");
            }

            omnisphere::dtos::CreateSalesDocument invCmd;
            invCmd.DocType = isReserveInvoice ? "RESERVE_INVOICE" : "INVOICE";
            invCmd.Status = order->IsPaid ? "PAID" : "OPEN";
            invCmd.StoreCode = order->StoreCode;
            invCmd.NodeCode = order->NodeCode;
            invCmd.CustomerCode = order->CustomerCode;
            invCmd.CustomerTaxId = customerTaxId;
            invCmd.BaseDocumentCode = order->Code;
            invCmd.IsPaid = order->IsPaid;
            invCmd.PaymentMethodCode = order->PaymentMethodCode;
            invCmd.PaymentReference = order->PaymentReference;
            for (const auto& l : order->Lines)
            {
                invCmd.Lines.push_back({
                    "", l.LineNum, l.ItemCode, l.ItemName,
                    l.Quantity, l.UnitPrice, l.Discount, l.TaxRate, l.LineTotal, l.Notes, "OPEN"
                });
            }
            if (!ctx.userCode.empty()) invCmd.CreatedBy = ctx.userCode;
            RecalculateTotals(invCmd);

            if (!Create(ctx, invCmd)) return std::nullopt;
            return GetDocumentDetail(ctx, invCmd.Code);
        }

        bool CancelDocument(
            const omnisphere::models::SecurityContext& ctx,
            const std::string& code,
            const std::string& reason
        ) const
        {
            EnforceAccess(ctx, "UPDATE", code);
            omnisphere::dtos::UpdateSalesDocument upd;
            upd.Code = code;
            upd.Status = "CANCELLED";
            upd.CancelReason = reason;
            if (!ctx.userCode.empty()) upd.LastUpdatedBy = ctx.userCode;
            return Update(ctx, upd);
        }

        std::optional<omnisphere::models::SalesDocument> GetDocumentDetail(
            const omnisphere::models::SecurityContext& ctx,
            const std::string& code
        ) const
        {
            auto doc = GetModelByCode(ctx, code);
            if (!doc) return std::nullopt;

            auto linesDt = m_repo->GetLinesByDocumentCode(doc->Code);
            doc->Lines = omnisphere::types::DataTableToModels<omnisphere::models::SalesDocumentLine>(linesDt);
            return doc;
        }

        std::vector<omnisphere::models::SalesDocument> ListDocuments(
            const omnisphere::models::SecurityContext& ctx,
            const omnisphere::dtos::GetSalesDocument& filter
        ) const
        {
            return SearchModels(ctx, filter);
        }
    };
} // namespace omnisphere::services

