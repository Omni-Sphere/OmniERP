#pragma once

#include <boost/describe.hpp>
#include <optional>
#include <string>

namespace omnisphere::dtos
{
    struct GetCustomer
    {
        std::optional<int> Entry;
        std::optional<std::string> Code;
        std::optional<std::string> Name;
        std::optional<std::string> TaxID;
    };

    BOOST_DESCRIBE_STRUCT(GetCustomer, (), (Entry, Code, Name, TaxID))
} // namespace omnisphere::dtos
