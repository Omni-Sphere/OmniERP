#include "Inventory/InventoryService.hpp"

#include <OmniData/DataMapper.hpp>
#include <stdexcept>

namespace omnisphere::services
{
    static void RequireAuthenticated(const omnisphere::models::SecurityContext& ctx, const char* op)
    {
        if (!ctx.isAuthenticated())
        {
            throw std::runtime_error(std::string("401 Unauthorized: User authentication required for ") + op + ".");
        }
    }

    // =========================================================================
    // ItemGroup
    // =========================================================================

    bool InventoryService::CreateItemGroup(
        const omnisphere::models::SecurityContext& ctx,
        const omnisphere::dtos::CreateItemGroup& input,
        const std::vector<std::string>& /*mutationFields*/
    ) const
    {
        if (!m_itemGroupRepo)
        {
            throw std::runtime_error("InventoryService: ItemGroup repository is null.");
        }
        RequireAuthenticated(ctx, "CreateItemGroup");
        Authorize(ctx, "CREATE");
        return m_itemGroupRepo->Create(input);
    }

    bool InventoryService::UpdateItemGroup(
        const omnisphere::models::SecurityContext& ctx,
        const omnisphere::dtos::UpdateItemGroup& input,
        const std::vector<std::string>& /*mutationFields*/
    ) const
    {
        if (!m_itemGroupRepo)
        {
            throw std::runtime_error("InventoryService: ItemGroup repository is null.");
        }
        RequireAuthenticated(ctx, "UpdateItemGroup");
        Authorize(ctx, "UPDATE");
        return m_itemGroupRepo->Update(input);
    }

    bool InventoryService::DeleteItemGroup(
        const omnisphere::models::SecurityContext& ctx,
        const std::string& code
    ) const
    {
        if (!m_itemGroupRepo)
        {
            throw std::runtime_error("InventoryService: ItemGroup repository is null.");
        }
        RequireAuthenticated(ctx, "DeleteItemGroup");
        Authorize(ctx, "DELETE", code);
        throw std::runtime_error("InventoryService::DeleteItemGroup: Soft-delete not yet wired in ItemGroup repository.");
    }

    omnisphere::types::DataTable InventoryService::ReadAllItemGroups(
        const omnisphere::models::SecurityContext& ctx,
        const std::vector<std::string>& fields
    ) const
    {
        if (!m_itemGroupRepo)
        {
            throw std::runtime_error("InventoryService: ItemGroup repository is null.");
        }
        Authorize(ctx, "READ");
        return m_itemGroupRepo->ReadAll(fields);
    }

    std::vector<omnisphere::models::ItemGroup> InventoryService::GetItemGroupModels(
        const omnisphere::models::SecurityContext& ctx,
        const std::vector<std::string>& fields
    ) const
    {
        const auto dt = ReadAllItemGroups(ctx, fields);
        return omnisphere::types::DataTableToModels<omnisphere::models::ItemGroup>(dt);
    }

    std::optional<omnisphere::models::ItemGroup> InventoryService::GetItemGroupByCode(
        const omnisphere::models::SecurityContext& ctx,
        const std::string& code,
        const std::vector<std::string>& fields
    ) const
    {
        if (!m_itemGroupRepo)
        {
            throw std::runtime_error("InventoryService: ItemGroup repository is null.");
        }
        Authorize(ctx, "READ", code);

        omnisphere::dtos::GetItemGroup filter;
        filter.Code = code;
        const auto dt = m_itemGroupRepo->Search(fields, filter);
        if (dt.RowsCount() == 0)
        {
            return std::nullopt;
        }
        return omnisphere::types::FromDataRow<omnisphere::models::ItemGroup>(dt[0]);
    }

    // =========================================================================
    // ItemBrand
    // =========================================================================

    bool InventoryService::CreateItemBrand(
        const omnisphere::models::SecurityContext& ctx,
        const omnisphere::dtos::CreateItemBrand& input,
        const std::vector<std::string>& /*mutationFields*/
    ) const
    {
        if (!m_itemBrandRepo)
        {
            throw std::runtime_error("InventoryService: ItemBrand repository is null.");
        }
        RequireAuthenticated(ctx, "CreateItemBrand");
        Authorize(ctx, "CREATE");
        return m_itemBrandRepo->Create(input);
    }

    bool InventoryService::UpdateItemBrand(
        const omnisphere::models::SecurityContext& ctx,
        const omnisphere::dtos::UpdateItemBrand& input,
        const std::vector<std::string>& /*mutationFields*/
    ) const
    {
        if (!m_itemBrandRepo)
        {
            throw std::runtime_error("InventoryService: ItemBrand repository is null.");
        }
        RequireAuthenticated(ctx, "UpdateItemBrand");
        Authorize(ctx, "UPDATE");
        return m_itemBrandRepo->Update(input);
    }

    bool InventoryService::DeleteItemBrand(
        const omnisphere::models::SecurityContext& ctx,
        const std::string& code
    ) const
    {
        if (!m_itemBrandRepo)
        {
            throw std::runtime_error("InventoryService: ItemBrand repository is null.");
        }
        RequireAuthenticated(ctx, "DeleteItemBrand");
        Authorize(ctx, "DELETE", code);
        throw std::runtime_error("InventoryService::DeleteItemBrand: Soft-delete not yet wired in ItemBrand repository.");
    }

    omnisphere::types::DataTable InventoryService::ReadAllItemBrands(
        const omnisphere::models::SecurityContext& ctx,
        const std::vector<std::string>& fields
    ) const
    {
        if (!m_itemBrandRepo)
        {
            throw std::runtime_error("InventoryService: ItemBrand repository is null.");
        }
        Authorize(ctx, "READ");
        return m_itemBrandRepo->ReadAll(fields);
    }

    std::vector<omnisphere::models::ItemBrand> InventoryService::GetItemBrandModels(
        const omnisphere::models::SecurityContext& ctx,
        const std::vector<std::string>& fields
    ) const
    {
        const auto dt = ReadAllItemBrands(ctx, fields);
        return omnisphere::types::DataTableToModels<omnisphere::models::ItemBrand>(dt);
    }

    std::optional<omnisphere::models::ItemBrand> InventoryService::GetItemBrandByCode(
        const omnisphere::models::SecurityContext& ctx,
        const std::string& code,
        const std::vector<std::string>& fields
    ) const
    {
        if (!m_itemBrandRepo)
        {
            throw std::runtime_error("InventoryService: ItemBrand repository is null.");
        }
        Authorize(ctx, "READ", code);

        omnisphere::dtos::GetItemBrand filter;
        filter.Code = code;
        const auto dt = m_itemBrandRepo->Search(fields, filter);
        if (dt.RowsCount() == 0)
        {
            return std::nullopt;
        }
        return omnisphere::types::FromDataRow<omnisphere::models::ItemBrand>(dt[0]);
    }
} // namespace omnisphere::services
