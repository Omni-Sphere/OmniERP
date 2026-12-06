#include "ItemGroup/Repositories/ItemGroup.hpp"
#include <OmniData/DataTable.hpp>
#include <OmniData/DatabasePool.hpp>
#include <OmniData/QueryBuilder.hpp>

namespace omnisphere::repositories {
static const std::vector<std::string> groupSelectFields = {
    "Entry",      "Code",          "Name",      "CreatedBy",
    "CreateDate", "LastUpdatedBy", "UpdateDate"};

ItemGroup::ItemGroup(std::shared_ptr<omnisphere::data::DatabasePool> Database)
    : database(std::move(Database)) {}

int ItemGroup::GetCurrentSequence() const {
  auto db = database->Acquire();
  try {
    const std::string sQuery =
        "SELECT COALESCE(\"ItemGroupSequence\", 0) + 1 \"ItemGroupsSequence\" FROM "
        "\"Sequences\" WHERE \"Entry\" = 1";

    omnisphere::types::DataTable data =
        db->FetchResults(sQuery, "ItemGroup::GetCurrentSequence");

    if (data.RowsCount() == 1)
      return data[0]["ItemGroupsSequence"];
    else
      return 0;
  } catch (const std::exception &e) {
    throw std::runtime_error(std::string("[GetCurrentSequence Exception] ") +
                             " " + e.what());
  }
}

bool ItemGroup::UpdateItemGroupsSequence() const {
  auto db = database->Acquire();
  try {
    const std::string sQuery = "UPDATE \"Sequences\" SET \"ItemGroupSequence\" = "
                               "COALESCE(\"ItemGroupSequence\", 0) + 1 WHERE \"Entry\" = 1";

    if (!db->RunStatement(sQuery, "ItemGroup::UpdateItemGroupsSequence"))
      return false;

    return true;
  } catch (const std::exception &e) {
    throw std::runtime_error(std::string("[ItemGroupsSequence Exception] ") +
                             " " + e.what());
  }
}

bool ItemGroup::Create(
    const omnisphere::dtos::CreateItemGroup &createItemGroup) const {
  auto db = database->Acquire();
  try {
    static const std::vector<std::string> insertColumns = {
        "Entry", "Code", "Name", "CreatedBy", "CreateDate"};
    const std::string sQuery =
        omnisphere::types::BuildInsertQuery("\"ItemGroups\"", insertColumns);

    std::vector<omnisphere::types::SQLParam> params = {
        omnisphere::types::MakeSQLParam(GetCurrentSequence()),
        omnisphere::types::MakeSQLParam(createItemGroup.Code),
        omnisphere::types::MakeSQLParam(createItemGroup.Name),
        omnisphere::types::MakeSQLParam(createItemGroup.CreatedBy),
        omnisphere::types::MakeSQLParam(createItemGroup.CreateDate)};

    if (!db->RunPrepared(sQuery, params, "ItemGroup::Create"))
      throw std::runtime_error("[RunPrepared exception]");

    if (!UpdateItemGroupsSequence())
      throw std::runtime_error("Error updating item group sequence");

    db->CommitTransaction();

    return true;
  } catch (const std::exception &e) {
    db->RollbackTransaction();
    throw(std::runtime_error(std::string("[CreateItemGroup Exception]") +
                             e.what()));
  }
}

bool ItemGroup::Update(
    const omnisphere::dtos::UpdateItemGroup &updateItemGroup) const {
  auto db = database->Acquire();
  try {
    std::vector<std::string> setColumns;
    std::vector<omnisphere::types::SQLParam> parameters;

    if (updateItemGroup.Name.has_value()) {
      setColumns.push_back("Name");
      parameters.push_back(
          omnisphere::types::MakeSQLParam(updateItemGroup.Name.value()));
    }

    setColumns.push_back("LastUpdatedBy");
    parameters.push_back(
        omnisphere::types::MakeSQLParam(updateItemGroup.LastUpdatedBy));

    setColumns.push_back("UpdateDate");
    parameters.push_back(
        omnisphere::types::MakeSQLParam(updateItemGroup.UpdateDate));

    const std::string sQuery =
        omnisphere::types::BuildUpdateQuery("\"ItemGroups\"", setColumns, "\"Code\" = ?");
    parameters.push_back(omnisphere::types::MakeSQLParam(updateItemGroup.Code));

    if (!db->RunPrepared(sQuery, parameters, "ItemGroup::Update"))
      throw std::runtime_error("[RunPrepared exception]");

    db->CommitTransaction();

    return true;
  } catch (const std::exception &e) {
    db->RollbackTransaction();
    throw(std::runtime_error(std::string("[UpdateItemGroup Exception]") +
                             e.what()));
  }
}

omnisphere::types::DataTable
ItemGroup::ReadAll(const std::vector<std::string> &fields) const {
  auto db = database->Acquire();
  try {
    const std::vector<std::string> &selectFields =
        fields.empty() ? groupSelectFields : fields;
    auto qp = omnisphere::types::BuildQueryParts(selectFields, {});
    const std::string sQuery = "SELECT " + qp.SelectClause + " FROM \"ItemGroups\"";

    return db->FetchResults(sQuery, "ItemGroup::ReadAll");
  } catch (const std::exception &e) {
    throw std::runtime_error(std::string("[ReadAllItemGroups Exception] ") +
                             e.what());
  }
}

omnisphere::types::DataTable
ItemGroup::Search(const std::vector<std::string> &fields,
                  const omnisphere::dtos::GetItemGroup &itemGroup) const {
  auto db = database->Acquire();
  try {
    std::vector<omnisphere::types::Condition> conditions;
    std::vector<omnisphere::types::SQLParam> parameters;

    if (itemGroup.Entry.has_value()) {
      conditions.push_back({"", "\"Entry\"", "=", "?"});
      parameters.push_back(
          omnisphere::types::MakeSQLParam(itemGroup.Entry.value()));
    } else if (itemGroup.Code.has_value()) {
      conditions.push_back({"", "\"Code\"", "=", "?"});
      parameters.push_back(
          omnisphere::types::MakeSQLParam(itemGroup.Code.value()));
    } else if (itemGroup.Name.has_value()) {
      conditions.push_back({"", "\"Name\"", "LIKE", "?"});
      parameters.push_back(
          omnisphere::types::MakeSQLParam("%" + itemGroup.Name.value() + "%"));
    } else {
      throw std::runtime_error(
          "At least one filter must be provided to read ItemGroup");
    }

    const std::vector<std::string> &selectFields =
        fields.empty() ? groupSelectFields : fields;
    auto qp = omnisphere::types::BuildQueryParts(selectFields, conditions);
    const std::string sQuery =
        "SELECT " + qp.SelectClause + " FROM \"ItemGroups\" WHERE " + qp.WhereClause;

    return db->FetchPrepared(sQuery, parameters, "ItemGroup::Read");
  } catch (const std::exception &e) {
    throw std::runtime_error(std::string("[ReadItemGroup Exception] ") +
                             e.what());
  }
}
} // namespace omnisphere::repositories