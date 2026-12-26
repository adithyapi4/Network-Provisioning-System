#ifndef INVALID_CUSTOMER_DETAILS_H
#define INVALID_CUSTOMER_DETAILS_H

#include <stdexcept>
#include <string>

class InvalidCustomerDetails : public std::runtime_error
{
public:
    explicit InvalidCustomerDetails(const std::string &message) : std::runtime_error(message) {}
};

#endif
