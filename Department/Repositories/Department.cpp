#include "Department.hpp"
#include "Department/Models/Department.hpp"
#include <OmniData/DataTable.hpp>
#include <OmniData/DatabasePool.hpp>
#include <OmniData/SQLParams.hpp>
#include <OmniData/QueryBuilder.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace omnisphere::repositories {
DepartmentRepository::DepartmentRepository(
    std::shared_ptr<omnisphere::data::DatabasePool> Database)
    : database(Database) {}

DepartmentRepository::~DepartmentRepository() = default;

bool DepartmentRepository::Create(
    const omnisphere::dtos::CreateDepartment &department) const {
  auto db = database->Acquire();
  try {
    const std::string query =
        "INSERT INTO \"Departments\" (\"Entry\", \"Code\", \"Name\", \"CreatedBy\", \"CreateDate\", "
        "\"IsActive\") VALUES (?, ?, ?, ?, CURRENT_TIMESTAMP, true)";

    std::vector<omnisphere::types::SQLParam> parameters = {
        omnisphere::types::MakeSQLParam(GetCurrentSequence()),
        omnisphere::types::MakeSQLParam(department.Code),
        omnisphere::types::MakeSQLParam(department.Name),
        omnisphere::types::MakeSQLParam(department.CreatedBy)};

    if (!db->RunPrepared(query, parameters,
                               "DepartmentRepository::Create"))
      throw std::runtime_error("[RunPrepared exception]");

    if (!UpdateSequence())
      throw std::runtime_error("[UpdateSequence exception]");

    db->CommitTransaction();

    return true;
  } catch (const std::exception &e) {
    db->RollbackTransaction();
    throw(std::runtime_error(std::string("[CreateDepartment Exception] ") +
                             e.what()));
  }
}

bool DepartmentRepository::Update(
    const omnisphere::dtos::UpdateDepartment &department) const {
  auto db = database->Acquire();
  try {
    std::string query = "UPDATE \"Departments\" SET \"UpdateDate\" = CURRENT_TIMESTAMP";
    std::vector<omnisphere::types::SQLParam> parameters;

    if (department.Code.has_value()) {
      query += ", \"Code\" = ?";
      parameters.push_back(
          omnisphere::types::MakeSQLParam(department.Code.value()));
    }

    if (department.Name.has_value()) {
      query += ", \"Name\" = ?";
      parameters.push_back(
          omnisphere::types::MakeSQLParam(department.Name.value()));
    }

    if (department.IsActive.has_value()) {
      query += ", \"IsActive\" = ?";
      parameters.push_back(omnisphere::types::MakeSQLParam(
          department.IsActive.value()));
    }

    query += ", \"LastUpdatedBy\" = ? WHERE \"Entry\" = ?";
    parameters.push_back(omnisphere::types::MakeSQLParam(department.UpdatedBy));
    parameters.push_back(omnisphere::types::MakeSQLParam(department.Entry));

    if (!db->RunPrepared(query, parameters,
                               "DepartmentRepository::Update"))
      throw std::runtime_error("[RunPrepared exception]");

    db->CommitTransaction();

    return true;
  } catch (const std::exception &e) {
    db->RollbackTransaction();
    throw(std::runtime_error(std::string("[UpdateDepartment Exception] ") +
                             e.what()));
  }
}

omnisphere::types::DataTable DepartmentRepository::ReadAll(const std::vector<std::string>& fields) const {
  auto db = database->Acquire();
  try {
    auto selectFields = omnisphere::types::FilterModelFields<omnisphere::models::Department>(fields);
    std::vector<omnisphere::types::Condition> conditions = {{"", "\"IsActive\"", "=", "true"}};
    auto qp = omnisphere::types::BuildQueryParts(selectFields, conditions);
    std::string query = "SELECT " + qp.SelectClause + " FROM \"Departments\" WHERE " + qp.WhereClause;

    return db->FetchResults(query, "DepartmentRepository::ReadAll");
  } catch (const std::exception &e) {
    throw(std::runtime_error(std::string("[ReadAllDepartment Exception] ") +
                             e.what()));
  }
}

omnisphere::types::DataTable DepartmentRepository::Read(
    const omnisphere::dtos::GetDepartment &getDepartment,
    const std::vector<std::string>& fields) const {
  auto db = database->Acquire();
  try {
    auto selectFields = omnisphere::types::FilterModelFields<omnisphere::models::Department>(fields);
    std::vector<omnisphere::types::Condition> conditions;
    std::vector<omnisphere::types::SQLParam> parameters;

    if (getDepartment.Entry.has_value()) {
      conditions.push_back({conditions.empty() ? "" : "AND", "\"Entry\"", "=", "?"});
      parameters.push_back(
          omnisphere::types::MakeSQLParam(getDepartment.Entry.value()));
    }

    if (getDepartment.Code.has_value()) {
      conditions.push_back({conditions.empty() ? "" : "AND", "\"Code\"", "=", "?"});
      parameters.push_back(
          omnisphere::types::MakeSQLParam(getDepartment.Code.value()));
    }

    if (getDepartment.Name.has_value()) {
      conditions.push_back({conditions.empty() ? "" : "AND", "\"Name\"", "=", "?"});
      parameters.push_back(
          omnisphere::types::MakeSQLParam(getDepartment.Name.value()));
    }

    auto qp = omnisphere::types::BuildQueryParts(selectFields, conditions);
    std::string query = "SELECT " + qp.SelectClause + " FROM \"Departments\"" +
                        (qp.WhereClause.empty() ? "" : " WHERE " + qp.WhereClause);

    return db->FetchPrepared(query, parameters,
                                   "DepartmentRepository::Read");
  } catch (const std::exception &e) {
    throw(std::runtime_error(std::string("[ReadDepartment Exception] ") +
                             e.what()));
  }
}

bool DepartmentRepository::Delete(int entry) const {
  auto db = database->Acquire();
  try {
    const std::string query =
        "UPDATE \"Departments\" SET \"IsActive\" = false WHERE \"Entry\" = ?";
    std::vector<omnisphere::types::SQLParam> parameters = {
        omnisphere::types::MakeSQLParam(entry)};

    if (!db->RunPrepared(query, parameters,
                               "DepartmentRepository::Delete"))
      throw std::runtime_error("[RunPrepared exception]");

    db->CommitTransaction();

    return true;
  } catch (const std::exception &e) {
    db->RollbackTransaction();
    throw(std::runtime_error(std::string("[DeleteDepartment Exception] ") +
                             e.what()));
  }
}

int DepartmentRepository::GetCurrentSequence() const {
  auto db = database->Acquire();
  try {
    const std::string query = "SELECT COALESCE(\"DeparmentSequence\", 0) + 1 "
                              "\"DeptSequence\" FROM \"Sequences\" WHERE \"Entry\" = 1";
    omnisphere::types::DataTable dataTable = db->FetchResults(
        query, "DepartmentRepository::GetCurrentSequence");

    return dataTable[0]["DeptSequence"];
  } catch (const std::exception &e) {
    throw(std::runtime_error(std::string("[GetCurrentSequence Exception] ") +
                             e.what()));
  }
}

bool DepartmentRepository::UpdateSequence() const {
  auto db = database->Acquire();
  try {
    const std::string query = "UPDATE \"Sequences\" SET \"DeparmentSequence\" = "
                              "COALESCE(\"DeparmentSequence\", 0) + 1 WHERE \"Entry\" = 1";

    if (!db->RunStatement(query, "DepartmentRepository::UpdateSequence"))
      throw std::runtime_error("[RunStatement exception]");

    return true;
  } catch (const std::exception &e) {
    throw(std::runtime_error(std::string("[UpdateSequence Exception] ") +
                             e.what()));
  }
}
} // namespace omnisphere::repositories
