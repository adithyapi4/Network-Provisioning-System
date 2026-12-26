#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>

class Mobile;
struct AuthResult;
struct PendingRecord;
struct RejectedRecord;
struct ProvisionedRecord;
struct CustomerDetails;
struct sqlite3;
struct sqlite3_stmt;

class Database
{
private:
    sqlite3 *db;
    static std::string read_blob_column(sqlite3_stmt *stmt, int col);

public:
    Database(const char *file);
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;
    bool insert_mobile_connection(Mobile *&m);
    bool update_reason(const std::string &crn, const std::string &reason);
    bool get_connection_details(const std::string &crn, std::string &status, std::string &reason, std::string &mobile_no) const;
    void display_stats() const;
    bool provisioners_table_empty() const;
    bool crn_exists(const std::string &crn) const;
    bool username_exists(const std::string &prov_id) const;
    bool mobile_no_exists(const std::string &mobile_no) const;
    bool insert_provisioner(const std::string &prov_id, const std::string &passwd_hash, bool is_admin);
    bool provision_mobile_connection(const std::string &iccid, const std::string &mobile_no, const std::string &crn, const std::string &prov_id);
    bool reject_mobile_connection(const std::string &crn, const std::string &reason);
    bool update_provisioner_password(const std::string &prov_id, const std::string &new_passwd_hash);
    AuthResult authenticate_provisioner(const std::string &prov_id, const std::string &passwd_hash) const;
    std::vector<PendingRecord> get_pending_requests() const;
    std::vector<RejectedRecord> get_rejected_requests() const;
    std::vector<ProvisionedRecord> get_provisioned_requests() const;
    CustomerDetails load_customer_details(const std::string &crn) const;
    ~Database();
};

#endif
