#include "Customer/Repositories/Customer.hpp"
#include "Customer/Models/Customer.hpp"
#include <OmniData/DataTable.hpp>
#include <OmniData/DatabasePool.hpp>
#include <OmniData/SQLParams.hpp>
#include <OmniData/QueryBuilder.hpp>

namespace omnisphere::repositories {
Customer::Customer(std::shared_ptr<omnisphere::data::DatabasePool> database)
    : Database(database) {}

Customer::~Customer() = default;

template <typename T>
void Customer::AddInsertParam(
    const std::string &field, const T &value,
    std::vector<std::string> &insertClauses,
    std::vector<omnisphere::types::SQLParam> &params) const {
  using U = std::decay_t<T>;

  if constexpr (omnisphere::types::is_optional<U>::value) {
    if (value.has_value()) {
      insertClauses.push_back(field);
      params.push_back(omnisphere::types::MakeSQLParam(value.value()));
    }
  } else {
    insertClauses.push_back(field);
    params.push_back(omnisphere::types::MakeSQLParam(value));
  }
}

template <typename T>
void Customer::AddSetParam(
    const std::string &field, const T &value,
    std::vector<std::string> &setClauses,
    std::vector<omnisphere::types::SQLParam> &params) const {
  using U = std::decay_t<T>;

  if constexpr (omnisphere::types::is_optional<U>::value) {
    if (value.has_value()) {
      setClauses.push_back(field + " = ?");
      params.push_back(omnisphere::types::MakeSQLParam(value.value()));
    }
  } else {
    setClauses.push_back(field + " = ?");
    params.push_back(omnisphere::types::MakeSQLParam(value));
  }
}

bool Customer::Create(const omnisphere::dtos::CreateCustomer &_customer) const {
  auto db = Database->Acquire();
  try {
    int entryId = GetCurrentSequence();

    db->BeginTransaction();

    std::vector<std::string> fields;
    std::vector<omnisphere::types::SQLParam> params;

    AddInsertParam("Entry", entryId, fields, params);
    AddInsertParam("Code", _customer.Code, fields, params);
    AddInsertParam("Name", _customer.Name, fields, params);
    AddInsertParam("FirstName", _customer.FirstName, fields, params);
    AddInsertParam("MiddleName", _customer.MiddleName, fields, params);
    AddInsertParam("LastName", _customer.LastName, fields, params);
    AddInsertParam("SecondLastName", _customer.SecondLastName, fields, params);
    AddInsertParam("TaxID", _customer.TaxID, fields, params);
    AddInsertParam("Email", _customer.Email, fields, params);
    AddInsertParam("Phone", _customer.Phone, fields, params);
    AddInsertParam("PaymentTerms", _customer.PaymentTerms, fields, params);
    AddInsertParam("MaxDiscount", _customer.MaxDiscount, fields, params);
    AddInsertParam("CreditLimit", _customer.CreditLimit, fields, params);
    AddInsertParam("IsActive", true, fields, params);
    AddInsertParam("CreatedBy", _customer.CreatedBy, fields, params);
    AddInsertParam("CreateDate", _customer.CreateDate, fields, params);

    std::string query = "INSERT INTO \"Customers\" (";
    std::string values = " VALUES (";

    for (size_t i = 0; i < fields.size(); ++i) {
      query += "\"" + fields[i] + "\"";
      values += "?";

      if (i < fields.size() - 1) {
        query += ", ";
        values += ", ";
      }
    }
    query += ")" + values + ")";

    if (!db->RunPrepared(query, params))
      throw std::runtime_error("[RunPrepared exception]");

    if (!UpdateCustomerSequence())
      throw std::runtime_error("[UpdateCustomerSequence exception]");

    db->CommitTransaction();

    return true;
  } catch (const std::exception &e) {
    db->RollbackTransaction();
    throw std::runtime_error(std::string("[CreateCustomer Exception] ") +
                             e.what());
  }
}

bool Customer::Update(const omnisphere::dtos::UpdateCustomer &_customer) const {
  auto db = Database->Acquire();
  try {
    std::string sQuery = "UPDATE \"Customers\" SET ";
    std::vector<omnisphere::types::SQLParam> params;
    std::vector<std::string> setClauses;

    AddSetParam("\"Code\"", _customer.Code, setClauses, params);
    AddSetParam("\"Name\"", _customer.Name, setClauses, params);
    AddSetParam("\"FirstName\"", _customer.FirstName, setClauses, params);
    AddSetParam("\"MiddleName\"", _customer.MiddleName, setClauses, params);
    AddSetParam("\"LastName\"", _customer.LastName, setClauses, params);
    AddSetParam("\"SecondLastName\"", _customer.SecondLastName, setClauses, params);
    AddSetParam("\"TaxID\"", _customer.TaxID, setClauses, params);
    AddSetParam("\"Email\"", _customer.Email, setClauses, params);
    AddSetParam("\"Phone\"", _customer.Phone, setClauses, params);
    AddSetParam("\"PaymentTerms\"", _customer.PaymentTerms, setClauses, params);
    AddSetParam("\"MaxDiscount\"", _customer.MaxDiscount, setClauses, params);
    AddSetParam("\"CreditLimit\"", _customer.CreditLimit, setClauses, params);
    AddSetParam("\"IsActive\"", _customer.IsActive, setClauses, params);
    AddSetParam("\"LastUpdatedBy\"", _customer.LastUpdatedBy, setClauses, params);
    AddSetParam("\"UpdateDate\"", _customer.UpdateDate, setClauses, params);

    if (setClauses.empty())
      return true;

    for (size_t i = 0; i < setClauses.size(); ++i) {
      sQuery += setClauses[i];

      if (i < setClauses.size() - 1)
        sQuery += ", ";
    }

    sQuery += " WHERE \"Entry\" = ?";
    params.push_back(omnisphere::types::MakeSQLParam(_customer.Entry));

    if (!db->RunPrepared(sQuery, params))
      throw std::runtime_error("[RunPrepared exception]");

    db->CommitTransaction();

    return true;
  } catch (const std::exception &e) {
    db->RollbackTransaction();
    throw std::runtime_error(std::string("[UpdateCustomer Exception] ") +
                             e.what());
  }
}

omnisphere::types::DataTable Customer::Read(int entry, const std::vector<std::string>& fields) const {
  auto db = Database->Acquire();
  try {
    auto selectFields = omnisphere::types::FilterModelFields<omnisphere::models::Customer>(fields);
    std::vector<omnisphere::types::Condition> conditions = {{"", "\"Entry\"", "=", "?"}};
    auto qp = omnisphere::types::BuildQueryParts(selectFields, conditions);
    std::string sQuery = "SELECT " + qp.SelectClause + " FROM \"Customers\" WHERE " + qp.WhereClause;
    std::vector<omnisphere::types::SQLParam> params;
    params.push_back(omnisphere::types::MakeSQLParam(entry));

    return db->FetchPrepared(sQuery, params);
  } catch (const std::exception &e) {
    throw std::runtime_error(std::string("[ReadCustomer Exception] ") +
                             e.what());
  }
}

omnisphere::types::DataTable Customer::ReadAll(const std::vector<std::string>& fields) const {
  auto db = Database->Acquire();
  try {
    auto selectFields = omnisphere::types::FilterModelFields<omnisphere::models::Customer>(fields);
    std::vector<omnisphere::types::Condition> conditions = {{"", "\"IsActive\"", "=", "true"}};
    auto qp = omnisphere::types::BuildQueryParts(selectFields, conditions);
    std::string query = "SELECT " + qp.SelectClause + " FROM \"Customers\" WHERE " + qp.WhereClause;

    return db->FetchResults(query);
  } catch (const std::exception &e) {
    throw std::runtime_error(std::string("[ReadAllCustomer Exception] ") +
                             e.what());
  }
}

int Customer::GetCurrentSequence() const {
  auto db = Database->Acquire();
  const std::string query = "SELECT COALESCE(\"CustomerSequence\", 0) + 1 "
                            "\"CustomerSequence\" FROM \"Sequences\" WHERE \"Entry\" = 1";
  omnisphere::types::DataTable dataTable = db->FetchResults(query);

  if (dataTable.IsEmpty())
    throw std::runtime_error("[GetCurrentSequence] No sequence found");

  return dataTable[0]["CustomerSequence"];
}

bool Customer::UpdateCustomerSequence() const {
  auto db = Database->Acquire();
  const std::string query = "UPDATE \"Sequences\" SET \"CustomerSequence\" = "
                            "COALESCE(\"CustomerSequence\", 0) + 1 WHERE \"Entry\" = 1";

  if (!db->RunStatement(query))
    throw std::runtime_error("[RunStatement exception]");

  return true;
}
} // namespace omnisphere::repositories
