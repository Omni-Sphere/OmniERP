#pragma once

#include <memory>
#include <stdexcept>
#include <string>

#include <OmniCore/Base/BaseService.hpp>
#include <OmniData/DatabasePool.hpp>

#include "Customer/DTOs/CreateCustomer.hpp"
#include "Customer/DTOs/GetCustomer.hpp"
#include "Customer/DTOs/UpdateCustomer.hpp"
#include "Customer/Models/Customer.hpp"
#include "Customer/Repositories/Customer.hpp"

namespace omnisphere::services
{
    /**
     * @brief Servicio estandarizado de Clientes / Socios de Negocio (ERP) basado en BaseService.
     */
    class CustomerService
        : public BaseService<
              omnisphere::repositories::Customer,
              omnisphere::models::Customer,
              omnisphere::dtos::CreateCustomer,
              omnisphere::dtos::UpdateCustomer,
              omnisphere::dtos::GetCustomer>
    {
    public:
        using Base = BaseService<
            omnisphere::repositories::Customer,
            omnisphere::models::Customer,
            omnisphere::dtos::CreateCustomer,
            omnisphere::dtos::UpdateCustomer,
            omnisphere::dtos::GetCustomer>;

        explicit CustomerService(
            std::shared_ptr<omnisphere::repositories::Customer> repo,
            std::shared_ptr<omnisphere::services::Authorization> authService = nullptr
        )
            : Base(std::move(repo), std::move(authService), "ERP.CUSTOMER")
        {
        }

    protected:
        void OnBeforeCreate(
            const omnisphere::models::SecurityContext& ctx,
            const omnisphere::dtos::CreateCustomer& /*input*/
        ) const override
        {
            if (!ctx.isAuthenticated())
            {
                throw std::runtime_error("401 Unauthorized: User authentication required to create a customer.");
            }
        }
    };
} // namespace omnisphere::services
