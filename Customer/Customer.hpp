#pragma once

#include <memory>
#include <vector>

#include <OmniData/DatabasePool.hpp>

#include "Customer/DTOs/CreateCustomer.hpp"
#include "Customer/DTOs/UpdateCustomer.hpp"
#include "Customer/Models/Customer.hpp"

namespace omnisphere::services {
class Customer {
public:
  explicit Customer(std::shared_ptr<omnisphere::data::DatabasePool> database);
  ~Customer();

  std::optional<omnisphere::models::Customer> Get(int entry, const std::vector<std::string>& fields = {}) const;
  std::vector<omnisphere::models::Customer> GetAll(const std::vector<std::string>& fields = {}) const;
  bool Add(const omnisphere::dtos::CreateCustomer &_customer) const;
  bool Modify(const omnisphere::dtos::UpdateCustomer &_customer) const;

private:
  struct Impl;
  std::unique_ptr<Impl> pimpl;
};

} // namespace omnisphere::services
