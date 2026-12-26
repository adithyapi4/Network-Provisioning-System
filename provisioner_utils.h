#ifndef PROVISIONER_UTILS_H
#define PROVISIONER_UTILS_H

#include <string>
class Database;

struct AuthResult
{
    bool success{};
    bool is_admin{};
};

struct PendingRecord
{
    std::string crn;
    std::string upc;
};

struct RejectedRecord
{
    std::string crn;
    std::string reason;
    std::string upc;
};

struct ProvisionedRecord
{
    std::string crn;
    std::string iccid;
    std::string upc;
};

struct CustomerDetails
{
    std::string aadhaar;
    std::string pincode;
    std::string mobile_no;
};

bool add_user(Database &db, bool is_admin);
AuthResult authenticate(const Database &db, std::string &prov_id);
void provision_mobile(const std::string &crn, const std::string &prov_id, Database &db);
std::string generate_mobile_number(const CustomerDetails &cust_details, const Database &db);
void change_passwd(Database &db, const std::string &prov_id);
void display_passwd_criteria();
bool check_passwd_criteria(const std::string &passwd);

#endif
