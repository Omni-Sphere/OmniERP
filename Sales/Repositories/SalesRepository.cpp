#include "Sales/Repositories/SalesRepository.hpp"
#include "Sales/Models/SalesDocument.hpp"

#include <OmniCore/Identity/Repositories/IdentityRepository.hpp>
#include <OmniData/QueryBuilder.hpp>
#include <chrono>
#include <ctime>
#include <iostream>

namespace omnisphere::repositories
{
    static constexpr const char* kSalesDocTable = "erp.\"SalesDocuments\"";
    static constexpr const char* kSalesLineTable = "erp.\"SalesDocumentLines\"";

    static std::string SalesUtcNow()
    {
        auto now = std::chrono::system_clock::now();
        auto t = std::chrono::system_clock::to_time_t(now);
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::gmtime(&t));
        return buf;
    }

    static std::string PrefixForDocType(const std::string& docType)
    {
        if (docType == "QUOTATION") return "QT";
        if (docType == "RESERVE_INVOICE") return "RINV";
        if (docType == "INVOICE") return "INV";
        if (docType == "CREDIT_NOTE") return "CN";
        return "SO";
    }

    SalesRepository::SalesRepository(std::shared_ptr<omnisphere::data::DatabasePool> dbPool)
        : m_dbPool(std::move(dbPool))
    {
    }

    bool SalesRepository::Create(const omnisphere::dtos::CreateSalesDocument& input, const std::vector<std::string>& mutationFields) const
    {
        if (!m_dbPool) return false;
        auto conn = m_dbPool->Acquire();
        try
        {
            conn->BeginTransaction();
            auto mutableInput = input;
            if (mutableInput.Code.empty())
            {
                IdentityRepository identityRepo(m_dbPool);
                mutableInput.Code = identityRepo.GetNextCode(
                    conn, "SalesDocument_" + mutableInput.DocType, PrefixForDocType(mutableInput.DocType)
                );
            }
            if (mutableInput.CreateDate.empty())
            {
                mutableInput.CreateDate = SalesUtcNow();
            }

            auto headerInsert = omnisphere::types::BuildInsertQuery(kSalesDocTable, 0, mutableInput, mutationFields);
            if (!conn->RunPrepared(headerInsert.Query, headerInsert.Parameters, "SalesRepository::CreateHeader"))
            {
                conn->RollbackTransaction();
                return false;
            }

            int lineCounter = 1;
            for (auto line : mutableInput.Lines)
            {
                line.DocumentCode = mutableInput.Code;
                if (line.LineNum <= 0) line.LineNum = lineCounter;
                ++lineCounter;

                auto lineInsert = omnisphere::types::BuildInsertQuery(kSalesLineTable, 0, line, {});
                if (!conn->RunPrepared(lineInsert.Query, lineInsert.Parameters, "SalesRepository::CreateLine"))
                {
                    conn->RollbackTransaction();
                    return false;
                }
            }

            conn->CommitTransaction();
            return true;
        }
        catch (const std::exception& ex)
        {
            conn->RollbackTransaction();
            std::cerr << "[SalesRepository::Create] " << ex.what() << std::endl;
            return false;
        }
    }

    bool SalesRepository::Update(const omnisphere::dtos::UpdateSalesDocument& input, const std::vector<std::string>& mutationFields) const
    {
        if (!m_dbPool || input.Code.empty()) return false;
        auto conn = m_dbPool->Acquire();
        try
        {
            conn->BeginTransaction();
            auto updateCols = omnisphere::types::ExtractUpdateColumns(input, mutationFields);
            if (!updateCols.empty())
            {
                updateCols.push_back({"\"UpdateDate\"", omnisphere::types::MakeSQLParam(input.UpdateDate.empty() ? SalesUtcNow() : input.UpdateDate)});
                auto updateResult = omnisphere::types::BuildUpdateQuery(
                    kSalesDocTable, updateCols, "\"Code\"", omnisphere::types::MakeSQLParam(input.Code)
                );
                if (!conn->RunPrepared(updateResult.Query, updateResult.Parameters, "SalesRepository::UpdateHeader"))
                {
                    conn->RollbackTransaction();
                    return false;
                }
            }

            if (input.Lines.has_value())
            {
                const std::string delSql = std::string("DELETE FROM ") + kSalesLineTable + " WHERE \"DocumentCode\" = ?";
                if (!conn->RunPrepared(delSql, std::vector<omnisphere::types::SQLParam>{ input.Code }, "SalesRepository::ReplaceLines"))
                {
                    conn->RollbackTransaction();
                    return false;
                }

                int lineCounter = 1;
                for (auto line : *input.Lines)
                {
                    line.DocumentCode = input.Code;
                    if (line.LineNum <= 0) line.LineNum = lineCounter;
                    ++lineCounter;

                    auto lineInsert = omnisphere::types::BuildInsertQuery(kSalesLineTable, 0, line, {});
                    if (!conn->RunPrepared(lineInsert.Query, lineInsert.Parameters, "SalesRepository::InsertLine"))
                    {
                        conn->RollbackTransaction();
                        return false;
                    }
                }
            }

            conn->CommitTransaction();
            return true;
        }
        catch (const std::exception& ex)
        {
            conn->RollbackTransaction();
            std::cerr << "[SalesRepository::Update] " << ex.what() << std::endl;
            return false;
        }
    }

    bool SalesRepository::Delete(const std::string& code) const
    {
        if (!m_dbPool || code.empty()) return false;
        auto conn = m_dbPool->Acquire();
        try
        {
            conn->BeginTransaction();
            const std::string delLines = std::string("DELETE FROM ") + kSalesLineTable + " WHERE \"DocumentCode\" = ?";
            conn->RunPrepared(delLines, std::vector<omnisphere::types::SQLParam>{ code }, "SalesRepository::DeleteLines");

            const std::string delDoc = std::string("DELETE FROM ") + kSalesDocTable + " WHERE \"Code\" = ?";
            if (!conn->RunPrepared(delDoc, std::vector<omnisphere::types::SQLParam>{ code }, "SalesRepository::DeleteHeader"))
            {
                conn->RollbackTransaction();
                return false;
            }
            conn->CommitTransaction();
            return true;
        }
        catch (const std::exception& ex)
        {
            conn->RollbackTransaction();
            std::cerr << "[SalesRepository::Delete] " << ex.what() << std::endl;
            return false;
        }
    }

    omnisphere::types::DataTable SalesRepository::ReadAll(const std::vector<std::string>& fields) const
    {
        omnisphere::dtos::GetSalesDocument emptyFilter;
        return Search(emptyFilter, fields);
    }

    omnisphere::types::DataTable SalesRepository::Search(const omnisphere::dtos::GetSalesDocument& filter, const std::vector<std::string>& fields) const
    {
        auto conn = m_dbPool->Acquire();
        auto selectFields = omnisphere::types::FilterModelFields<omnisphere::models::SalesDocument>(fields);
        std::vector<omnisphere::types::Condition> conditions;
        std::vector<omnisphere::types::SQLParam> params;

        auto addCond = [&](const std::string& col, const omnisphere::types::SQLParam& val) {
            conditions.push_back({ conditions.empty() ? "" : "AND", col, "=", "?" });
            params.push_back(val);
        };

        if (filter.Entry)        addCond("\"Entry\"", *filter.Entry);
        if (filter.Code)         addCond("\"Code\"", *filter.Code);
        if (filter.DocType)      addCond("\"DocType\"", *filter.DocType);
        if (filter.Status)       addCond("\"Status\"", *filter.Status);
        if (filter.StoreCode)    addCond("\"StoreCode\"", *filter.StoreCode);
        if (filter.CustomerCode) addCond("\"CustomerCode\"", *filter.CustomerCode);
        if (filter.TableCode)    addCond("\"TableCode\"", *filter.TableCode);

        auto qp = omnisphere::types::BuildQueryParts(selectFields, conditions);
        std::string sql = "SELECT " + qp.SelectClause + " FROM " + kSalesDocTable;
        if (!qp.WhereClause.empty()) sql += " WHERE " + qp.WhereClause;
        sql += " ORDER BY \"Entry\" DESC";

        return conn->FetchPrepared(sql, params, "SalesRepository::Search");
    }

    omnisphere::types::DataTable SalesRepository::GetByEntry(int entry, const std::vector<std::string>& fields) const
    {
        omnisphere::dtos::GetSalesDocument filter;
        filter.Entry = entry;
        return Search(filter, fields);
    }

    omnisphere::types::DataTable SalesRepository::GetByCode(const std::string& code, const std::vector<std::string>& fields) const
    {
        omnisphere::dtos::GetSalesDocument filter;
        filter.Code = code;
        return Search(filter, fields);
    }

    omnisphere::types::DataTable SalesRepository::GetLinesByDocumentCode(const std::string& documentCode, const std::vector<std::string>& fields) const
    {
        auto conn = m_dbPool->Acquire();
        auto selectFields = omnisphere::types::FilterModelFields<omnisphere::models::SalesDocumentLine>(fields);
        std::vector<omnisphere::types::Condition> conditions = {
            {"", "\"DocumentCode\"", "=", "?"}
        };
        auto qp = omnisphere::types::BuildQueryParts(selectFields, conditions);
        std::string sql = "SELECT " + qp.SelectClause + " FROM " + kSalesLineTable +
                          " WHERE " + qp.WhereClause + " ORDER BY \"LineNum\" ASC";

        return conn->FetchPrepared(sql, std::vector<omnisphere::types::SQLParam>{ documentCode }, "SalesRepository::GetLines");
    }

    omnisphere::types::DataTableCursorPage SalesRepository::GetPage(std::optional<int> afterEntry, int limit, const std::vector<std::string>& fields) const
    {
        auto conn = m_dbPool->Acquire();
        auto selectFields = omnisphere::types::FilterModelFields<omnisphere::models::SalesDocument>(fields);
        std::vector<omnisphere::types::Condition> conditions;
        std::vector<omnisphere::types::SQLParam> params;

        if (afterEntry)
        {
            conditions.push_back({ "", "\"Entry\"", "<", "?" });
            params.push_back(*afterEntry);
        }

        auto qp = omnisphere::types::BuildQueryParts(selectFields, conditions);
        std::string sql = "SELECT " + qp.SelectClause + " FROM " + kSalesDocTable;
        if (!qp.WhereClause.empty()) sql += " WHERE " + qp.WhereClause;
        sql += " ORDER BY \"Entry\" DESC LIMIT ?";
        params.push_back(limit + 1);

        auto dt = conn->FetchPrepared(sql, params, "SalesRepository::GetPage");
        omnisphere::types::DataTableCursorPage page;
        page.hasNextPage = static_cast<int>(dt.RowsCount()) > limit;
        page.dataTable = std::move(dt);
        return page;
    }
} // namespace omnisphere::repositories

