#ifndef DATABASE_ERROR_H
#define DATABASE_ERROR_H
#include <stdexcept>
#include <string>

class DatabaseError : public std::runtime_error
{
public:
    explicit DatabaseError(const std::string &message) : std::runtime_error("Database Error: " + message) {}
};

#endif
