#include "Store/DTOs/SearchStore.hpp"
#include <OmniData/DataTable.hpp>
#include <OmniData/DatabasePool.hpp>
#include <OmniData/SQLParams.hpp>
#include <OmniData/QueryBuilder.hpp>
#include "Store/Repositories/Store.hpp"

namespace omnisphere::repositories {
static const std::vector<std::string> storeSelectFields = {"Entry",
                                                           "Code",
                                                           "Name",
                                                           "GuestCustomer",
                                                           "Address",
                                                           "Address2",
                                                           "City",
                                                           "State",
                                                           "ZipCode",
                                                           "Country",
                                                           "TaxID",
                                                           "Currency",
                                                           "Phone1",
                                                           "Phone2",
                                                           "Email",
                                                           "WebSite",
                                                           "FacebookProfile",
                                                           "InstagramProfile",
                                                           "XProfile",
                                                           "LogoFile",
                                                           "ImagePath",
                                                           "ReportsPath",
                                                           "TicketsPath",
                                                           "IsActive",
                                                           "CreatedBy",
                                                           "CreateDate",
                                                           "LastUpdatedBy",
                                                           "UpdateDate"};

Store::Store(std::shared_ptr<omnisphere::data::DatabasePool> database)
    : Database(std::move(database)) {}

Store::~Store() = default;

bool Store::Create(const omnisphere::dtos::CreateStore &_store) const {
  auto db = Database->Acquire();
  try {
    db->BeginTransaction();

    auto insertData = omnisphere::types::BuildInsertQuery(
        "\"Stores\"", GetCurrentSequence(), _store);

    if (!db->RunPrepared(insertData.Query, insertData.Parameters,
                               "Store::Create"))
      throw std::runtime_error("Error creating store");

    if (!UpdateStoreSequence())
      throw std::runtime_error("[UpdateStoreSequence exception]");

    db->CommitTransaction();

    return true;
  } catch (const std::exception &e) {
    db->RollbackTransaction();
    throw std::runtime_error(std::string("[CreateStore Exception] ") +
                             e.what());
  }
}

bool Store::Update(const omnisphere::dtos::UpdateStore &_store) const {
  auto db = Database->Acquire();
  try {
    auto cols = omnisphere::types::ExtractUpdateColumns(_store);

    cols.push_back({"\"LastUpdatedBy\"",
                    omnisphere::types::MakeSQLParam(_store.LastUpdatedBy)});
    cols.push_back(
        {"\"UpdateDate\"", omnisphere::types::MakeSQLParam(_store.UpdateDate)});

    auto updateResult = omnisphere::types::BuildUpdateQuery(
        "\"Stores\"", cols, "\"Entry\"", omnisphere::types::MakeSQLParam(_store.Entry));

    if (!db->RunPrepared(updateResult.Query, updateResult.Parameters,
                               "Store::Update"))
      throw std::runtime_error("Error updating store");

    return true;
  } catch (const std::exception &e) {
    db->RollbackTransaction();
    throw std::runtime_error(std::string("[UpdateStore Exception] ") +
                             e.what());
  }
}

omnisphere::types::DataTable
Store::Read(const omnisphere::dtos::GetStore &filter,
            const std::vector<std::string> &fields) const {
  auto db = Database->Acquire();
  try {
    std::vector<std::string> selectFields =
        fields.empty() ? storeSelectFields : fields;
    for (auto &f : selectFields) {
      if (f == "Website") f = "WebSite";
    }
    std::vector<omnisphere::types::Condition> conditions;
    std::vector<omnisphere::types::SQLParam> params;

    if (filter.Entry.has_value()) {
      conditions = {{"", "\"Entry\"", "=", "?"}};
      params = {omnisphere::types::MakeSQLParam(filter.Entry.value())};
    } else if (filter.Code.has_value()) {
      conditions = {{"", "\"Code\"", "=", "?"}};
      params = {omnisphere::types::MakeSQLParam(filter.Code.value())};
    } else if (filter.Name.has_value()) {
      conditions = {{"", "\"Name\"", "=", "?"}};
      params = {omnisphere::types::MakeSQLParam(filter.Name.value())};
    }

    auto qp = omnisphere::types::BuildQueryParts(selectFields, conditions);
    std::string sQuery =
        "SELECT " + qp.SelectClause + " FROM \"Stores\" WHERE " + qp.WhereClause;

    return db->FetchPrepared(sQuery, params, "Store::Read");
  } catch (const std::exception &e) {
    throw std::runtime_error(std::string("[ReadStore Exception] ") + e.what());
  }
}

omnisphere::types::DataTable
Store::ReadAll(const std::vector<std::string> &fields) const {
  auto db = Database->Acquire();
  try {
    std::vector<std::string> selectFields =
        fields.empty() ? storeSelectFields : fields;
    for (auto &f : selectFields) {
      if (f == "Website") f = "WebSite";
    }
    auto qp = omnisphere::types::BuildQueryParts(selectFields, {});
    std::string sQuery =
        "SELECT " + qp.SelectClause + " FROM \"Stores\" WHERE \"IsActive\" = true";

    return db->FetchResults(sQuery, "Store::ReadAll");
  } catch (const std::exception &e) {
    throw std::runtime_error(std::string("[ReadAllStore Exception] ") +
                             e.what());
  }
}

omnisphere::types::DataTable
Store::Search(const std::vector<std::string> &fields,
              const omnisphere::dtos::SearchStore &filter) const {
  auto db = Database->Acquire();
  try {
    std::vector<omnisphere::types::Condition> conditions;
    std::vector<omnisphere::types::SQLParam> sqlParams;

    if (filter.Entry > 0) {
      conditions.push_back({"", "\"Entry\"", "=", "?"});
      sqlParams.push_back(omnisphere::types::MakeSQLParam(filter.Entry));
    }
    if (!filter.Code.empty()) {
      conditions.push_back({"", "\"Code\"", "=", "?"});
      sqlParams.push_back(omnisphere::types::MakeSQLParam(filter.Code));
    }
    if (!filter.Name.empty()) {
      conditions.push_back({"", "\"Name\"", "LIKE", "?"});
      sqlParams.push_back(
          omnisphere::types::MakeSQLParam("%" + filter.Name + "%"));
    }

    std::vector<std::string> selectFields =
        fields.empty() ? storeSelectFields : fields;
    for (auto &f : selectFields) {
      if (f == "Website") f = "WebSite";
    }
    auto qp = omnisphere::types::BuildQueryParts(selectFields, conditions);

    std::string sQuery = "SELECT " + qp.SelectClause + " FROM \"Stores\"";
    if (!qp.WhereClause.empty()) {
      sQuery += " WHERE " + qp.WhereClause;
    }

    return db->FetchPrepared(sQuery, sqlParams, "Store::Search");
  } catch (const std::exception &e) {
    throw std::runtime_error(std::string("[SearchStore Exception] ") +
                             e.what());
  }
}

int Store::GetCurrentSequence() const {
  auto db = Database->Acquire();
  try {
    const std::string query = "SELECT COALESCE(\"StoreSequence\", 0) + 1 "
                              "\"StoreSequence\" FROM \"Sequences\" WHERE \"Entry\" = 1";
    omnisphere::types::DataTable dataTable = db->FetchResults(query);

    return dataTable[0]["StoreSequence"];
  } catch (const std::exception &e) {
    throw std::runtime_error(std::string("[GetCurrentSequence Exception] ") +
                             e.what());
  }
}

bool Store::UpdateStoreSequence() const {
  auto db = Database->Acquire();
  try {
    const std::string query =
        "UPDATE \"Sequences\" SET \"StoreSequence\" = COALESCE(\"StoreSequence\", 0) + 1 WHERE \"Entry\" = 1";

    if (!db->RunStatement(query))
      throw std::runtime_error("[RunStatement exception]");

    return true;
  } catch (const std::exception &e) {
    throw std::runtime_error(std::string("[UpdateStoreSequence Exception] ") +
                             e.what());
  }
}
} // namespace omnisphere::repositories
