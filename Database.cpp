#include "Database.h"
#include "provisioner_utils.h"

#include <sqlite3.h>
#include <iostream>
#include <vector>
#include <string>
#include "Mobile.h"
#include "common.h"
#include "DatabaseError.h"

Database::Database(const char *file)
{
    if (sqlite3_open(file, &db) != SQLITE_OK)
    {
        std::cout << sqlite3_errmsg(db) << std::endl;
        sqlite3_close(db);
        throw DatabaseError("Unable to open database!");
    }

    sqlite3_busy_timeout(db, 7000);
    sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);
    sqlite3_exec(db, "PRAGMA journal_mode=WAL;", nullptr, nullptr, nullptr);

    const char *schema_sql =
        "CREATE TABLE IF NOT EXISTS mobile_connections ("
        "    crn TEXT PRIMARY KEY,"
        "    name BLOB NOT NULL,"
        "    pincode BLOB NOT NULL,"
        "    aadhaar_no BLOB NOT NULL,"
        "    email BLOB NOT NULL,"
        "    type TEXT NOT NULL,"
        "    connection_type TEXT NOT NULL,"
        "    mobile_no BLOB UNIQUE,"
        "    status TEXT NOT NULL,"
        "    iccid TEXT UNIQUE,"
        "    reason TEXT,"
        "    upc TEXT,"
        "    prov_id TEXT"
        ");"
        "CREATE TABLE IF NOT EXISTS provisioners ("
        "    prov_id TEXT PRIMARY KEY,"
        "    passwd_hash TEXT NOT NULL,"
        "    is_admin INTEGER NOT NULL DEFAULT 0"
        ");";

    char *err_msg{};

    if (sqlite3_exec(db, schema_sql, nullptr, nullptr, &err_msg) != SQLITE_OK)
    {
        std::cout << err_msg << std::endl;
        sqlite3_free(err_msg);
        throw DatabaseError("Schema creation failed!");
    }
}

bool Database::insert_mobile_connection(Mobile *&m)
{
    const char *sql =
        "INSERT INTO mobile_connections (crn, name, pincode, aadhaar_no, email, "
        "type, connection_type, mobile_no, status, reason, upc) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";

    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

    std::string name_enc = xor_encrypt(m->get_name());
    std::string pincode_enc = xor_encrypt(m->get_pincode());
    std::string aadhaar_enc = xor_encrypt(m->get_aadhaar());
    std::string email_enc = xor_encrypt(m->get_email());

    sqlite3_bind_blob(stmt, 2, name_enc.data(), name_enc.size(), SQLITE_TRANSIENT);
    sqlite3_bind_blob(stmt, 3, pincode_enc.data(), pincode_enc.size(), SQLITE_TRANSIENT);
    sqlite3_bind_blob(stmt, 4, aadhaar_enc.data(), aadhaar_enc.size(), SQLITE_TRANSIENT);
    sqlite3_bind_blob(stmt, 5, email_enc.data(), email_enc.size(), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, m->get_type().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 7, m->get_conn_type().c_str(), -1, SQLITE_TRANSIENT);
    if (m->get_mobile_no().empty() || m->get_mobile_no() == "")
    {
        sqlite3_bind_null(stmt, 8);
    }
    else
    {
        std::string number_enc = xor_encrypt(m->get_mobile_no());
        sqlite3_bind_blob(stmt, 8, number_enc.data(), number_enc.size(), SQLITE_TRANSIENT);
    }
    sqlite3_bind_text(stmt, 9, m->get_status().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 10, m->get_reason().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 11, m->get_upc().c_str(), -1, SQLITE_TRANSIENT);

    const int max_attempts = 5;
    for (int attempt = 0; attempt < max_attempts; attempt++)
    {
        m->generate_crn();

        sqlite3_bind_text(stmt, 1, m->get_crn().c_str(), -1, SQLITE_TRANSIENT);

        int rc = sqlite3_step(stmt);

        if (rc == SQLITE_DONE)
        {
            sqlite3_finalize(stmt);
            return true;
        }
        if (sqlite3_extended_errcode(db) != SQLITE_CONSTRAINT_PRIMARYKEY)
        {
            sqlite3_finalize(stmt);
            return false;
        }
        if (sqlite3_reset(stmt) != SQLITE_OK)
        {
            sqlite3_finalize(stmt);
            return false;
        }
    }

    sqlite3_finalize(stmt);
    return false;
}

bool Database::crn_exists(const std::string &crn) const
{
    const char *sql = "SELECT 1 FROM mobile_connections WHERE crn = ? LIMIT 1;";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, crn.c_str(), -1, SQLITE_TRANSIENT);

    bool found = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return found;
}

bool Database::update_reason(const std::string &crn, const std::string &reason)
{
    const char *sql = "UPDATE mobile_connections SET reason = ? WHERE crn = ?;";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, reason.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, crn.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE) && (sqlite3_changes(db) > 0);
    sqlite3_finalize(stmt);
    return ok;
}

bool Database::get_connection_details(const std::string &crn, std::string &status,
                                      std::string &reason, std::string &mobile_no) const
{
    const char *sql = "SELECT status, reason, mobile_no FROM mobile_connections WHERE crn = ?;";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, crn.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        status = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));

        const unsigned char *reason_text = sqlite3_column_text(stmt, 1);
        reason = reason_text ? reinterpret_cast<const char *>(reason_text) : "";

        mobile_no = xor_decrypt(read_blob_column(stmt, 2));

        sqlite3_finalize(stmt);
        return true;
    }

    sqlite3_finalize(stmt);
    return false;
}

void Database::display_stats() const
{
    int pending = 0;
    int rejected = 0;
    int provisioned = 0;
    int total = 0;

    const char *sql = "SELECT status, COUNT(*) FROM mobile_connections GROUP BY status;";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        std::string status = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        int count = sqlite3_column_int(stmt, 1);

        if (status == "Pending")
        {
            pending = count;
        }
        else if (status == "Rejected")
        {
            rejected = count;
        }
        else if (status == "Provisioned")
        {
            provisioned = count;
        }

        total += count;
    }

    sqlite3_finalize(stmt);

    std::cout << "Total number of connection requests: " << total;
    std::cout << "\nNumber of pending connection requests: " << pending;
    std::cout << "\nNumber of provisioned connection requests: " << provisioned;
    std::cout << "\nNumber of rejected connection requests: " << rejected << std::endl;
}

bool Database::provisioners_table_empty() const
{
    const char *sql = "SELECT COUNT(*) FROM provisioners;";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

    bool empty = true;
    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        empty = (sqlite3_column_int(stmt, 0) == 0);
    }

    sqlite3_finalize(stmt);
    return empty;
}

bool Database::username_exists(const std::string &prov_id) const
{
    const char *sql = "SELECT 1 FROM provisioners WHERE prov_id = ? LIMIT 1;";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, prov_id.c_str(), -1, SQLITE_TRANSIENT);

    bool found = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return found;
}

bool Database::insert_provisioner(const std::string &prov_id, const std::string &passwd_hash, bool is_admin)
{
    const char *sql = "INSERT INTO provisioners (prov_id, passwd_hash, is_admin) VALUES (?, ?, ?);";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

    sqlite3_bind_text(stmt, 1, prov_id.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, passwd_hash.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 3, is_admin ? 1 : 0);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc == SQLITE_DONE)
    {
        return true;
    }

    return false;
}

AuthResult Database::authenticate_provisioner(const std::string &prov_id, const std::string &passwd_hash) const
{
    const char *sql = "SELECT passwd_hash, is_admin FROM provisioners WHERE prov_id = ?;";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, prov_id.c_str(), -1, SQLITE_TRANSIENT);

    AuthResult result{};

    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        std::string stored_hash = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        bool is_admin = (sqlite3_column_int(stmt, 1) == 1);

        if (passwd_hash == stored_hash)
        {
            result.success = true;
            result.is_admin = is_admin;
        }
    }

    sqlite3_finalize(stmt);
    return result;
}

std::vector<PendingRecord> Database::get_pending_requests() const
{
    const char *sql = "SELECT crn, type, upc FROM mobile_connections "
                      "WHERE status = 'Pending' AND (reason IS NULL OR reason = '');";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

    std::vector<PendingRecord> results;
    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        const std::string crn = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        const std::string type = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));

        const std::string upc = (type == "PI") ? reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2)) : "";

        results.push_back({crn, upc});
    }
    sqlite3_finalize(stmt);
    return results;
}

std::vector<RejectedRecord> Database::get_rejected_requests() const
{
    const char *sql = "SELECT crn, reason, type, upc FROM mobile_connections WHERE status = 'Rejected';";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

    std::vector<RejectedRecord> results;
    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        std::string crn = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));

        const unsigned char *reason_text = sqlite3_column_text(stmt, 1);
        std::string reason = reason_text ? reinterpret_cast<const char *>(reason_text) : "";

        std::string type = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));

        std::string upc;
        if (type == "PI")
        {
            upc = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 3));
        }

        results.push_back({crn, reason, upc});
    }
    sqlite3_finalize(stmt);
    return results;
}

std::vector<ProvisionedRecord> Database::get_provisioned_requests() const
{
    const char *sql = "SELECT crn, iccid, type, upc FROM mobile_connections WHERE status = 'Provisioned';";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

    std::vector<ProvisionedRecord> results;
    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        std::string crn = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        std::string iccid = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
        std::string type = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));

        std::string upc;
        if (type == "PI")
        {
            upc = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 3));
        }

        results.push_back({crn, iccid, upc});
    }
    sqlite3_finalize(stmt);
    return results;
}

std::string Database::read_blob_column(sqlite3_stmt *stmt, int col)
{
    const char *data = reinterpret_cast<const char *>(sqlite3_column_blob(stmt, col));
    int len = sqlite3_column_bytes(stmt, col);

    if (data == nullptr)
    {
        return "";
    }
    return std::string(data, len);
}

CustomerDetails Database::load_customer_details(const std::string &crn) const
{
    const char *sql = "SELECT aadhaar_no, pincode, mobile_no FROM mobile_connections WHERE crn = ?;";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, crn.c_str(), -1, SQLITE_TRANSIENT);

    CustomerDetails cust_details;
    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        cust_details.aadhaar = xor_decrypt(read_blob_column(stmt, 0));
        cust_details.pincode = xor_decrypt(read_blob_column(stmt, 1));
        cust_details.mobile_no = xor_decrypt(read_blob_column(stmt, 2));
    }

    sqlite3_finalize(stmt);
    return cust_details;
}

bool Database::mobile_no_exists(const std::string &mobile_no) const
{
    const char *sql = "SELECT 1 FROM mobile_connections WHERE mobile_no = ? LIMIT 1;";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

    std::string mobile_no_enc = xor_encrypt(mobile_no);
    sqlite3_bind_blob(stmt, 1, mobile_no_enc.data(), mobile_no_enc.size(), SQLITE_TRANSIENT);

    bool found = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return found;
}

bool Database::provision_mobile_connection(const std::string &iccid, const std::string &mobile_no,
                                           const std::string &crn, const std::string &prov_id)
{
    std::string number_enc = xor_encrypt(mobile_no);

    const char *sql = "UPDATE mobile_connections SET iccid = ?, mobile_no = ?, prov_id = ?, status = 'Provisioned' "
                      "WHERE status = 'Pending' AND (reason IS NULL OR reason = '') AND crn = ?;";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, iccid.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_blob(stmt, 2, number_enc.data(), number_enc.size(), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, prov_id.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, crn.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE) && (sqlite3_changes(db) > 0);
    sqlite3_finalize(stmt);
    return ok;
}

bool Database::reject_mobile_connection(const std::string &crn, const std::string &reason)
{
    const char *sql = "UPDATE mobile_connections SET status = 'Rejected', reason = ? "
                      " WHERE crn = ? AND status = 'Pending' AND (reason IS NULL OR reason = '');";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, reason.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, crn.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE) && (sqlite3_changes(db) > 0);
    sqlite3_finalize(stmt);
    return ok;
}

bool Database::update_provisioner_password(const std::string &prov_id, const std::string &new_passwd_hash)
{
    const char *sql = "UPDATE provisioners SET passwd_hash = ? WHERE prov_id = ?;";
    sqlite3_stmt *stmt{};
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, new_passwd_hash.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, prov_id.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE) && (sqlite3_changes(db) > 0);
    sqlite3_finalize(stmt);
    return ok;
}

Database::~Database() 
{
    sqlite3_close(db);
}
