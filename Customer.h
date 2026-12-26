#ifndef CUSTOMER_H
#define CUSTOMER_H

#include <string>
#include <stdexcept>

class Customer
{
protected:
    std::string _name;
    std::string _pincode;
    std::string _aadhaar_no;
    std::string _email;

public:
    Customer(const std::string &name, const std::string &pincode, const std::string &aadhaar_no, const std::string &email);
    virtual const std::string &get_crn() const { throw std::logic_error("get_crn() called on a Customer"); }
    virtual ~Customer() = default;

private:
    void verify_email();
};

#endif
