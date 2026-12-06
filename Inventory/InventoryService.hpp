#pragma once

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <OmniCore/Base/BaseService.hpp>
#include <OmniData/DataMapper.hpp>
#include <OmniData/DatabasePool.hpp>

#include "Item/DTOs/CreateItem.hpp"
#include "Item/DTOs/ItemFilter.hpp"
#include "Item/DTOs/UpdateItem.hpp"
#include "Item/Models/Item.hpp"
#include "Item/Repositories/Item.hpp"

#include "ItemGroup/DTOs/CreateItemGroup.hpp"
#include "ItemGroup/DTOs/GetItemGroup.hpp"
#include "ItemGroup/DTOs/UpdateItemGroup.hpp"
#include "ItemGroup/Models/ItemGroup.hpp"
#include "ItemGroup/Repositories/ItemGroup.hpp"

#include "ItemBrand/DTOs/CreateItemBrand.hpp"
#include "ItemBrand/DTOs/GetItemBrand.hpp"
#include "ItemBrand/DTOs/UpdateItemBrand.hpp"
#include "ItemBrand/Models/ItemBrand.hpp"
#include "ItemBrand/Repositories/ItemBrand.hpp"

namespace omnisphere::services
{
    /**
     * @brief Servicio de Inventario y Catálogo de Artículos (OmniERP).
     *
     * Enfoque orientado a servicios (patrón OmniRoute::Event):
     * Orquesta de forma unificada Artículos (Item), Grupos (ItemGroup) y Marcas (ItemBrand)
     * con autorización granular, consultas dinámicas (AST fields), mapeo reflexivo DataMapper
     * y paginación Relay por cursor.
     */
    class InventoryService
        : public BaseService<
              omnisphere::repositories::Item,
              omnisphere::models::Item,
              omnisphere::dtos::CreateItem,
              omnisphere::dtos::UpdateItem,
              omnisphere::dtos::ItemFilter>
    {
    private:
        std::shared_ptr<omnisphere::repositories::ItemGroup> m_itemGroupRepo;
        std::shared_ptr<omnisphere::repositories::ItemBrand> m_itemBrandRepo;

    public:
        using Base = BaseService<
            omnisphere::repositories::Item,
            omnisphere::models::Item,
            omnisphere::dtos::CreateItem,
            omnisphere::dtos::UpdateItem,
            omnisphere::dtos::ItemFilter>;

        explicit InventoryService(
            std::shared_ptr<omnisphere::repositories::Item> itemRepo,
            std::shared_ptr<omnisphere::repositories::ItemGroup> itemGroupRepo = nullptr,
            std::shared_ptr<omnisphere::repositories::ItemBrand> itemBrandRepo = nullptr,
            std::shared_ptr<omnisphere::services::Authorization> authService = nullptr
        )
            : Base(std::move(itemRepo), std::move(authService), "ERP.INVENTORY")
            , m_itemGroupRepo(std::move(itemGroupRepo))
            , m_itemBrandRepo(std::move(itemBrandRepo))
        {
        }

        // --- Operaciones adicionales de Artículos (Item) ---
        omnisphere::types::DataTable GetItemsByIds(
            const omnisphere::models::SecurityContext& ctx,
            const std::vector<int>& ids
        ) const
        {
            EnsureRepository();
            Authorize(ctx, "READ");
            return m_repo->GetByIds(ids);
        }

        // --- Operaciones de Grupos de Artículos (ItemGroup) ---
        bool CreateItemGroup(
            const omnisphere::models::SecurityContext& ctx,
            const omnisphere::dtos::CreateItemGroup& input,
            const std::vector<std::string>& mutationFields = {}
        ) const;

        bool UpdateItemGroup(
            const omnisphere::models::SecurityContext& ctx,
            const omnisphere::dtos::UpdateItemGroup& input,
            const std::vector<std::string>& mutationFields = {}
        ) const;

        bool DeleteItemGroup(
            const omnisphere::models::SecurityContext& ctx,
            const std::string& code
        ) const;

        omnisphere::types::DataTable ReadAllItemGroups(
            const omnisphere::models::SecurityContext& ctx,
            const std::vector<std::string>& fields = {}
        ) const;

        std::vector<omnisphere::models::ItemGroup> GetItemGroupModels(
            const omnisphere::models::SecurityContext& ctx,
            const std::vector<std::string>& fields = {}
        ) const;

        std::optional<omnisphere::models::ItemGroup> GetItemGroupByCode(
            const omnisphere::models::SecurityContext& ctx,
            const std::string& code,
            const std::vector<std::string>& fields = {}
        ) const;

        // --- Operaciones de Marcas de Artículos (ItemBrand) ---
        bool CreateItemBrand(
            const omnisphere::models::SecurityContext& ctx,
            const omnisphere::dtos::CreateItemBrand& input,
            const std::vector<std::string>& mutationFields = {}
        ) const;

        bool UpdateItemBrand(
            const omnisphere::models::SecurityContext& ctx,
            const omnisphere::dtos::UpdateItemBrand& input,
            const std::vector<std::string>& mutationFields = {}
        ) const;

        bool DeleteItemBrand(
            const omnisphere::models::SecurityContext& ctx,
            const std::string& code
        ) const;

        omnisphere::types::DataTable ReadAllItemBrands(
            const omnisphere::models::SecurityContext& ctx,
            const std::vector<std::string>& fields = {}
        ) const;

        std::vector<omnisphere::models::ItemBrand> GetItemBrandModels(
            const omnisphere::models::SecurityContext& ctx,
            const std::vector<std::string>& fields = {}
        ) const;

        std::optional<omnisphere::models::ItemBrand> GetItemBrandByCode(
            const omnisphere::models::SecurityContext& ctx,
            const std::string& code,
            const std::vector<std::string>& fields = {}
        ) const;

    protected:
        void OnBeforeCreate(
            const omnisphere::models::SecurityContext& ctx,
            const omnisphere::dtos::CreateItem& input
        ) const override
        {
            if (!ctx.isAuthenticated())
            {
                throw std::runtime_error("401 Unauthorized: User authentication required to create an item.");
            }
            if (input.Code.empty())
            {
                throw std::invalid_argument("Item Code cannot be empty.");
            }
        }

        void OnBeforeUpdate(
            const omnisphere::models::SecurityContext& ctx,
            const omnisphere::dtos::UpdateItem& /*input*/
        ) const override
        {
            if (!ctx.isAuthenticated())
            {
                throw std::runtime_error("401 Unauthorized: User authentication required to update an item.");
            }
        }
    };
} // namespace omnisphere::services
