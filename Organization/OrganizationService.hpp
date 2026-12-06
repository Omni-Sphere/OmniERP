#pragma once

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <OmniCore/Base/BaseService.hpp>
#include <OmniData/DataMapper.hpp>
#include <OmniData/DatabasePool.hpp>

#include "Store/DTOs/CreateStore.hpp"
#include "Store/DTOs/SearchStore.hpp"
#include "Store/DTOs/UpdateStore.hpp"
#include "Store/Models/Store.hpp"
#include "Store/Repositories/Store.hpp"

#include "Department/DTOs/Department.hpp"
#include "Department/Models/Department.hpp"
#include "Department/Repositories/Department.hpp"

namespace omnisphere::services
{
    /**
     * @brief Servicio de Estructura Organizacional (OmniERP).
     *
     * Enfoque orientado a servicios (patrón OmniRoute::Event):
     * Orquesta Sucursales/Almacenes (Store) y Departamentos (Department) bajo un solo servicio
     * con autorización, consultas dinámicas (AST fields), mapeo reflexivo DataMapper y paginación Relay.
     */
    class OrganizationService
        : public BaseService<
              omnisphere::repositories::Store,
              omnisphere::models::Store,
              omnisphere::dtos::CreateStore,
              omnisphere::dtos::UpdateStore,
              omnisphere::dtos::SearchStore>
    {
    private:
        std::shared_ptr<omnisphere::repositories::DepartmentRepository> m_departmentRepo;

    public:
        using Base = BaseService<
            omnisphere::repositories::Store,
            omnisphere::models::Store,
            omnisphere::dtos::CreateStore,
            omnisphere::dtos::UpdateStore,
            omnisphere::dtos::SearchStore>;

        explicit OrganizationService(
            std::shared_ptr<omnisphere::repositories::Store> storeRepo,
            std::shared_ptr<omnisphere::repositories::DepartmentRepository> departmentRepo = nullptr,
            std::shared_ptr<omnisphere::services::Authorization> authService = nullptr
        )
            : Base(std::move(storeRepo), std::move(authService), "ERP.ORGANIZATION")
            , m_departmentRepo(std::move(departmentRepo))
        {
        }

        // --- Operaciones de Departamentos (Department) ---
        bool CreateDepartment(
            const omnisphere::models::SecurityContext& ctx,
            const omnisphere::dtos::CreateDepartment& input,
            const std::vector<std::string>& mutationFields = {}
        ) const;

        bool UpdateDepartment(
            const omnisphere::models::SecurityContext& ctx,
            const omnisphere::dtos::UpdateDepartment& input,
            const std::vector<std::string>& mutationFields = {}
        ) const;

        bool DeleteDepartment(
            const omnisphere::models::SecurityContext& ctx,
            const std::string& code
        ) const;

        omnisphere::types::DataTable ReadAllDepartments(
            const omnisphere::models::SecurityContext& ctx,
            const std::vector<std::string>& fields = {}
        ) const;

        std::vector<omnisphere::models::Department> GetDepartmentModels(
            const omnisphere::models::SecurityContext& ctx,
            const std::vector<std::string>& fields = {}
        ) const;

        std::optional<omnisphere::models::Department> GetDepartmentByCode(
            const omnisphere::models::SecurityContext& ctx,
            const std::string& code,
            const std::vector<std::string>& fields = {}
        ) const;

        omnisphere::types::CursorPage<std::vector<omnisphere::models::Department>> GetDepartmentPage(
            const omnisphere::models::SecurityContext& ctx,
            const omnisphere::types::PaginationArgs& pagination,
            const std::vector<std::string>& fields = {}
        ) const;

    protected:
        void OnBeforeCreate(
            const omnisphere::models::SecurityContext& ctx,
            const omnisphere::dtos::CreateStore& /*input*/
        ) const override
        {
            if (!ctx.isAuthenticated())
            {
                throw std::runtime_error("401 Unauthorized: User authentication required to create a store.");
            }
        }
    };
} // namespace omnisphere::services
