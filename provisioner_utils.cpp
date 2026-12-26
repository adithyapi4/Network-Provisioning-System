#include "provisioner_utils.h"

#include <iostream>
#include <string>
#include <cctype>
#include <limits>
#include <stdexcept>
#include "common.h"
#include "Database.h"
#include "DatabaseError.h"

bool add_user(Database &db, bool is_admin)
{
    std::string username{};
    std::string passwd{};
    std::string admin_passwd{};
    std::string re_passwd{};
    unsigned int failure_count{0};

    const int max_attempts = 5;
    for (int attempt = 0; attempt < max_attempts; attempt++)
    {
        std::cout << "Enter a new username: ";
        std::getline(std::cin >> std::ws, username);
        if (username.find_first_of(" \t\n\r") != std::string::npos)
        {
            failure_count++;
            if (!(failure_count < 2))
            {
                std::cout << "Invalid username!\n";
                return false;
            }
            std::cout << "Username cannot contain spaces! Try again\n";
        }
        else
        {
            if (db.username_exists(username))
            {
                if (attempt == max_attempts - 1)
                {
                    std::cout << "Username already exists!\n";
                    return false;
                }
                std::cout << "Username already exists! Try again\n";
            }
            else
            {
                break;
            }
        }
    }

    failure_count = 0;

    while (true)
    {
        display_passwd_criteria();
        std::cout << "Enter new password: ";
        std::getline(std::cin >> std::ws, passwd);
        if (passwd.empty())
        {
            std::cout << "Password cannot be empty!";
            return false;
        }
        std::cout << "Re-enter: ";
        std::getline(std::cin >> std::ws, re_passwd);
        if (passwd != re_passwd)
        {
            failure_count++;
            if (!(failure_count < 2))
            {
                std::cout << "Passwords do not match\n";
                return false;
            }
            std::cout << "Passwords do not match! Try again" << std::endl;
        }
        else
        {
            if (check_passwd_criteria(passwd))
            {
                if (db.insert_provisioner(username, hash_gen(passwd), is_admin))
                {
                    return true;
                }
                
                throw DatabaseError("Unable to add user!");
            }
            else
            {
                failure_count++;
                if (!(failure_count < 2))
                {
                    std::cout << "Passwords do not match\n";
                    return false;
                }
                std::cout << "Password does not match the criteria! Try again" << std::endl;
            }
        }
    }

    return false;
}

AuthResult authenticate(const Database &db, std::string &prov_id)
{
    unsigned int failure_count{0};
    std::string passwd;

    while (true)
    {
        std::cout << "Enter your provisioner ID: ";
        std::getline(std::cin >> std::ws, prov_id);
        if (prov_id.find_first_of(" \t\n\r") != std::string::npos)
        {
            failure_count++;
            if (failure_count == 2)
            {
                std::cout << "Invalid username!" << std::endl;
                AuthResult result;
                result.success = false;
                return result;
            }
            std::cout << "Invalid username! Try again" << std::endl;
        }
        else
        {
            std::cout << "Enter your password: ";
            std::getline(std::cin >> std::ws, passwd);

            passwd = hash_gen(passwd);

            return db.authenticate_provisioner(prov_id, passwd);
        }
    }
}

void provision_mobile(const std::string &crn, const std::string &prov_id, Database &db)
{
    std::string iccid;
    std::cout << "Enter the ICCID: ";
    std::cin >> iccid;

    CustomerDetails cust_details = db.load_customer_details(crn);

    if (cust_details.aadhaar.empty() || cust_details.pincode.empty())
    {
        throw DatabaseError("Unable to retrieve customer details!");
    }

    if (cust_details.mobile_no.empty())
    {
        cust_details.mobile_no = generate_mobile_number(cust_details, db);
    }

    if (db.provision_mobile_connection(iccid, cust_details.mobile_no, crn, prov_id))
    {
        return;
    }

    throw DatabaseError("Unable to update mobile connection details!");
}

std::string generate_mobile_number(const CustomerDetails &cust_details, const Database &db)
{
    std::string mobile_no;
    const int max_attempts = 5;
    int attempt;
    for (attempt = 0; attempt < max_attempts; attempt++)
    {
        mobile_no = "93" + cust_details.aadhaar.substr(8) + cust_details.pincode.substr(4) + std::to_string(generate_random_no(2));

        if (!db.mobile_no_exists(mobile_no))
        {
            break;
        }
    }

    if (attempt == max_attempts)
    {
        throw std::runtime_error("Unable to generate mobile number!");
    }

    return mobile_no;
}

void change_passwd(Database &db, const std::string &prov_id)
{
    std::string current_passwd{};
    std::string new_passwd{};
    std::string re_passwd{};
    unsigned int failure_count{0};
    std::cout << "Enter your current password: ";
    std::getline(std::cin >> std::ws, current_passwd);

    AuthResult result = db.authenticate_provisioner(prov_id, hash_gen(current_passwd));

    if (result.success)
    {
        while (true)
        {
            display_passwd_criteria();
            std::cout << "Enter new password: ";
            std::getline(std::cin >> std::ws, new_passwd);
            if (new_passwd.empty())
            {
                std::cout << "Password cannot be empty!";
                return;
            }
            std::cout << "Re-enter: ";
            std::getline(std::cin >> std::ws, re_passwd);

            if (new_passwd != re_passwd)
            {
                failure_count++;
                if (!(failure_count < 2))
                {
                    std::cout << "Passwords do not match\n";
                    return;
                }
                std::cout << "Passwords do not match! Try again" << std::endl;
            }
            else
            {
                if (check_passwd_criteria(new_passwd))
                {
                    if (db.update_provisioner_password(prov_id, hash_gen(new_passwd)))
                    {
                        std::cout << "Password changed successfully" << std::endl;
                        return;
                    }

                    throw DatabaseError("Unable to change password!");
                }
                else
                {
                    failure_count++;
                    if (!(failure_count < 2))
                    {
                        std::cout << "Password does not match the criteria\n";
                        return;
                    }
                    std::cout << "Password does not match the criteria! Try again" << std::endl;
                }
            }
        }
    }
    else
    {
        std::cout << "Incorrect password!\n";
        return;
    }
}

bool check_passwd_criteria(const std::string &passwd)
{
    if (passwd.length() < 12)
    {
        return false;
    }

    bool has_upper = false;
    bool has_lower = false;
    bool has_digit = false;
    bool has_special = false;

    for (char c : passwd)
    {
        if (std::isupper(static_cast<unsigned char>(c)))
        {
            has_upper = true;
        }
        else if (std::islower(static_cast<unsigned char>(c)))
        {
            has_lower = true;
        }
        else if (std::isdigit(static_cast<unsigned char>(c)))
        {
            has_digit = true;
        }
        else if (std::ispunct(static_cast<unsigned char>(c)))
        {
            has_special = true;
        }

        if (has_upper && has_lower && has_digit && has_special)
        {
            return true;
        }
    }

    return (has_upper && has_lower && has_digit && has_special);
}

void display_passwd_criteria()
{
    std::cout << "\n***Password should be at least 12 characters long***\n";
    std::cout << "***Password should contain at least one uppercase, lowercase, digit and special character***\n";
}
