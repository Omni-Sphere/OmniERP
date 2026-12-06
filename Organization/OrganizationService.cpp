#include "Organization/OrganizationService.hpp"

#include <OmniData/DataMapper.hpp>
#include <stdexcept>

namespace omnisphere::services
{
    static void RequireOrgAuth(const omnisphere::models::SecurityContext& ctx, const char* op)
    {
        if (!ctx.isAuthenticated())
        {
            throw std::runtime_error(std::string("401 Unauthorized: User authentication required for ") + op + ".");
        }
    }

    bool OrganizationService::CreateDepartment(
        const omnisphere::models::SecurityContext& ctx,
        const omnisphere::dtos::CreateDepartment& input,
        const std::vector<std::string>& /*mutationFields*/
    ) const
    {
        if (!m_departmentRepo)
        {
            throw std::runtime_error("OrganizationService: DepartmentRepository is null.");
        }
        RequireOrgAuth(ctx, "CreateDepartment");
        Authorize(ctx, "CREATE");
        return m_departmentRepo->Create(input);
    }

    bool OrganizationService::UpdateDepartment(
        const omnisphere::models::SecurityContext& ctx,
        const omnisphere::dtos::UpdateDepartment& input,
        const std::vector<std::string>& /*mutationFields*/
    ) const
    {
        if (!m_departmentRepo)
        {
            throw std::runtime_error("OrganizationService: DepartmentRepository is null.");
        }
        RequireOrgAuth(ctx, "UpdateDepartment");
        Authorize(ctx, "UPDATE");
        return m_departmentRepo->Update(input);
    }

    bool OrganizationService::DeleteDepartment(
        const omnisphere::models::SecurityContext& ctx,
        const std::string& code
    ) const
    {
        if (!m_departmentRepo)
        {
            throw std::runtime_error("OrganizationService: DepartmentRepository is null.");
        }
        RequireOrgAuth(ctx, "DeleteDepartment");
        Authorize(ctx, "DELETE", code);

        omnisphere::dtos::GetDepartment filter;
        filter.Code = code;
        const auto dt = m_departmentRepo->Read(filter, {"Entry"});
        if (dt.RowsCount() == 0)
        {
            return false;
        }
        const auto dept = omnisphere::types::FromDataRow<omnisphere::models::Department>(dt[0]);
        return m_departmentRepo->Delete(dept.Entry);
    }

    omnisphere::types::DataTable OrganizationService::ReadAllDepartments(
        const omnisphere::models::SecurityContext& ctx,
        const std::vector<std::string>& fields
    ) const
    {
        if (!m_departmentRepo)
        {
            throw std::runtime_error("OrganizationService: DepartmentRepository is null.");
        }
        Authorize(ctx, "READ");
        return m_departmentRepo->ReadAll(fields);
    }

    std::vector<omnisphere::models::Department> OrganizationService::GetDepartmentModels(
        const omnisphere::models::SecurityContext& ctx,
        const std::vector<std::string>& fields
    ) const
    {
        const auto dt = ReadAllDepartments(ctx, fields);
        return omnisphere::types::DataTableToModels<omnisphere::models::Department>(dt);
    }

    std::optional<omnisphere::models::Department> OrganizationService::GetDepartmentByCode(
        const omnisphere::models::SecurityContext& ctx,
        const std::string& code,
        const std::vector<std::string>& fields
    ) const
    {
        if (!m_departmentRepo)
        {
            throw std::runtime_error("OrganizationService: DepartmentRepository is null.");
        }
        Authorize(ctx, "READ", code);

        omnisphere::dtos::GetDepartment filter;
        filter.Code = code;
        const auto dt = m_departmentRepo->Read(filter, fields);
        if (dt.RowsCount() == 0)
        {
            return std::nullopt;
        }
        return omnisphere::types::FromDataRow<omnisphere::models::Department>(dt[0]);
    }

    omnisphere::types::CursorPage<std::vector<omnisphere::models::Department>>
    OrganizationService::GetDepartmentPage(
        const omnisphere::models::SecurityContext& ctx,
        const omnisphere::types::PaginationArgs& pagination,
        const std::vector<std::string>& fields
    ) const
    {
        const auto all = GetDepartmentModels(ctx, fields);

        omnisphere::types::CursorPage<std::vector<omnisphere::models::Department>> page;
        page.totalCount = static_cast<int>(all.size());

        std::vector<omnisphere::models::Department> filtered;
        for (const auto& dept : all)
        {
            if (pagination.afterEntry.has_value() && dept.Entry <= pagination.afterEntry.value())
            {
                continue;
            }
            filtered.push_back(dept);
            if (static_cast<int>(filtered.size()) > pagination.limit)
            {
                break;
            }
        }

        if (static_cast<int>(filtered.size()) > pagination.limit)
        {
            page.hasNextPage = true;
            filtered.pop_back();
        }
        page.hasPreviousPage = pagination.afterEntry.has_value();
        if (!filtered.empty())
        {
            page.prevCursor = filtered.front().Entry;
            page.nextCursor = filtered.back().Entry;
        }
        page.dataTable = std::move(filtered);
        return page;
    }
} // namespace omnisphere::services
