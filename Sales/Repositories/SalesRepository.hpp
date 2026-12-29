#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <OmniCore/Base/Pagination.hpp>
#include <OmniData/DataTable.hpp>
#include <OmniData/DatabasePool.hpp>

#include "Sales/DTOs/SalesDTOs.hpp"

namespace omnisphere::repositories
{
    class SalesRepository
    {
    private:
        std::shared_ptr<omnisphere::data::DatabasePool> m_dbPool;

    public:
        explicit SalesRepository(std::shared_ptr<omnisphere::data::DatabasePool> dbPool);

        bool Create(const omnisphere::dtos::CreateSalesDocument& input, const std::vector<std::string>& mutationFields = {}) const;
        bool Update(const omnisphere::dtos::UpdateSalesDocument& input, const std::vector<std::string>& mutationFields = {}) const;
        bool Delete(const std::string& code) const;

        omnisphere::types::DataTable ReadAll(const std::vector<std::string>& fields = {}) const;
        omnisphere::types::DataTable Search(const omnisphere::dtos::GetSalesDocument& filter, const std::vector<std::string>& fields = {}) const;
        omnisphere::types::DataTable GetByEntry(int entry, const std::vector<std::string>& fields = {}) const;
        omnisphere::types::DataTable GetByCode(const std::string& code, const std::vector<std::string>& fields = {}) const;
        omnisphere::types::DataTable GetLinesByDocumentCode(const std::string& documentCode, const std::vector<std::string>& fields = {}) const;
        omnisphere::types::DataTableCursorPage GetPage(std::optional<int> afterEntry, int limit, const std::vector<std::string>& fields = {}) const;
    };
} // namespace omnisphere::repositories

