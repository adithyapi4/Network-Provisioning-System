#ifndef MOBILE_H
#define MOBILE_H

#include <string>
#include <string_view>
#include "Customer.h"

class Mobile : public Customer
{
private:
    std::string _type;
    std::string _connection_type;
    std::string _mobile_no{};
    std::string _status;
    std::string _iccid;
    std::string _upc;
    std::string _reason{};
    std::string _crn;

    void verify_no();
    void verify_upc();

public:
    Mobile(const Customer &customer_info, const std::string_view c_type);
    Mobile(const Customer &customer_info, const std::string_view c_type, const std::string &m_no);
    void generate_crn();
    const std::string& get_name() const { return _name; }
    const std::string& get_pincode() const { return _pincode; }
    const std::string& get_aadhaar() const { return _aadhaar_no; }
    const std::string& get_email() const { return _email; }
    const std::string& get_mobile_no() const { return _mobile_no; }
    const std::string& get_type() const { return _type; }
    const std::string& get_status() const { return _status; }
    const std::string& get_conn_type() const { return _connection_type; }
    const std::string& get_reason() const { return _reason; }
    const std::string& get_upc() const { return _upc; }
    const std::string& get_crn() const override { return _crn; }
};

#endif
