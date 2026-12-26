#ifndef INVALID_CONNECTION_DETAILS_H
#define INVALID_CONNECTION_DETAILS_H

#include <stdexcept>
#include <string>

class InvalidConnectionDetails : public std::runtime_error
{
public:
    explicit InvalidConnectionDetails(const std::string &message) : std::runtime_error(message) {}
};

#endif
