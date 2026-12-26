#include <iostream>
#include <string>
#include <vector>
#include "DatabaseError.h"
#include "common.h"
#include "provisioner_utils.h"
#include "Database.h"

int main()
{
    Database air_connect_db("airconnect.db");

    if (air_connect_db.provisioners_table_empty())
    {
        try
        {
            if (!add_user(air_connect_db, true))
            {
                std::cout << "User creation failed! Exiting!\n";
                return 1;
            }
        }
        catch (const std::exception &e)
        {
            std::cerr << e.what() << '\n';
        }
    }

    unsigned int option{};
    char choice{};
    bool logged_in{false};
    std::string crn;
    std::vector<PendingRecord> pending_records;
    std::vector<RejectedRecord> rejected_records;
    std::vector<ProvisionedRecord> provisioned_records;
    std::string prov_id;
    std::string passwd;
    AuthResult result;

    std::cout << "\n--------------Welcome to AirConnect Provisioning System--------------\n\n";
    air_connect_db.display_stats();

    while (true)
    {
        std::cout << "1. Login\n";
        std::cout << "2. Exit\n";
        std::cin >> option;

        switch (option)
        {
        case 1:
            result = authenticate(air_connect_db, prov_id);

            if (result.success && result.is_admin)
            {
                logged_in = true;
                while (logged_in)
                {
                    std::cout << "1. View Pending Requests\n";
                    std::cout << "2. View Rejected Requests\n";
                    std::cout << "3. View Provisioned Requests\n";
                    std::cout << "4. Change password\n";
                    std::cout << "5. Add Provisioner\n";
                    std::cout << "6. Logout\n";
                    std::cin >> option;
                    std::cout << std::endl;

                    switch (option)
                    {
                    case 1:
                        pending_records = air_connect_db.get_pending_requests();
                        for (PendingRecord r : pending_records)
                        {
                            std::cout << r.crn << "\t\t" << r.upc << '\n';
                        }

                        std::cout << "Enter the CRN you want to provision/reject: ";
                        std::cin >> crn;

                        if (air_connect_db.crn_exists(crn))
                        {
                            std::string reason{};
                            std::cout << "1. Provision\n";
                            std::cout << "2. Reject\n";
                            std::cin >> option;
                            std::cout << std::endl;

                            switch (option)
                            {
                            case 1:
                                provision_mobile(crn, prov_id, air_connect_db);
                                std::cout << "Provisioned Successfully!" << std::endl;
                                break;

                            case 2:
                                std::cout << "Enter the reason: ";
                                std::getline(std::cin >> std::ws, reason);
                                if (air_connect_db.reject_mobile_connection(crn, reason))
                                {
                                    std::cout << "Rejected!" << std::endl;
                                }
                                else
                                {
                                    throw DatabaseError("Unable to reject connection!");
                                }
                                break;

                            default:
                                std::cout << "Invalid Option" << std::endl;
                            }
                        }
                        else
                        {
                            std::cout << "Invalid CRN!" << std::endl;
                            break;
                        }
                        break;

                    case 2:
                        rejected_records = air_connect_db.get_rejected_requests();
                        for (RejectedRecord r : rejected_records)
                        {
                            std::cout << r.crn << "\t\t" << r.reason << "\t\t" << r.upc << std::endl;
                        }
                        break;

                    case 3:
                        provisioned_records = air_connect_db.get_provisioned_requests();
                        for (ProvisionedRecord r : provisioned_records)
                        {
                            std::cout << r.crn << "\t\t" << r.iccid << std::endl;
                        }
                        break;

                    case 4:
                        change_passwd(air_connect_db, prov_id);
                        break;

                    case 5:
                        std::cout << "Enter your current password: ";
                        std::getline(std::cin >> std::ws, passwd);

                        result = air_connect_db.authenticate_provisioner(prov_id, hash_gen(passwd));

                        if (result.success)
                        {
                            passwd.clear();
                            std::cout << "Do you want to provide admin privileges (Y/N): ";
                            std::cin >> choice;

                            if (choice == 'Y' || choice == 'y')
                            {
                                if (add_user(air_connect_db, true))
                                {
                                    std::cout << "User created successfully\n";
                                }
                                else
                                {
                                    std::cout << "User creation failed!\n";
                                }
                            }
                            else if (choice == 'N' || choice == 'n')
                            {
                                if (add_user(air_connect_db, false))
                                {
                                    std::cout << "User created successfully\n";
                                }
                                else
                                {
                                    std::cout << "User creation failed!\n";
                                }
                            }
                            else
                            {
                                std::cout << "Invalid Option!\n";
                                break;
                            }
                        }
                        else
                        {
                            std::cout << "Incorrect password!\n";
                        }
                        break;

                    case 6:
                        prov_id.clear();
                        passwd.clear();
                        result.success = result.is_admin = false;
                        logged_in = false;
                        break;

                    default:
                        std::cout << "Invalid Option!\n";
                        break;
                    }
                }
            }

            else if (result.success && !result.is_admin)
            {
                logged_in = true;
                while (logged_in)
                {
                    std::cout << "1. View Pending Requests\n";
                    std::cout << "2. View Rejected Requests\n";
                    std::cout << "3. View Provisioned Requests\n";
                    std::cout << "4. Change password\n";
                    std::cout << "5. Logout\n";
                    std::cin >> option;
                    std::cout << std::endl;

                    switch (option)
                    {
                    case 1:
                        pending_records = air_connect_db.get_pending_requests();
                        for (PendingRecord r : pending_records)
                        {
                            std::cout << r.crn << "\t\t" << r.upc << '\n';
                        }

                        std::cout << "Enter the CRN you want to provision/reject: ";
                        std::cin >> crn;

                        if (air_connect_db.crn_exists(crn))
                        {
                            std::string reason{};
                            std::cout << "1. Provision\n";
                            std::cout << "2. Reject\n";
                            std::cin >> option;
                            std::cout << std::endl;

                            switch (option)
                            {
                            case 1:
                                provision_mobile(crn, prov_id, air_connect_db);
                                std::cout << "Provisioned Successfully!" << std::endl;
                                break;

                            case 2:
                                std::cout << "Enter the reason: ";
                                std::getline(std::cin >> std::ws, reason);
                                if (air_connect_db.reject_mobile_connection(crn, reason))
                                {
                                    std::cout << "Rejected!" << std::endl;
                                }
                                else
                                {
                                    throw DatabaseError("Unable to reject connection!");
                                }
                                
                                break;

                            default:
                                std::cout << "Invalid Option" << std::endl;
                            }
                        }
                        else
                        {
                            std::cout << "Invalid CRN!" << std::endl;
                            break;
                        }
                        break;

                    case 2:
                        rejected_records = air_connect_db.get_rejected_requests();
                        for (RejectedRecord r : rejected_records)
                        {
                            std::cout << r.crn << "\t\t" << r.reason << "\t\t" << r.upc << std::endl;
                        }
                        break;

                    case 3:
                        provisioned_records = air_connect_db.get_provisioned_requests();
                        for (ProvisionedRecord r : provisioned_records)
                        {
                            std::cout << r.crn << "\t\t" << r.iccid << std::endl;
                        }
                        break;

                    case 4:
                        change_passwd(air_connect_db, prov_id);
                        break;

                    case 5:
                        prov_id.clear();
                        passwd.clear();
                        result.success = result.is_admin = false;
                        logged_in = false;
                        break;

                    default:
                        break;
                    }
                }
            }
            else
            {
                std::cout << "Authentication failed!";
            }
            break;

        case 2:
            return 0;
        }
    }

    return 0;
}
